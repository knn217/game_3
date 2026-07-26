module;
// Dependencies
#include <volk.h>

// C++ standard
#include <vector>

export module vk.utils;

export namespace VkUtils{
    void check_vk_result(VkResult err);
    VKAPI_ATTR VkBool32 VKAPI_CALL debug_report(VkDebugReportFlagsEXT flags, VkDebugReportObjectTypeEXT objectType,
        uint64_t object, size_t location, int32_t messageCode, const char* pLayerPrefix, const char* pMessage, void* pUserData);
    bool IsExtensionAvailable(const std::vector<VkExtensionProperties>& properties, const char* extension);
    VkPhysicalDevice ImGui_ImplVulkanH_SelectPhysicalDevice(VkInstance instance);
    void SetupVulkan(std::vector<const char*> instance_extensions);
    void CleanupVulkan();
    bool init_pipeline();
    void init_vertex_buffer();
    void set_viewport(VkCommandBuffer _cmd, float const &_w, float const &_h);
    void set_scissor(VkCommandBuffer _cmd, float const &_w, float const &_h);
    void render(VkCommandBuffer _cmd);
}