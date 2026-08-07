module;
// Dependencies
// #define VMA_IMPLEMENTATION // This can only be defined onece in the entire code base (maybe some VMA impl fuctions are defined as static)
#include <vk_mem_alloc.hpp>
#include <vulkan/vulkan_raii.hpp>
#include <volk.h>
#include <VkBootstrap.h>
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
    if (!this->create_instance()) {
        Utils::debug_printf("Failed to create Vulkan instance.");
        return false;
    }
    // Create Window Surface, this surface will be copied into imgui's window data later
    if (!SDL_Vulkan_CreateSurface(_window, *this->g_Instance, this->g_Allocator, &this->g_MainWindowData.Surface)) {
        Utils::debug_printf("Failed to create Vulkan surface.");
        return false;
    }
    if (!this->select_physical_device()) {
        Utils::debug_printf("Failed to select physical device.");
        return false;
    }
    if (!this->create_logical_device()) {
        Utils::debug_printf("Failed to create logical device.");
        return false;
    }
    if (!this->get_graphics_queue()) {
        Utils::debug_printf("Failed to get graphics queue.");
        return false;
    }
    // if (!this->create_descriptor_pool()) {
    //     Utils::debug_printf("Failed to create descriptor pool.");
    //     return false;
    // }
    if (!this->_setup_VMA()) {
        Utils::debug_printf("Failed to setup VMA.");
        return false;
    }
    return true;
}

void VkRenderer::_deinit()
{
    // vmaDestroyBuffer(this->_VMA_allocator, this->_vertex_buffer, this->_vert_buffer_alloc);
    // vmaDestroyAllocator(this->_VMA_allocator);
    // vkDestroyDescriptorPool(this->g_Device, this->g_DescriptorPool, this->g_Allocator);
    // vkDestroyPipeline(this->g_Device, this->_pipeline, nullptr);
    // vkDestroyPipelineLayout(this->g_Device, this->_pipeline_layout, nullptr);
    // vkb::destroy_device(this->g_Device);
    // vkb::destroy_instance(this->g_Instance);
}

bool VkRenderer::_setup_VMA()
// Setup Vulkan Memory Alloctor (VMA)
{
    // VmaVulkanFunctions vma_vulkan_func{};
    // vma_vulkan_func.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
    // vma_vulkan_func.vkGetDeviceProcAddr   = vkGetDeviceProcAddr;
    // VmaAllocatorCreateInfo allocator_info{};
    // allocator_info.physicalDevice   = this->g_PhysicalDevice;
    // allocator_info.device           = this->g_Device;
    // allocator_info.pVulkanFunctions = &vma_vulkan_func;
    // allocator_info.instance         = this->g_Instance;
    // VkResult result = vmaCreateAllocator(&allocator_info, &this->_VMA_allocator);
    // if (result != VK_SUCCESS)
    // {
    //     Utils::debug_printf("Could not create allocator for VMA allocator.");
    //     return false;
    // }
    return true;
}

