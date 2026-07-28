module;
// Dependencies
#include <volk.h>

// C++ standard
#include <vector>

export module vk.utils;

export namespace VkUtils{
    void check_vk_result(VkResult err);
    bool IsExtensionAvailable(const std::vector<VkExtensionProperties>& properties, const char* extension);
    VkPhysicalDevice ImGui_ImplVulkanH_SelectPhysicalDevice(VkInstance instance);
    bool SetupVulkan();
    void CleanupVulkan();
    bool init_pipeline();
    void init_vertex_buffer();
    void set_viewport(VkCommandBuffer _cmd, float const &_w, float const &_h);
    void set_scissor(VkCommandBuffer _cmd, float const &_w, float const &_h);
    void render(VkCommandBuffer _cmd);
}