module;
// Dependencies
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
struct Context
{
    VkInstance instance = VK_NULL_HANDLE; // The Vulkan instance.
    VkPhysicalDevice gpu = VK_NULL_HANDLE; // The Vulkan physical device.
    VkDevice device = VK_NULL_HANDLE; // The Vulkan device.
    VkQueue queue = VK_NULL_HANDLE; // The Vulkan device queue.
    VkSwapchainKHR swapchain = VK_NULL_HANDLE; // The swapchain.
    SwapchainDimensions swapchain_dimensions; // The swapchain dimensions.
    VkSurfaceKHR surface = VK_NULL_HANDLE; // The surface we will render to.
    int32_t graphics_queue_index = -1; // The queue family index where graphics work will be submitted.
    std::vector<VkImageView> swapchain_image_views; // The image view for each swapchain image.
    std::vector<VkFramebuffer> swapchain_framebuffers; // The framebuffer for each swapchain image view.
    VkRenderPass render_pass = VK_NULL_HANDLE; // The renderpass description.
    VkPipeline pipeline = VK_NULL_HANDLE; // The graphics pipeline.
    /**
     * The pipeline layout for resources.
     * Not used in this sample, but we still need to provide a dummy one.
    */
    VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT debug_callback = VK_NULL_HANDLE; // The debug utility callback.
    std::vector<VkSemaphore> recycled_semaphores; // A set of semaphores that can be reused.
    std::vector<PerFrame> per_frame; // A set of per-frame data.
    VmaAllocator vma_allocator = VK_NULL_HANDLE;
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
    inline static Context                       context{};
    // Default constructor zero-initializes members nicely
    VkContext() = default;
    ~VkContext() = default;

    // Optional: Delete copy constructor/assignment to avoid accidental copies
    VkContext(const VkContext&) = delete;
    VkContext& operator=(const VkContext&) = delete;
};