bool VkRenderer::_create_pipeline()
{
    // // Create a blank pipeline layout.
    // // We are not binding any resources to the pipeline in this first sample.
    // VkPipelineLayoutCreateInfo layout_info{};
    // layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    // VkResult vk_result = vkCreatePipelineLayout(this->g_Device, &layout_info, nullptr, &this->_pipeline_layout);
    // if (VK_SUCCESS != vk_result) {
    //     Utils::debug_printf("Failed to create pipeline layout");
    //     return false;
    // }
    // // The Vertex input properties define the interface between the vertex buffer and the vertex shader.
    // // Specify we will use triangle lists to draw geometry.
    // VkPipelineInputAssemblyStateCreateInfo input_assembly{};
    // input_assembly.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    // input_assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    // // Define the vertex input binding.
    // VkVertexInputBindingDescription binding_description{};
    // binding_description.binding   = 0;
    // binding_description.stride    = sizeof(Vertex);
    // binding_description.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    // // Define the vertex input attribute.
    // std::array<VkVertexInputAttributeDescription, 2> attribute_descriptions{};
    // attribute_descriptions[0] = {.location = 0, .binding = 0, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(Vertex, position)};
    // attribute_descriptions[1] = {.location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(Vertex, color)};
    // // Define the pipeline vertex input.
    // VkPipelineVertexInputStateCreateInfo vertex_input{};
    // vertex_input.sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    // vertex_input.vertexBindingDescriptionCount   = 1;
    // vertex_input.pVertexBindingDescriptions      = &binding_description;
    // vertex_input.vertexAttributeDescriptionCount = static_cast<uint32_t>(attribute_descriptions.size());
    // vertex_input.pVertexAttributeDescriptions    = attribute_descriptions.data();
    // // Specify rasterization state.
    // VkPipelineRasterizationStateCreateInfo raster{};
    // raster.sType     = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    // // raster.cullMode  = VK_CULL_MODE_BACK_BIT;
    // raster.cullMode  = VK_CULL_MODE_NONE;
    // raster.frontFace = VK_FRONT_FACE_CLOCKWISE;
    // raster.lineWidth = 1.0f;
    // // Our attachment will write to all color channels, but no blending is enabled.
    // VkPipelineColorBlendAttachmentState blend_attachment{};
    // blend_attachment.colorWriteMask =
    //     VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
    //     VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    // blend_attachment.blendEnable = VK_TRUE; // Disables blend equation, directly writes shader output
    // // Color blending: Src * SrcAlpha + Dst * (1 - SrcAlpha)
    // blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    // blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    // blend_attachment.colorBlendOp        = VK_BLEND_OP_ADD;
    // // Alpha blending
    // blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    // blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    // blend_attachment.alphaBlendOp        = VK_BLEND_OP_ADD;
    // VkPipelineColorBlendStateCreateInfo blend{};
    // blend.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    // blend.attachmentCount = 1;
    // blend.pAttachments    = &blend_attachment;
    // // We will have one viewport and scissor box.
    // VkPipelineViewportStateCreateInfo viewport{};
    // viewport.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    // viewport.viewportCount = 1;
    // viewport.scissorCount  = 1;
    // // Enable depth testing.
    // VkPipelineDepthStencilStateCreateInfo depth_stencil{};
    // depth_stencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    // depth_stencil.depthTestEnable = VK_TRUE;
    // depth_stencil.depthWriteEnable = VK_TRUE;
    // depth_stencil.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    // // No multisampling.
    // VkPipelineMultisampleStateCreateInfo multisample{};
    // multisample.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    // multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    // // Specify that these states will be dynamic, i.e. not part of pipeline state object.
    // std::array<VkDynamicState, 2> dynamics{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    // VkPipelineDynamicStateCreateInfo dynamic{};
    // dynamic.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    // dynamic.dynamicStateCount = static_cast<uint32_t>(dynamics.size());
    // dynamic.pDynamicStates    = dynamics.data();
    // std::array<VkPipelineShaderStageCreateInfo, 2> shader_stages{};
    // // Vertex stage of the pipeline
    // shader_stages[0] = {
    //     .sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
    //     .stage  = VK_SHADER_STAGE_VERTEX_BIT,
    //     .module = this->load_shader_module(VERT_PATH),
    //     .pName  = "main"};
    // // Fragment stage of the pipeline
    // shader_stages[1] = {
    //     .sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
    //     .stage  = VK_SHADER_STAGE_FRAGMENT_BIT,
    //     .module = this->load_shader_module(FRAG_PATH),
    //     .pName  = "main"};
    // if (!this->g_MainWindowData.RenderPass) {
    //     Utils::debug_printf("Renderpass cannot be null");
    //     return false;
    // }
    // VkGraphicsPipelineCreateInfo pipe{
    //     .sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
    //     .stageCount          = static_cast<uint32_t>(shader_stages.size()),
    //     .pStages             = shader_stages.data(),
    //     .pVertexInputState   = &vertex_input,
    //     .pInputAssemblyState = &input_assembly,
    //     .pViewportState      = &viewport,
    //     .pRasterizationState = &raster,
    //     .pMultisampleState   = &multisample,
    //     .pDepthStencilState  = &depth_stencil,
    //     .pColorBlendState    = &blend,
    //     .pDynamicState       = &dynamic,
    //     .layout              = this->_pipeline_layout,        // We need to specify the pipeline layout up front
    //     .renderPass          = this->g_MainWindowData.RenderPass             // We need to specify the render pass up front
    // };
    // vk_result = vkCreateGraphicsPipelines(this->g_Device, VK_NULL_HANDLE, 1, &pipe, nullptr, &this->_pipeline);
    // if (VK_SUCCESS != vk_result) {
    //     Utils::debug_printf("Failed to create pipeline");
    //     return false;
    // }
    // // Pipeline is baked, we can delete the shader modules now.
    // vkDestroyShaderModule(this->g_Device, shader_stages[0].module, nullptr);
    // vkDestroyShaderModule(this->g_Device, shader_stages[1].module, nullptr);
    return true;
}

