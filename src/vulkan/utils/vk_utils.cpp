module;
// Dependencies
#include <vk_mem_alloc.h>
#include <volk.h>
#include <VkBootstrap.h>

// C++ standard
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cassert>
#include <stdexcept>
#include <filesystem>
#include <fstream>

module vk.utils;

import utils;
import vk.context;

#define IMGUI_IMPL_VULKAN_MINIMUM_IMAGE_SAMPLER_POOL_SIZE   (8)     // Minimum per atlas
#define IM_COUNTOF(_ARR)            ((int)(sizeof(_ARR) / sizeof(*(_ARR))))     // Size of a static C-style array. Don't use on pointers!
#define SHADER_PATH             "./resources/shaders_compiled/"
#define VERT_PATH               SHADER_PATH "RawTriangle.vert.hlsl.spv"
#define FRAG_PATH               SHADER_PATH "SolidColor.frag.hlsl.spv"

namespace VkUtils{
    const std::string vk_to_string(VkResult result)
    {
        switch (result)
        {
#define STR(r)   \
    case VK_##r: \
        return #r
            STR(NOT_READY);
            STR(TIMEOUT);
            STR(EVENT_SET);
            STR(EVENT_RESET);
            STR(INCOMPLETE);
            STR(ERROR_OUT_OF_HOST_MEMORY);
            STR(ERROR_OUT_OF_DEVICE_MEMORY);
            STR(ERROR_INITIALIZATION_FAILED);
            STR(ERROR_DEVICE_LOST);
            STR(ERROR_MEMORY_MAP_FAILED);
            STR(ERROR_LAYER_NOT_PRESENT);
            STR(ERROR_EXTENSION_NOT_PRESENT);
            STR(ERROR_FEATURE_NOT_PRESENT);
            STR(ERROR_INCOMPATIBLE_DRIVER);
            STR(ERROR_TOO_MANY_OBJECTS);
            STR(ERROR_FORMAT_NOT_SUPPORTED);
            STR(ERROR_FRAGMENTED_POOL);
            STR(ERROR_UNKNOWN);
            STR(ERROR_OUT_OF_POOL_MEMORY);
            STR(ERROR_INVALID_EXTERNAL_HANDLE);
            STR(ERROR_FRAGMENTATION);
            STR(ERROR_INVALID_OPAQUE_CAPTURE_ADDRESS);
            STR(PIPELINE_COMPILE_REQUIRED);
            STR(ERROR_SURFACE_LOST_KHR);
            STR(ERROR_NATIVE_WINDOW_IN_USE_KHR);
            STR(SUBOPTIMAL_KHR);
            STR(ERROR_OUT_OF_DATE_KHR);
            STR(ERROR_INCOMPATIBLE_DISPLAY_KHR);
            STR(ERROR_VALIDATION_FAILED_EXT);
            STR(ERROR_INVALID_SHADER_NV);
#undef STR
        default:
            return "UNKNOWN_ERROR";
        }
    }

    #define VK_CHECK(x)                                                                \
    do                                                                                 \
    {                                                                                  \
        VkResult err = x;                                                              \
        if (err)                                                                       \
        {                                                                              \
            throw std::runtime_error("Detected Vulkan error: " + vk_to_string(err)); \
        }                                                                              \
    } while (0)

    void check_vk_result(VkResult err)
    {
        if (err == VK_SUCCESS)
            return;
        fprintf(stderr, "[vulkan] Error: VkResult = %s\n", vk_to_string(err).c_str());
        if (err < 0)
            abort();
    }

    VkShaderModule load_shader_module(const std::filesystem::path& path)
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

