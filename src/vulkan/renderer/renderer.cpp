module;
// Dependencies
#include <volk.h>
#include <vk_mem_alloc.hpp>
#include <vk_mem_alloc_raii.hpp>
#include <vulkan/vulkan_raii.hpp>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

// C++ standard
#include <vector>
#include <filesystem>
#include <fstream>

module vk.renderer;

import utils;
import world;
import vk.utils;

#define IMGUI_IMPL_VULKAN_MINIMUM_IMAGE_SAMPLER_POOL_SIZE   (8)     // Minimum per atlas
#define IM_COUNTOF(_ARR)            ((int)(sizeof(_ARR) / sizeof(*(_ARR))))     // Size of a static C-style array. Don't use on pointers!

#define SHADER_PATH             "./resources/shaders_compiled/"
#define VERT_PATH               SHADER_PATH "RawTriangle.vert.slang.spv"
#define FRAG_PATH               SHADER_PATH "SolidColor.frag.slang.spv"

#define VK_CHECK(x)                                                                             \
do                                                                                              \
{                                                                                               \
    VkResult vk_result = x;                                                                     \
    if (VK_SUCCESS != vk_result)                                                                \
    {                                                                                           \
        throw std::runtime_error("Detected Vulkan error: " + VkUtils::vk_to_string(vk_result)); \
    }                                                                                           \
} while (0)

static World3d world{};
static auto vertices = world.build_vertices();
int vert_size = vertices.size();
int buff_size = vert_size * sizeof(World3d::Vertex);

VkRenderer::VkRenderer(){}
VkRenderer::~VkRenderer(){}

bool VkRenderer::_init(SDL_Window* _window)
{
    this->g_Instance = this->_create_instance();
    this->g_PhysicalDevice = VkUtils::vk_hpp(g_Instance.enumeratePhysicalDevices())[0];
    this->g_QueuesProperties = this->g_PhysicalDevice.getQueueFamilyProperties();
    this->g_QueueFamily = this->get_1st_graphics_queue_family_idx();
    this->g_Device = this->_create_device();
    this->g_Queue = VkUtils::vk_hpp(g_Device.getQueue(this->g_QueueFamily, 0));
    this->g_DescriptorPool = this->_create_desc_pool();
    this->_VMA_allocator = VkUtils::vk_hpp(vma::raii::createAllocator(g_Instance, g_Device, vma::AllocatorCreateInfo {{}, g_PhysicalDevice}));
    // Vukan Hpp need to loads all the vulkan functions dispatched by volk for all Vulkan Hpp functions to work correctly
    volkInitialize();
    volkLoadInstance(*this->g_Instance);
    volkLoadDevice(*this->g_Device);
    VULKAN_HPP_DEFAULT_DISPATCHER.init();
    VULKAN_HPP_DEFAULT_DISPATCHER.init(*g_Instance);
    VULKAN_HPP_DEFAULT_DISPATCHER.init(*g_Device);

    // Create Window Surface, this surface will be copied into imgui's window data later
    if (!SDL_Vulkan_CreateSurface(_window, *this->g_Instance, this->g_Allocator, &this->g_MainWindowData.Surface)) {
        Utils::debug_printf("Failed to create Vulkan surface.");
        return false;
    }
    this->g_Surface = vk::raii::SurfaceKHR{g_Instance, g_MainWindowData.Surface};
    this->_render_pass = this->_create_render_pass();
    return true;
}

void VkRenderer::_render(VkCommandBuffer _cmd)
{
    vk::CommandBuffer vkhpp_cmd{_cmd};
    // Set viewport and scissor dynamically
    this->_set_viewport(vkhpp_cmd, static_cast<float>(this->g_MainWindowData.Width) ,static_cast<float>(this->g_MainWindowData.Height));
    this->_set_scissor(vkhpp_cmd, static_cast<float>(this->g_MainWindowData.Width) ,static_cast<float>(this->g_MainWindowData.Height));
    // [1] Bind pipeline
    // Bind the graphics pipeline.
    vkhpp_cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, this->_pipeline);
    // [2] Bind vertex/index buffers
    // Bind the vertex buffer to source the draw calls from.
    vk::DeviceSize offset = 0;
    vkhpp_cmd.bindVertexBuffers(0, *this->_vertex_buffer, offset);
    // [3] draw call
    // Draw three vertices with one instance from the currently bound vertex bound.
    vkhpp_cmd.draw(3, 1, 0, 0);
}

