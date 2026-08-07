module;
// Dependencies
#define VMA_IMPLEMENTATION // This can only be defined onece in the entire code base (maybe some VMA impl fuctions are defined as static)
#include <vk_mem_alloc.hpp>
#include <vk_mem_alloc_raii.hpp>
// VULKAN_HPP_DEFAULT_DISPATCH_LOADER_DYNAMIC_STORAGE
#include <vk_mem_alloc_imported.hpp>
#include <vk_mem_alloc_static_assertions.hpp>
#include <vulkan/vulkan_raii.hpp>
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

// Use value() for vk::raii functions that can return different types depending on define
template<class T> T value(T&& t) { return std::forward<T>(t); }
template<class T> T value(vk::ResultValue<T>&& t) { return std::forward<T>(t.value); }
#ifdef VULKAN_HPP_EXPECTED
template<class T> T value(VULKAN_HPP_EXPECTED<T, vk::Result>&& t) { return std::forward<T>(t.value()); }
#endif

static constexpr float QUEUE_PRIORITY[] { 1.0f };
static constexpr vk::DeviceQueueCreateInfo QUEUE_CREATE_INFO { {}, 0, 1, QUEUE_PRIORITY };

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
    // bool create_descriptor_pool();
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
    vk::InstanceCreateInfo _instance_create_info();
    vk::DescriptorPoolCreateInfo _desc_pool_create_info();
public:
    using QueueFamiliesProps = std::vector<vk::QueueFamilyProperties>;
    VkAllocationCallbacks*        g_Allocator = nullptr; // This is not used for now, pass in null to use the default allocators
    vk::raii::Context             g_Context{};
    vk::raii::Instance            g_Instance = value(g_Context.createInstance(this->_instance_create_info()));
#ifndef NDEBUG
    // vk::raii::DebugUtilsMessengerEXT debugUtilsMessenger;
#endif
    vk::raii::PhysicalDevice      g_PhysicalDevice = value(g_Instance.enumeratePhysicalDevices())[0];
    vk::raii::Device              g_Device = value(g_PhysicalDevice.createDevice(vk::DeviceCreateInfo { {}, QUEUE_CREATE_INFO }));
    QueueFamiliesProps            g_QueuesProperties = this->g_PhysicalDevice.getQueueFamilyProperties();
    uint32_t                      g_QueueFamily = this->get_1st_graphics_queue_family_idx();
    // vk::Queue                     g_Queue = VK_NULL_HANDLE;
    vk::raii::Queue               g_Queue = value(g_Device.getQueue(this->g_QueueFamily, 0));
    vk::raii::PipelineCache       g_PipelineCache = VK_NULL_HANDLE;
    // VkDescriptorPool              g_DescriptorPool = VK_NULL_HANDLE;
    vk::raii::DescriptorPool      g_DescriptorPool = value(g_Device.createDescriptorPool(this->_desc_pool_create_info())); // Default empty handle
    // vk::raii::DescriptorPool      g_DescriptorPool = value(g_Device.createDescriptorPool(g_DescriptorPoolCreateInfo));
    ImGui_ImplVulkanH_Window      g_MainWindowData;
    uint32_t                      g_MinImageCount = 2;
    bool                          g_SwapChainRebuild = false;
private:
    bool _ready = false;
    vma::raii::Allocator            _VMA_allocator = value(vma::raii::createAllocator(g_Instance, g_Device, vma::AllocatorCreateInfo {{}, g_PhysicalDevice}));
    // vma::raii::Allocation           _vert_buffer_alloc = VK_NULL_HANDLE;
    vma::raii::Buffer               _vertex_buffer = value(_VMA_allocator.createBuffer(
      vk::BufferCreateInfo { {}, 1024, vk::BufferUsageFlagBits::eTransferSrc },
      vma::AllocationCreateInfo { vma::AllocationCreateFlagBits::eHostAccessSequentialWrite, vma::MemoryUsage::eAuto }));
    vk::raii::PipelineLayout        _pipeline_layout = VK_NULL_HANDLE;
    vk::raii::Pipeline              _pipeline = VK_NULL_HANDLE;

    Camera _camera{};
    // bool _camera_changed = false; // Turns out uniform buffer does not persist in SDL GPU design
};