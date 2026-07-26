module;
// Dependencies
#define VMA_IMPLEMENTATION
// This can only be defined onece in the entire code base (maybe some VMA impl fuctions are defined as static)
#include <vk_mem_alloc.h>
#include <volk.h>
#include <glm/glm.hpp>
#include <backends/imgui_impl_vulkan.h>

// C++ standard
#include <vector>

export module vk.context;

export struct Vertex
{
    glm::vec3 position;
    glm::vec3 color;
};

export class VkContext {
public:
#ifndef NDEBUG
    inline static VkDebugReportCallbackEXT      g_DebugReport = VK_NULL_HANDLE;
#endif
    using VkQueueFamiliesProps = std::vector<VkQueueFamilyProperties>;
    inline static VkAllocationCallbacks*        g_Allocator = nullptr;
    inline static VkInstance                    g_Instance = VK_NULL_HANDLE;
    inline static VkPhysicalDevice              g_PhysicalDevice = VK_NULL_HANDLE;
    inline static VkDevice                      g_Device = VK_NULL_HANDLE;
    inline static uint32_t                      g_QueueFamily = (uint32_t)-1;
    inline static VkQueue                       g_Queue = VK_NULL_HANDLE;
    inline static VkPipelineCache               g_PipelineCache = VK_NULL_HANDLE;
    inline static VkDescriptorPool              g_DescriptorPool = VK_NULL_HANDLE;
    inline static ImGui_ImplVulkanH_Window      g_MainWindowData;
    inline static uint32_t                      g_MinImageCount = 2;
    inline static bool                          g_SwapChainRebuild = false;
    inline static VkQueueFamiliesProps          g_QueuesProperties{};
    inline static VkPipeline                    g_PipeLine = VK_NULL_HANDLE;

    /**
     * The pipeline layout for resources.
     * Not used in this sample, but we still need to provide a dummy one.
    */
    inline static VkPipelineLayout              g_PipelineLayout = VK_NULL_HANDLE;
    inline static VmaAllocator                  g_VmaAllocator = VK_NULL_HANDLE;
    inline static VkBuffer                      g_VertexBuffer = VK_NULL_HANDLE;
    inline static VmaAllocation                 g_VertexBufferAllocation = VK_NULL_HANDLE;

    // Default constructor zero-initializes members nicely
    VkContext() = default;
    ~VkContext() = default;

    // Optional: Delete copy constructor/assignment to avoid accidental copies
    VkContext(const VkContext&) = delete;
    VkContext& operator=(const VkContext&) = delete;
};