void VkRenderer::_create_vertex_buffer()
{
    Utils::load_asset(this->_asset, "./resources/models/Cube/Cube.gltf");
    // The glTF 2.0 asset is now ready to be used. Simply call asset.get(), asset.get_if() or
    // asset-> to get a direct reference to the Asset class. You can then access the glTF data
    // structures, like, for example, with buffers:
    for (auto& buffer : this->_asset.buffers) {
        // Process the buffers.
    }

    // Vertex data for a single colored triangle
    const std::vector<Vertex> vertices = {
        {{0.5f, -1, 0.5f}, {1.0f, 0.0f, 0.0f}}, // red
        {{0.5f, 0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}}, // green
        {{-0.5f, 0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}}}; // blue
    const vk::DeviceSize bufferSize = sizeof(vertices[0]) * vertices.size();
    vk::BufferCreateInfo bufferInfo{{}, bufferSize, vk::BufferUsageFlagBits::eVertexBuffer};
    vma::AllocationCreateInfo allocationCI{};
    allocationCI.flags = vma::AllocationCreateFlagBits::eHostAccessSequentialWrite | vma::AllocationCreateFlagBits::eMapped;
    allocationCI.usage = vma::MemoryUsage::eAuto;
    allocationCI.requiredFlags = vk::MemoryPropertyFlagBits::eHostCoherent;
    this->_vertex_buffer = VkUtils::vk_hpp(this->_VMA_allocator.createBuffer(bufferInfo, allocationCI));
    auto allocationInfo = this->_vertex_buffer.getAllocation().getInfo();
    std::memcpy(allocationInfo.pMappedData, vertices.data(), static_cast<size_t>(bufferSize));
}

vk::raii::ShaderModule VkRenderer::_load_shader_module(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary | std::ios::ate);
    if (!stream) {
        Utils::debug_printf("Could not open file! %s", path.string().c_str());
        return nullptr;
    }
    const auto size = stream.tellg();
    stream.seekg(0, std::ios::beg);
    std::vector<char> buffer(static_cast<size_t>(size));
    if (!stream.read(buffer.data(), size)) {
        Utils::debug_printf("Could not read file! %s", path.string().c_str());
        return nullptr;
    }
    vk::ShaderModuleCreateInfo shaderModuleCI{{}, buffer.size(), reinterpret_cast<const uint32_t*>(buffer.data())};
    return VkUtils::vk_hpp(this->g_Device.createShaderModule(shaderModuleCI));
}

uint32_t VkRenderer::get_1st_graphics_queue_family_idx()
{
    // get the first index into queueFamiliyProperties which supports graphics
    std::vector<vk::QueueFamilyProperties>::const_iterator graphicsQueueFamilyProperty =
        std::find_if(this->g_QueuesProperties.cbegin(), this->g_QueuesProperties.cend(),
            []( vk::QueueFamilyProperties const & qfp ) { return qfp.queueFlags & vk::QueueFlagBits::eGraphics; }
        );
    assert( graphicsQueueFamilyProperty != this->g_QueuesProperties.cend() );
    return static_cast<uint32_t>( std::distance( this->g_QueuesProperties.cbegin(), graphicsQueueFamilyProperty ) );
}

vk::raii::Instance VkRenderer::_create_instance()
{
    // Create the instance create info
    std::vector<const char*> layers{};
    vk::ApplicationInfo app_info{"My App", 1, "My Engine", 1, VK_API_VERSION_1_3}; // Use API version 1_3
#ifndef NDEBUG
    layers.push_back("VK_LAYER_KHRONOS_validation");
#endif
    vk::InstanceCreateInfo instance_create_info{};
    instance_create_info.pApplicationInfo = &app_info;
    instance_create_info.setPEnabledLayerNames(layers);
    // Add extensions
    uint32_t extension_count = 0;
    const char* const* sdl_extensions = SDL_Vulkan_GetInstanceExtensions(&extension_count);
    std::vector<const char*> extensions(sdl_extensions, sdl_extensions + extension_count);
#ifndef NDEBUG
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
#endif
    for (const char* extension : extensions) {
        Utils::debug_printf("Adding extension: %s", extension);
    }
    instance_create_info.setEnabledExtensionCount(static_cast<uint32_t>(extensions.size()));
    instance_create_info.setPpEnabledExtensionNames(extensions.data());
    // return vk::raii::Instance{this->g_Context, instance_create_info}; // Only use without VULKAN_HPP_NO_EXCEPTIONS
    return VkUtils::vk_hpp(this->g_Context.createInstance(instance_create_info));
}

vk::raii::Device VkRenderer::_create_device()
{
    assert(this->g_QueueFamily != (uint32_t)-1);
    float queue_priority[] { 1.0f };
    vk::DeviceQueueCreateInfo queue_create_info { {}, this->g_QueueFamily, 1, queue_priority };
    std::vector<const char*> device_extensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    vk::DeviceCreateInfo device_create_info{};
    device_create_info.setQueueCreateInfoCount(1);
    device_create_info.setPQueueCreateInfos(&queue_create_info);
    device_create_info.setEnabledExtensionCount(static_cast<uint32_t>(device_extensions.size()));
    device_create_info.setPpEnabledExtensionNames(device_extensions.data());
    return VkUtils::vk_hpp(this->g_PhysicalDevice.createDevice(device_create_info));
}

