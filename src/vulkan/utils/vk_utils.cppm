module;
// Dependencies
#include <vulkan/vulkan.h>

// C++ standard
#include <vector>

export module vk.utils;

export namespace VkUtils{
    void check_vk_result(VkResult err);
    VKAPI_ATTR VkBool32 VKAPI_CALL debug_report(VkDebugReportFlagsEXT flags, VkDebugReportObjectTypeEXT objectType,
        uint64_t object, size_t location, int32_t messageCode, const char* pLayerPrefix, const char* pMessage, void* pUserData);
    bool IsExtensionAvailable(const std::vector<VkExtensionProperties>& properties, const char* extension);
    VkPhysicalDevice ImGui_ImplVulkanH_SelectPhysicalDevice(VkInstance instance);
    uint32_t ImGui_ImplVulkanH_SelectQueueFamilyIndex(VkPhysicalDevice physical_device);
    void SetupVulkan(std::vector<const char*> instance_extensions);
    void CleanupVulkan();
}