void VkRenderer::_render(VkCommandBuffer _cmd)
{
    // Set viewport and scissor dynamically
    this->set_viewport(_cmd, static_cast<float>(this->g_MainWindowData.Width) ,static_cast<float>(this->g_MainWindowData.Height));
    this->set_scissor(_cmd, static_cast<float>(this->g_MainWindowData.Width) ,static_cast<float>(this->g_MainWindowData.Height));
    // [1] Bind pipeline
    // Bind the graphics pipeline.
    // vkCmdBindPipeline(_cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, *this->_pipeline);
    // [2] Bind vertex/index buffers
    // Bind the vertex buffer to source the draw calls from.
    VkDeviceSize offset = {0};
    // vkCmdBindVertexBuffers(_cmd, 0, 1, &this->_vertex_buffer, &offset);
    // [3] draw call
    // Draw three vertices with one instance from the currently bound vertex bound.
    // vkCmdDraw(_cmd, 3, 1, 0, 0);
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
    // VkDevice device = this->g_Device;
    VkShaderModule result = nullptr;
    // VK_CHECK(vkCreateShaderModule(device, &shaderModuleCI, nullptr, &result));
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

vk::InstanceCreateInfo VkRenderer::_instance_create_info()
{
    // Create the instance create info
    static std::vector<const char*> layers{};
    static vk::ApplicationInfo app_info{"My App", 1, "My Engine", 1, VK_API_VERSION_1_3}; // Use API version 1_3
#ifndef NDEBUG
    layers.push_back("VK_LAYER_KHRONOS_validation");
#endif
    vk::InstanceCreateInfo instance_create_info{};
    instance_create_info.pApplicationInfo = &app_info;
    instance_create_info.setPEnabledLayerNames(layers);
    // Add extensions
    uint32_t extension_count = 0;
    const char* const* sdl_extensions = SDL_Vulkan_GetInstanceExtensions(&extension_count);
    static std::vector<const char*> extensions(sdl_extensions, sdl_extensions + extension_count);
#ifndef NDEBUG
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
#endif
    for (const char* extension : extensions) {
        Utils::debug_printf("Adding extension: %s", extension);
    }
    instance_create_info.setEnabledExtensionCount(static_cast<uint32_t>(extensions.size()));
    instance_create_info.setPpEnabledExtensionNames(extensions.data());
    return instance_create_info;
}

vk::DeviceCreateInfo VkRenderer::_device_create_info()
{
    assert(this->g_QueueFamily != (uint32_t)-1);
    static float queue_priority[] { 1.0f };
    static vk::DeviceQueueCreateInfo queue_create_info { {}, this->g_QueueFamily, 1, queue_priority };
    static std::vector<const char*> device_extensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    vk::DeviceCreateInfo device_create_info{};
    device_create_info.setQueueCreateInfoCount(1);
    device_create_info.setPQueueCreateInfos(&queue_create_info);
    device_create_info.setEnabledExtensionCount(static_cast<uint32_t>(device_extensions.size()));
    device_create_info.setPpEnabledExtensionNames(device_extensions.data());
    return device_create_info;
}

bool VkRenderer::create_instance()
{
    volkInitialize();
//     vkb::InstanceBuilder builder;
//     auto inst_ret = builder.set_app_name("Example Vulkan Application")
//         .set_allocation_callbacks(this->g_Allocator)
// #ifndef NDEBUG
//         .request_validation_layers()
//         .use_default_debug_messenger()
// #endif
//         .build();
//     if (!inst_ret) {
//         Utils::debug_printf("Failed to create Vulkan instance. Error: %s", inst_ret.error().message().c_str());
//         return false;
//     }
//     this->g_Instance = inst_ret.value();
    volkLoadInstance(*this->g_Instance);

    // this->g_Allocator = value(vma::raii::createAllocator(
    //     this->g_Instance, this->g_Device,
    //     vma::AllocatorCreateInfo { {}, this->g_PhysicalDevice }
    // ));

    return true;
}
bool VkRenderer::select_physical_device()
{
    // vkb::PhysicalDeviceSelector selector{this->g_Instance};
    // auto phys_ret = selector.set_surface(this->g_MainWindowData.Surface)
    //     .set_minimum_version(1, 1) // require a vulkan 1.1 capable device
    //     // .require_dedicated_transfer_queue()
    //     .select();
    // if (!phys_ret) {
    //     Utils::debug_printf("Failed to select physical device. Error: %s", phys_ret.error().message().c_str());
    //     return false;
    // }
    // this->g_PhysicalDevice = phys_ret.value();
    // Utils::debug_printf("Successfully selected a physical device: %s", this->g_PhysicalDevice.name.c_str());

    // this->g_QueuesProperties = this->g_PhysicalDevice.getQueueFamilyProperties();
    // // Select the 1st graphics queue family
    // this->g_QueueFamily = this->get_1st_graphics_queue_family_idx();
    // assert(this->g_QueueFamily != (uint32_t)-1);
    return true;
}
bool VkRenderer::create_logical_device()
{
    // vkb::DeviceBuilder device_builder{this->g_PhysicalDevice};
    // // automatically propagate needed data from instance & physical device
    // auto dev_ret = device_builder.build();
    // if (!dev_ret) {
    //     Utils::debug_printf("Failed to select physical device. Error: %s", dev_ret.error().message().c_str());
    //     return false;
    // }
    // this->g_Device = dev_ret.value();
    return true;
}
bool VkRenderer::get_graphics_queue()
{
    // auto graphics_queue_ret = this->g_Device.get_queue(vkb::QueueType::graphics);
    // if (!graphics_queue_ret) {
    //     Utils::debug_printf("Failed to select physical device. Error: %s", graphics_queue_ret.error().message().c_str());
    //     return false;
    // }
    // this->g_Queue = graphics_queue_ret.value();

    // vk::Queue graphicsQueue = this->g_Device.getQueue(this->g_QueueFamily, 0);
    // vk::raii::Queue graphicsQueue = this->g_Device.getQueue(this->g_QueueFamily, 0);
    return true;
}
// bool VkRenderer::create_descriptor_pool()
// {
//     VkResult vk_result;
//     // Create Descriptor Pool
//     // If you wish to load e.g. additional textures you may need to alter pools sizes and maxSets.
//     VkDescriptorPoolSize pool_sizes[] =
//     {
//         { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, IMGUI_IMPL_VULKAN_MINIMUM_IMAGE_SAMPLER_POOL_SIZE },
//     };
//     VkDescriptorPoolCreateInfo pool_info = {};
//     pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
//     pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
//     pool_info.maxSets = 0;
//     for (VkDescriptorPoolSize& pool_size : pool_sizes)
//         pool_info.maxSets += pool_size.descriptorCount;
//     pool_info.poolSizeCount = (uint32_t)IM_COUNTOF(pool_sizes);
//     pool_info.pPoolSizes = pool_sizes;
//     vk_result = vkCreateDescriptorPool(*this->g_Device, &pool_info, this->g_Allocator, &this->g_DescriptorPool);
//     if (VK_SUCCESS != vk_result) {
//         Utils::debug_printf("Detected Vulkan error: %s", VkUtils::vk_to_string(vk_result).c_str());
//         return false;
//     }
//     return true;
// }

vk::DescriptorPoolCreateInfo VkRenderer::_desc_pool_create_info()
{
    // Define pool sizes using vk::DescriptorPoolSize
    static std::vector<vk::DescriptorPoolSize> pool_sizes = {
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

    // try {
    //     // Create the RAII DescriptorPool object directly from g_Device
    //     this->g_DescriptorPool = vk::raii::DescriptorPool(this->g_Device, pool_info);
    // } 
    // catch (const vk::SystemError& err) {
    //     Utils::debug_printf("Detected Vulkan error: %s", err.what());
    //     return false;
    // }

    // return true;
    return pool_info;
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
