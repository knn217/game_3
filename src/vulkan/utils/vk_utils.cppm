module;
// Dependencies
#include <volk.h>

// C++ standard
#include <vector>

export module vk.utils;

export namespace VkUtils{
    void check_vk_result(VkResult err);
    bool IsExtensionAvailable(const std::vector<VkExtensionProperties>& properties, const char* extension);
    bool create_instance();
    bool select_physical_device();
    bool create_logical_device();
    bool get_graphics_queue();
    bool setup_vulkan_memory_allocator();
    bool create_descriptor_pool();
    void CleanupVulkan();
    bool init_pipeline();
    void init_vertex_buffer();
    void set_viewport(VkCommandBuffer _cmd, float const &_w, float const &_h);
    void set_scissor(VkCommandBuffer _cmd, float const &_w, float const &_h);
    void render(VkCommandBuffer _cmd);
}