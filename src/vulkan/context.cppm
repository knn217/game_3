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

struct SwapchainDimensions
{
    uint32_t width = 0; // Width of the swapchain.
    uint32_t height = 0; // Height of the swapchain.
    VkFormat format = VK_FORMAT_UNDEFINED; // Pixel format of the swapchain.
};
struct PerFrame
{
    VkFence         queue_submit_fence          = VK_NULL_HANDLE;
    VkCommandPool   primary_command_pool        = VK_NULL_HANDLE;
    VkCommandBuffer primary_command_buffer      = VK_NULL_HANDLE;
    VkSemaphore     swapchain_acquire_semaphore = VK_NULL_HANDLE;
    VkSemaphore     swapchain_release_semaphore = VK_NULL_HANDLE;
};
export struct Vertex
{
    glm::vec3 position;
    glm::vec3 color;
};

export class VkContext {
public:
#ifdef _DEBUG
#define APP_USE_VULKAN_DEBUG_REPORT
    VkDebugReportCallbackEXT g_DebugReport = VK_NULL_HANDLE;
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
    inline static VkSurfaceKHR                  g_Surface = VK_NULL_HANDLE;
    inline static ImGui_ImplVulkanH_Window      g_MainWindowData;
    inline static uint32_t                      g_MinImageCount = 2;
    inline static bool                          g_SwapChainRebuild = false;
    inline static VkQueueFamiliesProps          g_QueuesProperties{};
    inline static VkPipeline                    g_PipeLine = VK_NULL_HANDLE;

    inline static VkSwapchainKHR                g_Swapchain = VK_NULL_HANDLE; // The swapchain.
    inline static SwapchainDimensions           g_SwapchainDimensions; // The swapchain dimensions.
    inline static int32_t                       g_GraphicsQueueIndex = -1; // The queue family index where graphics work will be submitted.
    inline static std::vector<VkImageView>      g_SwapchainImage_views; // The image view for each swapchain image.
    inline static std::vector<VkFramebuffer>    g_SwapchainFramebuffers; // The framebuffer for each swapchain image view.
    inline static VkRenderPass                  g_RenderPass = VK_NULL_HANDLE; // The renderpass description.
    /**
     * The pipeline layout for resources.
     * Not used in this sample, but we still need to provide a dummy one.
    */
    inline static VkPipelineLayout              g_PipelineLayout = VK_NULL_HANDLE;
    inline static VkDebugUtilsMessengerEXT      g_DebugCallback = VK_NULL_HANDLE; // The debug utility callback.
    inline static std::vector<VkSemaphore>      g_RecycledSemaphores; // A set of semaphores that can be reused.
    inline static std::vector<PerFrame>         g_PerFrame; // A set of per-frame data.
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