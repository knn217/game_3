module;
// Dependencies
#define VMA_IMPLEMENTATION // This can only be defined onece in the entire code base (maybe some VMA impl fuctions are defined as static)
#include <vk_mem_alloc.h>
#include <volk.h>
#include <VkBootstrap.h>
#include <glm/glm.hpp>
#include <backends/imgui_impl_vulkan.h>
#include <SDL3/SDL.h>

// C++ standard
#include <filesystem>

export module vk.renderer;

import singleton;
import camera;

export struct Vertex
{
    glm::vec3 position;
    glm::vec3 color;
};

export class VkRenderer : public Singleton<VkRenderer> {
public:
    VkRenderer();
    ~VkRenderer();
    bool _init(SDL_Window* _window);
    void _deinit();
    bool _setup_VMA();
    bool _create_pipeline();
    void _render(VkCommandBuffer _cmd);
    bool _init_vertex_buffer();
    VkShaderModule load_shader_module(const std::filesystem::path& path);
    uint32_t get_1st_graphics_queue_family_idx();
    bool create_instance();
    bool select_physical_device();
    bool create_logical_device();
    bool get_graphics_queue();
    bool create_descriptor_pool();
    void set_viewport(VkCommandBuffer _cmd, float const &_w, float const &_h);
    void set_scissor(VkCommandBuffer _cmd, float const &_w, float const &_h);
    void _move_camera(float const &_x = 0, float const &_y = 0, float const &_z = 0, float const &_yaw = 0, float const &_pitch = 0);
protected:
    void _connect_events(){}
    void _disconnect_events(){}
    void _upload_storage_buffers();
    void _create_buffers();
    void _upload_verts();
    void _upload_camera();
public:
    using VkQueueFamiliesProps = std::vector<VkQueueFamilyProperties>;
    VkAllocationCallbacks*        g_Allocator = nullptr; // This is not used for now, pass in null to use the default allocators
    vkb::Instance                 g_Instance{};
    vkb::PhysicalDevice           g_PhysicalDevice{};
    vkb::Device                   g_Device{};
    uint32_t                      g_QueueFamily = (uint32_t)-1;
    VkQueue                       g_Queue = VK_NULL_HANDLE;
    VkPipelineCache               g_PipelineCache = VK_NULL_HANDLE;
    VkDescriptorPool              g_DescriptorPool = VK_NULL_HANDLE;
    ImGui_ImplVulkanH_Window      g_MainWindowData;
    uint32_t                      g_MinImageCount = 2;
    bool                          g_SwapChainRebuild = false;
    VkQueueFamiliesProps          g_QueuesProperties{};
private:
    bool _ready = false;
    VmaAllocator _VMA_allocator = VK_NULL_HANDLE;
    VmaAllocation _vert_buffer_alloc = VK_NULL_HANDLE;
    VkBuffer _vertex_buffer = VK_NULL_HANDLE;
    VkPipelineLayout _pipeline_layout = VK_NULL_HANDLE;
    VkPipeline _pipeline = VK_NULL_HANDLE;

    Camera _camera{};
    // bool _camera_changed = false; // Turns out uniform buffer does not persist in SDL GPU design
};