vk::raii::DescriptorPool VkRenderer::_create_desc_pool()
{
    // Define pool sizes using vk::DescriptorPoolSize
    std::vector<vk::DescriptorPoolSize> pool_sizes = {
        { vk::DescriptorType::eCombinedImageSampler, IMGUI_IMPL_VULKAN_MINIMUM_IMAGE_SAMPLER_POOL_SIZE }
    };
    // Calculate maxSets
    uint32_t max_sets = 0;
    for (const auto& pool_size : pool_sizes) {
        max_sets += pool_size.descriptorCount;
    }
    // Configure pool create info
    vk::DescriptorPoolCreateInfo pool_info{};
    pool_info.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;
    pool_info.maxSets = max_sets;
    pool_info.setPoolSizes(pool_sizes); // Automatically sets poolSizeCount and pPoolSizes
    return VkUtils::vk_hpp(this->g_Device.createDescriptorPool(pool_info));
}

vk::raii::RenderPass VkRenderer::_create_render_pass()
{
    vk::SurfaceFormatKHR surface_color_format;
    std::vector<vk::SurfaceFormatKHR> surface_formats = VkUtils::vk_hpp(this->g_PhysicalDevice.getSurfaceFormatsKHR(this->g_Surface));
    auto it = std::ranges::find_if(surface_formats, [](vk::SurfaceFormatKHR format) {
        return (format.format == vk::Format::eB8G8R8A8Srgb &&
            format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear);
    });
    if (it == surface_formats.end()) { // cannot find a match, use the 1st format
        Utils::debug_printf("Failed to find color format, using the 1st format of surface");
        surface_color_format = surface_formats[0];
    } else {
        Utils::debug_printf("Found color format");
        surface_color_format = *it;
    }
    vk::Format colorFormat = surface_color_format.format;
    vk::Format depthFormat = vk::Format::eD16Unorm;
    std::array<vk::AttachmentDescription, 2> attachmentDescriptions;
    attachmentDescriptions[0] = vk::AttachmentDescription(
        {},
        colorFormat,
        // vk::Format::eB8G8R8A8Srgb,
        vk::SampleCountFlagBits::e1,
        vk::AttachmentLoadOp::eClear,
        vk::AttachmentStoreOp::eStore,
        vk::AttachmentLoadOp::eDontCare,
        vk::AttachmentStoreOp::eDontCare,
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::ePresentSrcKHR
    );
    attachmentDescriptions[1] = vk::AttachmentDescription(
        {},
        depthFormat,
        // vk::Format::eD16Unorm,
        vk::SampleCountFlagBits::e1,
        vk::AttachmentLoadOp::eClear,
        vk::AttachmentStoreOp::eDontCare,
        vk::AttachmentLoadOp::eDontCare,
        vk::AttachmentStoreOp::eDontCare,
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eDepthStencilAttachmentOptimal
    );

    vk::AttachmentReference colorReference( 0, vk::ImageLayout::eColorAttachmentOptimal );
    vk::AttachmentReference depthReference( 1, vk::ImageLayout::eDepthStencilAttachmentOptimal );
    vk::SubpassDescription  subpass( {}, vk::PipelineBindPoint::eGraphics, {}, colorReference, {}, &depthReference );

    vk::RenderPassCreateInfo renderPassCreateInfo( {}, attachmentDescriptions, subpass );
    return VkUtils::vk_hpp(this->g_Device.createRenderPass(renderPassCreateInfo));
}

