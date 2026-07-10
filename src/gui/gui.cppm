module;
// Dependencies
#include <SDL3/SDL.h>
#include <imgui_internal.h>
#include <backends/imgui_impl_vulkan.h>
#include <vulkan/vulkan.h>
// #include <volk/volk.h>

// C++ standard
#include <cstdint>
#include <vector>
#include <string>

export module gui;

import event.gui;
import language;

export class Gui
{
public:
    Gui();
    ~Gui();
    bool _init(SDL_Window* _window, SDL_GPUDevice* _gpu_device);
    void _deinit();
    void _event_sdl(SDL_Event const &_event);
    void _construct_frame(SDL_GPUCommandBuffer* _command_buffer, SDL_GPUTexture* _swapchain_texture);
    void _set_debug_text(std::string const &_text);
    void _set_timer(std::string const &_text);
    std::uint8_t _get_current_menu() { return this->_history.back(); }

    void SetupVulkan(std::vector<const char*> instance_extensions);
    void SetupVulkanWindow(ImGui_ImplVulkanH_Window* wd, VkSurfaceKHR surface, int width, int height);
    void CleanupVulkan();
    void CleanupVulkanWindow(ImGui_ImplVulkanH_Window* wd);
    void FrameRender(ImGui_ImplVulkanH_Window* wd, ImDrawData* draw_data);
    void FramePresent(ImGui_ImplVulkanH_Window* wd);
protected:
    void _connect_events();
    void _disconnect_events();
    void _switch_menu(Event::Button const &_menu);
    void _scale();
    void _load_menu();
    void _find_menu();
    void _menu_main();
    void _menu_start();
    void _menu_online();
    void _menu_chat();
    void _menu_join();
    void _menu_host();
    void _menu_disconnect();
    void _menu_settings();
    void _menu_inputs();
    void _menu_back();
    void _menu_debug();
private:
    std::vector<std::uint8_t> _history{e_ntry__gui_main};
#ifndef NDEBUG
    std::string _debug_text{"Default debug text"};
    std::string _timer{""};
#endif

#ifdef _DEBUG
#define APP_USE_VULKAN_DEBUG_REPORT
VkDebugReportCallbackEXT g_DebugReport = VK_NULL_HANDLE;
#endif

// Data
VkAllocationCallbacks*   g_Allocator = nullptr;
VkInstance               g_Instance = VK_NULL_HANDLE;
VkPhysicalDevice         g_PhysicalDevice = VK_NULL_HANDLE;
VkDevice                 g_Device = VK_NULL_HANDLE;
uint32_t                 g_QueueFamily = (uint32_t)-1;
VkQueue                  g_Queue = VK_NULL_HANDLE;
VkPipelineCache          g_PipelineCache = VK_NULL_HANDLE;
VkDescriptorPool         g_DescriptorPool = VK_NULL_HANDLE;

ImGui_ImplVulkanH_Window g_MainWindowData;
uint32_t                 g_MinImageCount = 2;
bool                     g_SwapChainRebuild = false;
};