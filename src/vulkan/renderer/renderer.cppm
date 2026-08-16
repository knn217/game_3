module;
// Dependencies
#define VMA_IMPLEMENTATION // This can only be defined onece in the entire code base (maybe some VMA impl fuctions are defined as static)
#include <vk_mem_alloc.hpp>
#include <vk_mem_alloc_raii.hpp>
#define VULKAN_HPP_DISPATCH_LOADER_DYNAMIC 1
VULKAN_HPP_DEFAULT_DISPATCH_LOADER_DYNAMIC_STORAGE
#include <vk_mem_alloc_imported.hpp>
#include <vk_mem_alloc_static_assertions.hpp>
#include <vulkan/vulkan_raii.hpp>
#include <glm/glm.hpp>
#include <backends/imgui_impl_vulkan.h>
#include <SDL3/SDL.h>
#include <fastgltf/types.hpp>

// C++ standard
#include <filesystem>

export module vk.renderer;

import singleton;
import camera;
import vk.utils;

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
    void _render(VkCommandBuffer _cmd);
    uint32_t get_1st_graphics_queue_family_idx();
    // bool create_descriptor_pool();
    void _move_camera(float const &_x = 0, float const &_y = 0, float const &_z = 0, float const &_yaw = 0, float const &_pitch = 0);
    void _create_pipeline_layout();
    void _create_pipeline();
    void _create_vertex_buffer();
    vk::raii::ShaderModule _load_shader_module(const std::filesystem::path& path);
protected:
    void _connect_events(){}
    void _disconnect_events(){}
    void _upload_storage_buffers();
    void _create_buffers();
    void _upload_verts();
    void _upload_camera();
    void _set_viewport(vk::CommandBuffer _cmd, float const &_w, float const &_h);
    void _set_scissor(vk::CommandBuffer _cmd, float const &_w, float const &_h);
    vk::raii::Instance _create_instance();
    vk::raii::Device _create_device();
    vk::raii::DescriptorPool _create_desc_pool();
    vk::raii::RenderPass _create_render_pass();
public:
    using QueueFamiliesProps = std::vector<vk::QueueFamilyProperties>;
    VkAllocationCallbacks*          g_Allocator = nullptr; // This is not used for now, pass in null to use the default allocators
    vk::raii::Context               g_Context{};
    vk::raii::Instance              g_Instance = nullptr;
#ifndef NDEBUG
    // vk::raii::DebugUtilsMessengerEXT debugUtilsMessenger;
#endif
    vk::raii::PhysicalDevice        g_PhysicalDevice = nullptr;
    QueueFamiliesProps              g_QueuesProperties{};
    uint32_t                        g_QueueFamily = (uint32_t)-1;
    vk::raii::Device                g_Device = nullptr;
    vk::raii::Queue                 g_Queue = nullptr;
    vk::raii::PipelineCache         g_PipelineCache = nullptr;
    vk::raii::DescriptorPool        g_DescriptorPool = nullptr;
    vk::raii::SurfaceKHR            g_Surface = nullptr; // This will be the vk::raii handle to the surface inside g_MainWindowData
    ImGui_ImplVulkanH_Window        g_MainWindowData;
    uint32_t                        g_MinImageCount = 2;
    bool                            g_SwapChainRebuild = false;
    bool                            g_FPS_uncap = false;
private:
    bool _ready = false;
    vma::raii::Allocator            _VMA_allocator = nullptr;
    vma::raii::Buffer               _vertex_buffer = nullptr;
    vk::raii::RenderPass            _render_pass = nullptr; // A separate renderpass from imgui
    vk::raii::PipelineLayout        _pipeline_layout = nullptr;
    vk::raii::Pipeline              _pipeline = nullptr;

    fastgltf::Asset                 _asset;
    Camera _camera{};
    // bool _camera_changed = false; // Turns out uniform buffer does not persist in SDL GPU design
};