void VkRenderer::_create_pipeline()
{
    // Vertex input
    vk::PipelineInputAssemblyStateCreateInfo input_assembly{
        {},
        vk::PrimitiveTopology::eTriangleList,
        VK_FALSE
    };
    vk::VertexInputBindingDescription binding_description{
        0,                          // binding
        sizeof(Vertex),             // stride
        vk::VertexInputRate::eVertex
    };
    std::array<vk::VertexInputAttributeDescription, 2> attribute_descriptions{
        vk::VertexInputAttributeDescription{
            0,                          // location
            0,                          // binding
            vk::Format::eR32G32Sfloat,
            offsetof(Vertex, position)
        },
        vk::VertexInputAttributeDescription{
            1,                          // location
            0,                          // binding
            vk::Format::eR32G32B32Sfloat,
            offsetof(Vertex, color)
        }
    };
    vk::PipelineVertexInputStateCreateInfo vertex_input{
        {},
        1,
        &binding_description,
        static_cast<uint32_t>(attribute_descriptions.size()),
        attribute_descriptions.data()
    };
    // Rasterization
    vk::PipelineRasterizationStateCreateInfo raster{
        {},
        VK_FALSE,                       // depthClampEnable
        VK_FALSE,                       // rasterizerDiscardEnable
        vk::PolygonMode::eFill,
        vk::CullModeFlagBits::eNone,
        vk::FrontFace::eClockwise,
        VK_FALSE,                       // depthBiasEnable
        0.0f,                           // depthBiasConstantFactor
        0.0f,                           // depthBiasClamp
        0.0f,                           // depthBiasSlopeFactor
        1.0f                            // lineWidth
    };
    // Color blending
    vk::PipelineColorBlendAttachmentState blend_attachment{
        VK_TRUE, // blendEnable
        vk::BlendFactor::eSrcAlpha,
        vk::BlendFactor::eOneMinusSrcAlpha,
        vk::BlendOp::eAdd,
        vk::BlendFactor::eOne,
        vk::BlendFactor::eOneMinusSrcAlpha,
        vk::BlendOp::eAdd,
        vk::ColorComponentFlagBits::eR |
        vk::ColorComponentFlagBits::eG |
        vk::ColorComponentFlagBits::eB |
        vk::ColorComponentFlagBits::eA
    };
    vk::PipelineColorBlendStateCreateInfo blend{
        {},
        VK_FALSE, // logicOpEnable
        vk::LogicOp::eCopy,
        1,
        &blend_attachment
    };
    // Viewport / scissor
    vk::PipelineViewportStateCreateInfo viewport{
        {},
        1,      // viewportCount
        nullptr,
        1,      // scissorCount
        nullptr
    };
    // Depth / stencil
    vk::PipelineDepthStencilStateCreateInfo depth_stencil{
        {},
        VK_TRUE,                         // depthTestEnable
        VK_TRUE,                         // depthWriteEnable
        vk::CompareOp::eLessOrEqual,
        VK_FALSE,                        // depthBoundsTestEnable
        VK_FALSE,                        // stencilTestEnable
        {},                               // front
        {},                               // back
        0.0f,                             // minDepthBounds
        1.0f                              // maxDepthBounds
    };
    // Multisampling
    vk::PipelineMultisampleStateCreateInfo multisample{
        {},
        vk::SampleCountFlagBits::e1
    };
    // Dynamic state
    std::array<vk::DynamicState, 2> dynamics{
        vk::DynamicState::eViewport,
        vk::DynamicState::eScissor
    };
    vk::PipelineDynamicStateCreateInfo dynamic{
        {},
        static_cast<uint32_t>(dynamics.size()),
        dynamics.data()
    };
    // Shaders
    auto vert_shader = this->_load_shader_module(VERT_PATH);
    auto frag_shader = this->_load_shader_module(FRAG_PATH);
    std::array<vk::PipelineShaderStageCreateInfo, 2> shader_stages{
        vk::PipelineShaderStageCreateInfo{{}, vk::ShaderStageFlagBits::eVertex,   vert_shader, "main"},
        vk::PipelineShaderStageCreateInfo{{}, vk::ShaderStageFlagBits::eFragment, frag_shader, "main"},
    };
    // Graphics pipeline
    vk::GraphicsPipelineCreateInfo pipe{
        {},
        static_cast<uint32_t>(shader_stages.size()),
        shader_stages.data(),
        &vertex_input,
        &input_assembly,
        nullptr,        // tessellation
        &viewport,
        &raster,
        &multisample,
        &depth_stencil,
        &blend,
        &dynamic,
        this->_pipeline_layout,
        this->g_MainWindowData.RenderPass
    };
    this->_pipeline = VkUtils::vk_hpp(this->g_Device.createGraphicsPipeline(nullptr, pipe));
}

void VkRenderer::_create_pipeline_layout()
{
    vk::PipelineLayoutCreateInfo layout_info{};
    this->_pipeline_layout = VkUtils::vk_hpp(this->g_Device.createPipelineLayout(layout_info));
}

void VkRenderer::_set_viewport(vk::CommandBuffer _cmd, float const& _w, float const& _h)
{
    vk::Viewport vp{};
    vp.width    = _w;
    vp.height   = _h;
    vp.minDepth = 0.0f;
    vp.maxDepth = 1.0f;
    _cmd.setViewport(0, vp);
}

void VkRenderer::_set_scissor(vk::CommandBuffer _cmd, float const& _w, float const& _h)
{
    vk::Rect2D scissor{};
    scissor.extent.width  = static_cast<uint32_t>(_w);
    scissor.extent.height = static_cast<uint32_t>(_h);
    _cmd.setScissor(0, scissor);
}