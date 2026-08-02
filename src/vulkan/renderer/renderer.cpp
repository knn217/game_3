module;
// Dependencies
#include <vk_mem_alloc.h>
#include <volk.h>
#include <VkBootstrap.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

// C++ standard
#include <vector>

module vk.renderer;

import utils;
import world;
import vk.context;
import vk.utils;

#define SHADER_PATH             "./resources/shaders_compiled/"
#define VERT_PATH               SHADER_PATH "RawTriangle.vert.slang.spv"
#define FRAG_PATH               SHADER_PATH "SolidColor.frag.slang.spv"

static World3d world{};
static auto vertices = world.build_vertices();
int vert_size = vertices.size();
int buff_size = vert_size * sizeof(World3d::Vertex);

VkRenderer::VkRenderer(){}
VkRenderer::~VkRenderer(){}

bool VkRenderer::_init(SDL_Window* _window)
{
    if (!VkUtils::create_instance()) {
        Utils::debug_printf("Failed to create Vulkan instance.");
        return false;
    }
    // Create Window Surface, this surface will be copied into imgui's window data later
    if (!SDL_Vulkan_CreateSurface(_window, VkContext::g_Instance, VkContext::g_Allocator, &VkContext::g_MainWindowData.Surface)) {
        Utils::debug_printf("Failed to create Vulkan surface.");
        return false;
    }
    if (!VkUtils::select_physical_device()) {
        Utils::debug_printf("Failed to select physical device.");
        return false;
    }
    if (!VkUtils::create_logical_device()) {
        Utils::debug_printf("Failed to create logical device.");
        return false;
    }
    if (!VkUtils::get_graphics_queue()) {
        Utils::debug_printf("Failed to get graphics queue.");
        return false;
    }
    if (!VkUtils::create_descriptor_pool()) {
        Utils::debug_printf("Failed to create descriptor pool.");
        return false;
    }
    if (!this->_setup_VMA()) {
        Utils::debug_printf("Failed to setup VMA.");
        return false;
    }
    return true;
}

void VkRenderer::_deinit()
{
    vmaDestroyBuffer(this->_VMA_allocator, this->_vertex_buffer, this->_vert_buffer_alloc);
    vmaDestroyAllocator(this->_VMA_allocator);
    vkDestroyDescriptorPool(VkContext::g_Device, VkContext::g_DescriptorPool, VkContext::g_Allocator);
    vkDestroyPipeline(VkContext::g_Device, this->_pipeline, nullptr);
    vkDestroyPipelineLayout(VkContext::g_Device, this->_pipeline_layout, nullptr);
    vkb::destroy_device(VkContext::g_Device);
    vkb::destroy_instance(VkContext::g_Instance);
}

bool VkRenderer::_setup_VMA()
// Setup Vulkan Memory Alloctor (VMA)
{
    VmaVulkanFunctions vma_vulkan_func{};
    vma_vulkan_func.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
    vma_vulkan_func.vkGetDeviceProcAddr   = vkGetDeviceProcAddr;
    VmaAllocatorCreateInfo allocator_info{};
    allocator_info.physicalDevice   = VkContext::g_PhysicalDevice;
    allocator_info.device           = VkContext::g_Device;
    allocator_info.pVulkanFunctions = &vma_vulkan_func;
    allocator_info.instance         = VkContext::g_Instance;
    VkResult result = vmaCreateAllocator(&allocator_info, &this->_VMA_allocator);
    if (result != VK_SUCCESS)
    {
        Utils::debug_printf("Could not create allocator for VMA allocator.");
        return false;
    }
    return true;
}

bool VkRenderer::_create_pipeline()
{
    // Create a blank pipeline layout.
    // We are not binding any resources to the pipeline in this first sample.
    VkPipelineLayoutCreateInfo layout_info{};
    layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    VkResult vk_result = vkCreatePipelineLayout(VkContext::g_Device, &layout_info, nullptr, &this->_pipeline_layout);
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
        .module = VkUtils::load_shader_module(VERT_PATH),
        .pName  = "main"};
    // Fragment stage of the pipeline
    shader_stages[1] = {
        .sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage  = VK_SHADER_STAGE_FRAGMENT_BIT,
        .module = VkUtils::load_shader_module(FRAG_PATH),
        .pName  = "main"};
    if (!VkContext::g_MainWindowData.RenderPass) {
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
        .renderPass          = VkContext::g_MainWindowData.RenderPass             // We need to specify the render pass up front
    };
    vk_result = vkCreateGraphicsPipelines(VkContext::g_Device, VK_NULL_HANDLE, 1, &pipe, nullptr, &this->_pipeline);
    if (VK_SUCCESS != vk_result) {
        Utils::debug_printf("Failed to create pipeline");
        return false;
    }
    // Pipeline is baked, we can delete the shader modules now.
    vkDestroyShaderModule(VkContext::g_Device, shader_stages[0].module, nullptr);
    vkDestroyShaderModule(VkContext::g_Device, shader_stages[1].module, nullptr);
    return true;
}

void VkRenderer::_render(VkCommandBuffer _cmd)
{
    // Set viewport and scissor dynamically
    VkUtils::set_viewport(_cmd, static_cast<float>(VkContext::g_MainWindowData.Width) ,static_cast<float>(VkContext::g_MainWindowData.Height));
    VkUtils::set_scissor(_cmd, static_cast<float>(VkContext::g_MainWindowData.Width) ,static_cast<float>(VkContext::g_MainWindowData.Height));
    // [1] Bind pipeline
    // Bind the graphics pipeline.
    vkCmdBindPipeline(_cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, this->_pipeline);
    // [2] Bind vertex/index buffers
    // Bind the vertex buffer to source the draw calls from.
    VkDeviceSize offset = {0};
    vkCmdBindVertexBuffers(_cmd, 0, 1, &this->_vertex_buffer, &offset);
    // [3] draw call
    // Draw three vertices with one instance from the currently bound vertex bound.
    vkCmdDraw(_cmd, 3, 1, 0, 0);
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
    VkBufferCreateInfo buffer_info{};
    buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_info.size  = buffer_size;
    buffer_info.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    // We use the Vulkan Memory Allocator to find a memory type that can be written and mapped from the host
    // On most setups this will return a memory type that resides in VRAM and is accessible from the host
    VmaAllocationCreateInfo buffer_alloc_ci{};
    buffer_alloc_ci.flags         = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    buffer_alloc_ci.usage         = VMA_MEMORY_USAGE_AUTO;
    buffer_alloc_ci.requiredFlags = VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    VmaAllocationInfo buffer_alloc_info{};
    vmaCreateBuffer(this->_VMA_allocator, &buffer_info, &buffer_alloc_ci, &this->_vertex_buffer, &this->_vert_buffer_alloc, &buffer_alloc_info);
    if (buffer_alloc_info.pMappedData) {
        memcpy(buffer_alloc_info.pMappedData, vertices.data(), buffer_size);
    } else {
        Utils::debug_printf("Could not map vertex buffer.");
        return false;
    }
    return true;
}

