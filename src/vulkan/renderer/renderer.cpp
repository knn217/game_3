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
    this->_vertex_buffer = VkUtils::vk_hpp(_VMA_allocator.createBuffer(
        vk::BufferCreateInfo { {}, 1024, vk::BufferUsageFlagBits::eTransferSrc },
        vma::AllocationCreateInfo { vma::AllocationCreateFlagBits::eHostAccessSequentialWrite, vma::MemoryUsage::eAuto })
    );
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
    this->_pipeline_layout = this->_create_pipeline_layout();
    this->_pipeline = this->_create_pipeline();
    return true;
}

void VkRenderer::_render(VkCommandBuffer _cmd)
{
    vk::CommandBuffer vkhpp_cmd{_cmd};
    // Set viewport and scissor dynamically
    this->set_viewport(_cmd, static_cast<float>(this->g_MainWindowData.Width) ,static_cast<float>(this->g_MainWindowData.Height));
    this->set_scissor(_cmd, static_cast<float>(this->g_MainWindowData.Width) ,static_cast<float>(this->g_MainWindowData.Height));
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

bool VkRenderer::_init_vertex_buffer()
{
    // Vertex data for a single colored triangle
    const std::vector<Vertex> vertices = {
        {{0.5f, -1, 0.5f}, {1.0f, 0.0f, 0.0f}}, // red
        {{0.5f, 0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}}, // green
        {{-0.5f, 0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}}}; // blue
    const VkDeviceSize buffer_size = sizeof(vertices[0]) * vertices.size();
    // Copy Vertex data to a buffer accessible by the device
    // VkBufferCreateInfo buffer_info{};
    // buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    // buffer_info.size  = buffer_size;
    // buffer_info.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    // // We use the Vulkan Memory Allocator to find a memory type that can be written and mapped from the host
    // // On most setups this will return a memory type that resides in VRAM and is accessible from the host
    // VmaAllocationCreateInfo buffer_alloc_ci{};
    // buffer_alloc_ci.flags         = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    // buffer_alloc_ci.usage         = VMA_MEMORY_USAGE_AUTO;
    // buffer_alloc_ci.requiredFlags = VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    // VmaAllocationInfo buffer_alloc_info{};
    // vmaCreateBuffer(this->_VMA_allocator, &buffer_info, &buffer_alloc_ci, &this->_vertex_buffer, &this->_vert_buffer_alloc, &buffer_alloc_info);
    // if (buffer_alloc_info.pMappedData) {
    //     memcpy(buffer_alloc_info.pMappedData, vertices.data(), buffer_size);
    // } else {
    //     Utils::debug_printf("Could not map vertex buffer.");
    //     return false;
    // }
    return true;
}

VkShaderModule VkRenderer::load_shader_module(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        Utils::debug_printf("Could not open file! %s", path.string().c_str());
        return nullptr;
    }
    stream.seekg(0, std::ios_base::end);
    std::streampos size = stream.tellg();
    stream.seekg(0, std::ios_base::beg);
    std::vector<char> buffer(size);
    if (!stream.read(buffer.data(), size))
    {
        Utils::debug_printf("Could not read file! %s", path.string().c_str());
        return nullptr;
    }
    stream.close();
    VkShaderModuleCreateInfo shaderModuleCI{ VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
    shaderModuleCI.pCode = (uint32_t*)buffer.data();
    shaderModuleCI.codeSize = buffer.size();
    VkShaderModule result = nullptr;
    vkCreateShaderModule(*this->g_Device, &shaderModuleCI, nullptr, &result);
    return result;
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

#if(0)
bool VkRenderer::_create_pipeline()
{
    // Create a blank pipeline layout.
    // We are not binding any resources to the pipeline in this first sample.
    VkPipelineLayoutCreateInfo layout_info{};
    layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    VkResult vk_result = vkCreatePipelineLayout(this->g_Device, &layout_info, nullptr, &this->_pipeline_layout);
    if (VK_SUCCESS != vk_result) {
        Utils::debug_printf("Failed to create pipeline layout");
        return false;
    }
    // The Vertex input properties define the interface between the vertex buffer and the vertex shader.
    // Specify we will use triangle lists to draw geometry.
    VkPipelineInputAssemblyStateCreateInfo input_assembly{};
    input_assembly.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    input_assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    // Define the vertex input binding.
    VkVertexInputBindingDescription binding_description{};
    binding_description.binding   = 0;
    binding_description.stride    = sizeof(Vertex);
    binding_description.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    // Define the vertex input attribute.
    std::array<VkVertexInputAttributeDescription, 2> attribute_descriptions{};
    attribute_descriptions[0] = {.location = 0, .binding = 0, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(Vertex, position)};
    attribute_descriptions[1] = {.location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(Vertex, color)};
    // Define the pipeline vertex input.
    VkPipelineVertexInputStateCreateInfo vertex_input{};
    vertex_input.sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertex_input.vertexBindingDescriptionCount   = 1;
    vertex_input.pVertexBindingDescriptions      = &binding_description;
    vertex_input.vertexAttributeDescriptionCount = static_cast<uint32_t>(attribute_descriptions.size());
    vertex_input.pVertexAttributeDescriptions    = attribute_descriptions.data();
    // Specify rasterization state.
    VkPipelineRasterizationStateCreateInfo raster{};
    raster.sType     = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    // raster.cullMode  = VK_CULL_MODE_BACK_BIT;
    raster.cullMode  = VK_CULL_MODE_NONE;
    raster.frontFace = VK_FRONT_FACE_CLOCKWISE;
    raster.lineWidth = 1.0f;
    // Our attachment will write to all color channels, but no blending is enabled.
    VkPipelineColorBlendAttachmentState blend_attachment{};
    blend_attachment.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    blend_attachment.blendEnable = VK_TRUE; // Disables blend equation, directly writes shader output
    // Color blending: Src * SrcAlpha + Dst * (1 - SrcAlpha)
    blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blend_attachment.colorBlendOp        = VK_BLEND_OP_ADD;
    // Alpha blending
    blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blend_attachment.alphaBlendOp        = VK_BLEND_OP_ADD;
    VkPipelineColorBlendStateCreateInfo blend{};
    blend.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    blend.attachmentCount = 1;
    blend.pAttachments    = &blend_attachment;
    // We will have one viewport and scissor box.
    VkPipelineViewportStateCreateInfo viewport{};
    viewport.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport.viewportCount = 1;
    viewport.scissorCount  = 1;
    // Enable depth testing.
    VkPipelineDepthStencilStateCreateInfo depth_stencil{};
    depth_stencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depth_stencil.depthTestEnable = VK_TRUE;
    depth_stencil.depthWriteEnable = VK_TRUE;
    depth_stencil.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    // No multisampling.
    VkPipelineMultisampleStateCreateInfo multisample{};
    multisample.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    // Specify that these states will be dynamic, i.e. not part of pipeline state object.
    std::array<VkDynamicState, 2> dynamics{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamic{};
    dynamic.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamic.dynamicStateCount = static_cast<uint32_t>(dynamics.size());
    dynamic.pDynamicStates    = dynamics.data();
    std::array<VkPipelineShaderStageCreateInfo, 2> shader_stages{};
    // Vertex stage of the pipeline
    shader_stages[0] = {
        .sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage  = VK_SHADER_STAGE_VERTEX_BIT,
        .module = this->load_shader_module(VERT_PATH),
        .pName  = "main"};
    // Fragment stage of the pipeline
    shader_stages[1] = {
        .sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage  = VK_SHADER_STAGE_FRAGMENT_BIT,
        .module = this->load_shader_module(FRAG_PATH),
        .pName  = "main"};
    if (!this->g_MainWindowData.RenderPass) {
        Utils::debug_printf("Renderpass cannot be null");
        return false;
    }
    VkGraphicsPipelineCreateInfo pipe{
        .sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount          = static_cast<uint32_t>(shader_stages.size()),
        .pStages             = shader_stages.data(),
        .pVertexInputState   = &vertex_input,
        .pInputAssemblyState = &input_assembly,
        .pViewportState      = &viewport,
        .pRasterizationState = &raster,
        .pMultisampleState   = &multisample,
        .pDepthStencilState  = &depth_stencil,
        .pColorBlendState    = &blend,
        .pDynamicState       = &dynamic,
        .layout              = this->_pipeline_layout,        // We need to specify the pipeline layout up front
        .renderPass          = this->g_MainWindowData.RenderPass             // We need to specify the render pass up front
    };
    vk_result = vkCreateGraphicsPipelines(this->g_Device, VK_NULL_HANDLE, 1, &pipe, nullptr, &this->_pipeline);
    if (VK_SUCCESS != vk_result) {
        Utils::debug_printf("Failed to create pipeline");
        return false;
    }
    // Pipeline is baked, we can delete the shader modules now.
    vkDestroyShaderModule(this->g_Device, shader_stages[0].module, nullptr);
    vkDestroyShaderModule(this->g_Device, shader_stages[1].module, nullptr);
    return true;
}
#endif

vk::raii::Pipeline VkRenderer::_create_pipeline()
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
    auto vert_shader = this->load_shader_module(VERT_PATH);
    auto frag_shader = this->load_shader_module(FRAG_PATH);
    std::array<vk::PipelineShaderStageCreateInfo, 2> shader_stages{
        vk::PipelineShaderStageCreateInfo{
            {},
            vk::ShaderStageFlagBits::eVertex,
            vert_shader,
            "main"
        },
        vk::PipelineShaderStageCreateInfo{
            {},
            vk::ShaderStageFlagBits::eFragment,
            frag_shader,
            "main"
        }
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
        this->_render_pass
    };

    return VkUtils::vk_hpp(this->g_Device.createGraphicsPipeline(nullptr, pipe));
}

vk::raii::PipelineLayout VkRenderer::_create_pipeline_layout()
{
    vk::PipelineLayoutCreateInfo layout_info{};
    return VkUtils::vk_hpp(this->g_Device.createPipelineLayout(layout_info));
}

void VkRenderer::set_viewport(VkCommandBuffer _cmd, float const &_w, float const &_h)
{
    // Set viewport dynamically
    VkViewport vp{};
    vp.width    = _w;
    vp.height   = _h;
    vp.minDepth = 0.0f;
    vp.maxDepth = 1.0f;
    vkCmdSetViewport(_cmd, 0, 1, &vp);
}
void VkRenderer::set_scissor(VkCommandBuffer _cmd, float const &_w, float const &_h)
{
    // Set scissor dynamically
    VkRect2D scissor{};
    scissor.extent.width  = _w;
    scissor.extent.height = _h;
    vkCmdSetScissor(_cmd, 0, 1, &scissor);
}