        VkDevice device = VkContext::g_Device;
        VkShaderModule result = nullptr;
        VK_CHECK(vkCreateShaderModule(device, &shaderModuleCI, nullptr, &result));
        return result;
    }


    bool init_pipeline()
    {
        // Create a blank pipeline layout.
        // We are not binding any resources to the pipeline in this first sample.
        VkPipelineLayoutCreateInfo layout_info{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        VK_CHECK(vkCreatePipelineLayout(VkContext::g_Device, &layout_info, nullptr, &VkContext::g_PipelineLayout));

        // The Vertex input properties define the interface between the vertex buffer and the vertex shader.

        // Specify we will use triangle lists to draw geometry.
        VkPipelineInputAssemblyStateCreateInfo input_assembly{
            .sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
            .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

        // Define the vertex input binding.
        VkVertexInputBindingDescription binding_description{
            .binding   = 0,
            .stride    = sizeof(Vertex),
            .inputRate = VK_VERTEX_INPUT_RATE_VERTEX};

        // Define the vertex input attribute.
        std::array<VkVertexInputAttributeDescription, 2> attribute_descriptions{
            {{.location = 0, .binding = 0, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(Vertex, position)},
             {.location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(Vertex, color)}}};

        // Define the pipeline vertex input.
        VkPipelineVertexInputStateCreateInfo vertex_input{
            .sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
            .vertexBindingDescriptionCount   = 1,
            .pVertexBindingDescriptions      = &binding_description,
            .vertexAttributeDescriptionCount = static_cast<uint32_t>(attribute_descriptions.size()),
            .pVertexAttributeDescriptions    = attribute_descriptions.data()};

        // Specify rasterization state.
        VkPipelineRasterizationStateCreateInfo raster{
            .sType     = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
            // .cullMode  = VK_CULL_MODE_BACK_BIT,
            .cullMode  = VK_CULL_MODE_NONE,
            .frontFace = VK_FRONT_FACE_CLOCKWISE,
            .lineWidth = 1.0f};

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

        VkPipelineColorBlendStateCreateInfo blend{
            .sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
            .attachmentCount = 1,
            .pAttachments    = &blend_attachment};

        // We will have one viewport and scissor box.
        VkPipelineViewportStateCreateInfo viewport{
            .sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
            .viewportCount = 1,
            .scissorCount  = 1};

        // Enable depth testing.
        VkPipelineDepthStencilStateCreateInfo depth_stencil{};
        depth_stencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depth_stencil.depthTestEnable = VK_TRUE;
        depth_stencil.depthWriteEnable = VK_TRUE;
        depth_stencil.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;

        // No multisampling.
        VkPipelineMultisampleStateCreateInfo multisample{
            .sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
            .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT};

        // Specify that these states will be dynamic, i.e. not part of pipeline state object.
        std::array<VkDynamicState, 2> dynamics{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};

        VkPipelineDynamicStateCreateInfo dynamic{
            .sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
            .dynamicStateCount = static_cast<uint32_t>(dynamics.size()),
            .pDynamicStates    = dynamics.data()};

        // Load our SPIR-V shaders.

        // Samples support different shading languages, all of which are offline compiled to SPIR-V, the shader format that Vulkan uses.
        // The shading language to load for can be selected via command line
        std::string shader_folder{""};
        // switch (get_shading_language())
        // {
        //     case vkb::ShadingLanguage::HLSL:
        //         shader_folder = "hlsl";
        //         break;
        //     case vkb::ShadingLanguage::SLANG:
        //         shader_folder = "slang";
        //         break;
        //     default:
        //         shader_folder = "glsl";
        // }

        std::array<VkPipelineShaderStageCreateInfo, 2> shader_stages{};

        // Vertex stage of the pipeline
        shader_stages[0] = {
            .sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage  = VK_SHADER_STAGE_VERTEX_BIT,
            .module = load_shader_module(VERT_PATH),
            .pName  = "main"};

        // Fragment stage of the pipeline
        shader_stages[1] = {
            .sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage  = VK_SHADER_STAGE_FRAGMENT_BIT,
            .module = load_shader_module(FRAG_PATH),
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
            .layout              = VkContext::g_PipelineLayout,        // We need to specify the pipeline layout up front
            .renderPass          = VkContext::g_MainWindowData.RenderPass             // We need to specify the render pass up front
        };

        VK_CHECK(vkCreateGraphicsPipelines(VkContext::g_Device, VK_NULL_HANDLE, 1, &pipe, nullptr, &VkContext::g_PipeLine));

        // Pipeline is baked, we can delete the shader modules now.
        vkDestroyShaderModule(VkContext::g_Device, shader_stages[0].module, nullptr);
        vkDestroyShaderModule(VkContext::g_Device, shader_stages[1].module, nullptr);

        return true;
    }

    VKAPI_ATTR VkBool32 VKAPI_CALL debug_report(VkDebugReportFlagsEXT flags, VkDebugReportObjectTypeEXT objectType,
        uint64_t object, size_t location, int32_t messageCode, const char* pLayerPrefix, const char* pMessage, void* pUserData)
    {
    #ifndef NDEBUG
        (void)flags; (void)object; (void)location; (void)messageCode; (void)pUserData; (void)pLayerPrefix; // Unused arguments
        fprintf(stderr, "[vulkan] Debug report from ObjectType: %i\nMessage: %s\n\n", objectType, pMessage);
    #endif
        return VK_FALSE;
    }

    bool IsExtensionAvailable(const std::vector<VkExtensionProperties>& properties, const char* extension)
    {
        for (const VkExtensionProperties& p : properties)
            if (strcmp(p.extensionName, extension) == 0)
                return true;
        return false;
    }

    VkPhysicalDevice ImGui_ImplVulkanH_SelectPhysicalDevice(VkInstance instance)
    {
        uint32_t gpu_count;
        VkResult err = vkEnumeratePhysicalDevices(instance, &gpu_count, nullptr);
        check_vk_result(err);
        assert(gpu_count > 0);

        std::vector<VkPhysicalDevice> gpus;
        gpus.resize(gpu_count);
        err = vkEnumeratePhysicalDevices(instance, &gpu_count, gpus.data());
        check_vk_result(err);

        // If a number >1 of GPUs got reported, find discrete GPU if present, or use first one available. This covers
        // most common cases (multi-gpu/integrated+dedicated graphics). Handling more complicated setups (multiple
        // dedicated GPUs) is out of scope of this sample.
        for (VkPhysicalDevice& device : gpus)
        {
            VkPhysicalDeviceProperties properties;
            vkGetPhysicalDeviceProperties(device, &properties);
            if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
                return device;
        }

        // Use first GPU (Integrated) is a Discrete one is not available.
        if (gpu_count > 0)
            return gpus[0];
        return VK_NULL_HANDLE;
    }

    void init_vertex_buffer()
    {
        // Vertex data for a single colored triangle
        const std::vector<Vertex> vertices = {
            {{0.5f, -0.5f, 0.5f}, {1.0f, 0.0f, 0.0f}},
            {{0.5f, 0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}},
            {{-0.5f, 0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}}};

        const VkDeviceSize buffer_size = sizeof(vertices[0]) * vertices.size();

        // Copy Vertex data to a buffer accessible by the device

        VkBufferCreateInfo buffer_info{
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size  = buffer_size,
            .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT};

        // We use the Vulkan Memory Allocator to find a memory type that can be written and mapped from the host
        // On most setups this will return a memory type that resides in VRAM and is accessible from the host
        VmaAllocationCreateInfo buffer_alloc_ci{
            .flags         = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
            .usage         = VMA_MEMORY_USAGE_AUTO,
            .requiredFlags = VK_MEMORY_PROPERTY_HOST_COHERENT_BIT};

        VmaAllocationInfo buffer_alloc_info{};
        vmaCreateBuffer(VkContext::g_VmaAllocator, &buffer_info, &buffer_alloc_ci, &VkContext::g_VertexBuffer, &VkContext::g_VertexBufferAllocation, &buffer_alloc_info);
        if (buffer_alloc_info.pMappedData)
        {
            memcpy(buffer_alloc_info.pMappedData, vertices.data(), buffer_size);
        }
        else
        {
            throw std::runtime_error("Could not map vertex buffer.");
        }
    }

    void globalize_device_queue_families_props(VkPhysicalDevice physical_device)
    {
        uint32_t count;
        vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &count, nullptr);
        VkContext::g_QueuesProperties.resize((int)count);
        vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &count, VkContext::g_QueuesProperties.data());
    }

    uint32_t get_1st_graphics_queue_family_idx()
    {
        for (uint32_t i = 0; i < VkContext::g_QueuesProperties.size(); i++)
            if (VkContext::g_QueuesProperties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
                return i;
        return (uint32_t)-1;
    }


    void SetupVulkan(std::vector<const char*> instance_extensions)
    {
        VkResult err;
        volkInitialize();

        // Create Vulkan Instance
        {
            VkInstanceCreateInfo create_info = {};
            create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;

            // Enumerate available extensions
            uint32_t properties_count;
            std::vector<VkExtensionProperties> properties;
            vkEnumerateInstanceExtensionProperties(nullptr, &properties_count, nullptr);
            properties.resize(properties_count);
            err = vkEnumerateInstanceExtensionProperties(nullptr, &properties_count, properties.data());
            check_vk_result(err);

            // Enable required extensions
            if (IsExtensionAvailable(properties, VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME))
                instance_extensions.push_back(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
    #ifdef VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME
            if (IsExtensionAvailable(properties, VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME))
            {
                instance_extensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
                create_info.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
            }
    #endif

            // Enabling validation layers
    #ifndef NDEBUG
            const char* layers[] = { "VK_LAYER_KHRONOS_validation" };
            create_info.enabledLayerCount = 1;
            create_info.ppEnabledLayerNames = layers;
            instance_extensions.push_back("VK_EXT_debug_report");
    #endif

            // Create Vulkan Instance
            create_info.enabledExtensionCount = (uint32_t)instance_extensions.size();
            create_info.ppEnabledExtensionNames = instance_extensions.data();
            err = vkCreateInstance(&create_info, VkContext::g_Allocator, &VkContext::g_Instance);
            check_vk_result(err);
            volkLoadInstance(VkContext::g_Instance);

            // Setup the debug report callback
    #ifndef NDEBUG
            auto f_vkCreateDebugReportCallbackEXT = (PFN_vkCreateDebugReportCallbackEXT)vkGetInstanceProcAddr(VkContext::g_Instance, "vkCreateDebugReportCallbackEXT");
            assert(f_vkCreateDebugReportCallbackEXT != nullptr);
            VkDebugReportCallbackCreateInfoEXT debug_report_ci = {};
            debug_report_ci.sType = VK_STRUCTURE_TYPE_DEBUG_REPORT_CALLBACK_CREATE_INFO_EXT;
            debug_report_ci.flags = VK_DEBUG_REPORT_ERROR_BIT_EXT | VK_DEBUG_REPORT_WARNING_BIT_EXT | VK_DEBUG_REPORT_PERFORMANCE_WARNING_BIT_EXT;
            debug_report_ci.pfnCallback = debug_report;
            debug_report_ci.pUserData = nullptr;
            err = f_vkCreateDebugReportCallbackEXT(VkContext::g_Instance, &debug_report_ci, VkContext::g_Allocator, &VkContext::g_DebugReport);
            check_vk_result(err);
    #endif
        }

        // Select Physical Device (GPU)
        VkContext::g_PhysicalDevice = VkUtils::ImGui_ImplVulkanH_SelectPhysicalDevice(VkContext::g_Instance);
        assert(VkContext::g_PhysicalDevice != VK_NULL_HANDLE);
        VkUtils::globalize_device_queue_families_props(VkContext::g_PhysicalDevice);

        // Select the 1st graphics queue family
        VkContext::g_QueueFamily = VkUtils::get_1st_graphics_queue_family_idx();
        assert(VkContext::g_QueueFamily != (uint32_t)-1);

        // Create Logical Device (with 1 queue)
        {
            std::vector<const char*> device_extensions;
            device_extensions.push_back("VK_KHR_swapchain");

            // Enumerate physical device extension
            uint32_t properties_count;
            std::vector<VkExtensionProperties> properties;
            vkEnumerateDeviceExtensionProperties(VkContext::g_PhysicalDevice, nullptr, &properties_count, nullptr);
            properties.resize(properties_count);
            vkEnumerateDeviceExtensionProperties(VkContext::g_PhysicalDevice, nullptr, &properties_count, properties.data());
    #ifdef VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME
            if (IsExtensionAvailable(properties, VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME))
                device_extensions.push_back(VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME);
    #endif

            const float queue_priority[] = { 1.0f };
            VkDeviceQueueCreateInfo queue_info[1] = {};
            queue_info[0].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            queue_info[0].queueFamilyIndex = VkContext::g_QueueFamily;
            queue_info[0].queueCount = 1;
            queue_info[0].pQueuePriorities = queue_priority;
            VkDeviceCreateInfo create_info = {};
            create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
            create_info.queueCreateInfoCount = sizeof(queue_info) / sizeof(queue_info[0]);
            create_info.pQueueCreateInfos = queue_info;
            create_info.enabledExtensionCount = (uint32_t)device_extensions.size();
            create_info.ppEnabledExtensionNames = device_extensions.data();
            err = vkCreateDevice(VkContext::g_PhysicalDevice, &create_info, VkContext::g_Allocator, &VkContext::g_Device);
            check_vk_result(err);
            vkGetDeviceQueue(VkContext::g_Device, VkContext::g_QueueFamily, 0, &VkContext::g_Queue);
        }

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
            VkResult result = vmaCreateAllocator(&allocator_info, &VkContext::g_VmaAllocator);
            if (result != VK_SUCCESS)
            {
                throw std::runtime_error("Could not create allocator for VMA allocator");
            }
        }

        // Create Descriptor Pool
        // If you wish to load e.g. additional textures you may need to alter pools sizes and maxSets.
        {
            VkDescriptorPoolSize pool_sizes[] =
            {
                { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, IMGUI_IMPL_VULKAN_MINIMUM_IMAGE_SAMPLER_POOL_SIZE },
            };
            VkDescriptorPoolCreateInfo pool_info = {};
            pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
            pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
            pool_info.maxSets = 0;
            for (VkDescriptorPoolSize& pool_size : pool_sizes)
                pool_info.maxSets += pool_size.descriptorCount;
            pool_info.poolSizeCount = (uint32_t)IM_COUNTOF(pool_sizes);
            pool_info.pPoolSizes = pool_sizes;
            err = vkCreateDescriptorPool(VkContext::g_Device, &pool_info, VkContext::g_Allocator, &VkContext::g_DescriptorPool);
            check_vk_result(err);
        }

        // Make imgui stop clearing
        // VkContext::g_MainWindowData.AttachmentDesc.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    }

    void CleanupVulkan()
    {
        vkDestroyDescriptorPool(VkContext::g_Device, VkContext::g_DescriptorPool, VkContext::g_Allocator);

    #ifndef NDEBUG
        // Remove the debug report callback
        auto f_vkDestroyDebugReportCallbackEXT = (PFN_vkDestroyDebugReportCallbackEXT)vkGetInstanceProcAddr(VkContext::g_Instance, "vkDestroyDebugReportCallbackEXT");
        f_vkDestroyDebugReportCallbackEXT(VkContext::g_Instance, VkContext::g_DebugReport, VkContext::g_Allocator);
    #endif

        vkDestroyDevice(VkContext::g_Device, VkContext::g_Allocator);
        vkDestroyInstance(VkContext::g_Instance, VkContext::g_Allocator);
    }

    void set_viewport(VkCommandBuffer _cmd, float const &_w, float const &_h)
    {
        // Set viewport dynamically
        VkViewport vp{};
        vp.width    = _w;
        vp.height   = _h;
        vp.minDepth = 0.0f;
        vp.maxDepth = 1.0f;
        vkCmdSetViewport(_cmd, 0, 1, &vp);
    }

    void set_scissor(VkCommandBuffer _cmd, float const &_w, float const &_h)
    {
        // Set scissor dynamically
        VkRect2D scissor{};
        scissor.extent.width  = _w;
        scissor.extent.height = _h;
        vkCmdSetScissor(_cmd, 0, 1, &scissor);
    }
    void render(VkCommandBuffer _cmd)
    {
        // Set viewport and scissor dynamically
        VkUtils::set_viewport(_cmd, static_cast<float>(VkContext::g_MainWindowData.Width) ,static_cast<float>(VkContext::g_MainWindowData.Height));
        VkUtils::set_scissor(_cmd, static_cast<float>(VkContext::g_MainWindowData.Width) ,static_cast<float>(VkContext::g_MainWindowData.Height));

        // [1] Bind pipeline
        // Bind the graphics pipeline.
        vkCmdBindPipeline(_cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, VkContext::g_PipeLine);

        // [2] Bind vertex/index buffers
        // Bind the vertex buffer to source the draw calls from.
        VkDeviceSize offset = {0};
        vkCmdBindVertexBuffers(_cmd, 0, 1, &VkContext::g_VertexBuffer, &offset);

        // [3] draw call
        // Draw three vertices with one instance from the currently bound vertex bound.
        vkCmdDraw(_cmd, 3, 1, 0, 0);
    }
}