module;
// Dependencies
#include <SDL3/SDL.h>
#include <tsl/ordered_set.h>

export module app;

import singleton;
import renderer;
import gui;

using tsl_set = tsl::ordered_set<std::int32_t,
    std::hash<std::int32_t>, std::equal_to<std::int32_t>,
    std::allocator<std::int32_t>, std::vector<std::int32_t>>;

export class App : public Singleton<App> {
protected:
    App();
    ~App();
public:
    bool _init(std::string _display_server="Default_display_server", std::uint8_t const &_fps = 60);
    void _loop();
    void _deinit();
    std::uint8_t _get_current_menu() { return this->_gui._get_current_menu(); }
protected:
    void _connect_events();
    void _disconnect_events();
    void _poll_events();
    void _render();
    std::size_t _get_kb_index(std::int32_t const &_kb_id);
    void _event_sdl(SDL_Event &event);
    void _event_app(SDL_Event &event);
    void _render_on() { /*this->_renderer._setup();*/ }
    void _render_off() { /*this->_renderer._release();*/ }
    void _exit() { this->_done = true; }
private:
    SDL_WindowFlags _window_flags{};
    SDL_Window* _window = nullptr;
    SDL_GPUDevice* _gpu_device = nullptr;
    // Renderer _renderer{};
    Gui _gui{};
    bool _done{false}, _fullscreen{false}, _wait_mode{false};
    std::uint8_t _fps = 60; // if fps = 0 -> uncap
    tsl_set _keyboards{};
// =============================================================
// constexpr uint32_t maxFramesInFlight{ 2 };
// uint32_t imageIndex{ 0 };
// uint32_t frameIndex{ 0 };
// VkInstance instance{ VK_NULL_HANDLE };
// VkDevice device{ VK_NULL_HANDLE };
// VkQueue queue{ VK_NULL_HANDLE };
// VkSurfaceKHR surface{ VK_NULL_HANDLE };
// bool updateSwapchain{ false };
// VkSwapchainKHR swapchain{ VK_NULL_HANDLE };
// VkCommandPool commandPool{ VK_NULL_HANDLE };
// VkPipeline pipeline{ VK_NULL_HANDLE };
// VkPipelineLayout pipelineLayout{ VK_NULL_HANDLE };
// VkImage depthImage;
// VmaAllocator allocator{ VK_NULL_HANDLE };
// VmaAllocation depthImageAllocation;
// VkImageView depthImageView;
// std::vector<VkImage> swapchainImages;
// std::vector<VkImageView> swapchainImageViews;
// std::array<VkCommandBuffer, maxFramesInFlight> commandBuffers;
// std::array<VkFence, maxFramesInFlight> fences;
// std::array<VkSemaphore, maxFramesInFlight> imageAcquiredSemaphores;
// std::vector<VkSemaphore> renderCompleteSemaphores;
// VmaAllocation vBufferAllocation{ VK_NULL_HANDLE };
// VkBuffer vBuffer{ VK_NULL_HANDLE };
// =============================================================
};