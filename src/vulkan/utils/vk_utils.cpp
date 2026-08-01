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

    #define VK_CHECK(x)                                                                     \
    do                                                                                      \
    {                                                                                       \
        VkResult vk_result = x;                                                             \
        if (VK_SUCCESS != vk_result)                                                        \
        {                                                                                   \
            throw std::runtime_error("Detected Vulkan error: " + vk_to_string(vk_result));  \
        }                                                                                   \
    } while (0)

    void check_vk_result(VkResult vk_result)
    {
        if (VK_SUCCESS == vk_result)
            return;
        fprintf(stderr, "[vulkan] Error: VkResult = %s\n", vk_to_string(vk_result).c_str());
        if (vk_result < 0)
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

    uint32_t get_1st_graphics_queue_family_idx()
    {
        for (uint32_t i = 0; i < VkContext::g_QueuesProperties.size(); i++)
            if (VkContext::g_QueuesProperties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
                return i;
        return (uint32_t)-1;
    }

    bool create_instance()
    {
        volkInitialize();
        vkb::InstanceBuilder builder;
        auto inst_ret = builder.set_app_name("Example Vulkan Application")
            .set_allocation_callbacks(VkContext::g_Allocator)
#ifndef NDEBUG
            .request_validation_layers()
            .use_default_debug_messenger()
#endif
            .build();
        if (!inst_ret) {
            Utils::debug_printf("Failed to create Vulkan instance. Error: %s", inst_ret.error().message().c_str());
            return false;
        }
        VkContext::g_Instance = inst_ret.value();
        volkLoadInstance(VkContext::g_Instance);
        return true;
    }

    bool select_physical_device()
    {
        vkb::PhysicalDeviceSelector selector{VkContext::g_Instance};
        auto phys_ret = selector.set_surface(VkContext::g_MainWindowData.Surface)
            .set_minimum_version(1, 1) // require a vulkan 1.1 capable device
            // .require_dedicated_transfer_queue()
            .select();
        if (!phys_ret) {
            Utils::debug_printf("Failed to select physical device. Error: %s", phys_ret.error().message().c_str());
            return false;
        }
        VkContext::g_PhysicalDevice = phys_ret.value();
        Utils::debug_printf("Successfully selected a physical device: %s", VkContext::g_PhysicalDevice.name.c_str());
        VkContext::g_QueuesProperties = VkContext::g_PhysicalDevice.get_queue_families();
        // Select the 1st graphics queue family
        VkContext::g_QueueFamily = VkUtils::get_1st_graphics_queue_family_idx();
        assert(VkContext::g_QueueFamily != (uint32_t)-1);
        return true;
    }

    bool create_logical_device()
    {
        vkb::DeviceBuilder device_builder{VkContext::g_PhysicalDevice};
        // automatically propagate needed data from instance & physical device
        auto dev_ret = device_builder.build();
        if (!dev_ret) {
            Utils::debug_printf("Failed to select physical device. Error: %s", dev_ret.error().message().c_str());
            return false;
        }
        VkContext::g_Device = dev_ret.value();
        return true;
    }

    bool get_graphics_queue()
    {
        auto graphics_queue_ret = VkContext::g_Device.get_queue(vkb::QueueType::graphics);
        if (!graphics_queue_ret) {
            Utils::debug_printf("Failed to select physical device. Error: %s", graphics_queue_ret.error().message().c_str());
            return false;
        }
        VkContext::g_Queue = graphics_queue_ret.value();
        return true;
    }

    bool setup_vulkan_memory_allocator()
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
            Utils::debug_printf("Could not create allocator for VMA allocator.");
            return false;
        }
        return true;
    }

    bool create_descriptor_pool()
    {
        VkResult vk_result;
        // Create Descriptor Pool
        // If you wish to load e.g. additional textures you may need to alter pools sizes and maxSets.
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
        vk_result = vkCreateDescriptorPool(VkContext::g_Device, &pool_info, VkContext::g_Allocator, &VkContext::g_DescriptorPool);
        if (VK_SUCCESS != vk_result) {
            Utils::debug_printf("Detected Vulkan error: %s", vk_to_string(vk_result).c_str());
            return false;
        }

        return true;
    }

    void CleanupVulkan()
    {
        vkDestroyDescriptorPool(VkContext::g_Device, VkContext::g_DescriptorPool, VkContext::g_Allocator);
        vkb::destroy_device(VkContext::g_Device);
        vkb::destroy_instance(VkContext::g_Instance);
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