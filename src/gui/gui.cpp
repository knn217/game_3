module;
// Dependencies
#define IMGUI_DEFINE_MATH_OPERATORS
#include <imgui_internal.h>
#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlgpu3.h>
#include <backends/imgui_impl_vulkan.h>
#include <vulkan/vulkan.h>
// #include <volk/volk.h>

// C++ standard
#include <string>
#include <vector>

module gui;

import event.manager;
import event.app;
import event.gui;
import language;
import utils;
import network;
import interact;
// For testing audio loop
import audio.manager;
import vk.context;
import vk.utils;

#define FONT_PATH           "./resources/font/"
#define FONT_DEFAULT        FONT_PATH "NotoSans-Regular.ttf"

#if 1
// All the ImGui_ImplVulkanH_XXX structures/functions are optional helpers used by the demo.
// Your real engine/app may not use them.
void Gui::SetupVulkanWindow(ImGui_ImplVulkanH_Window* wd, VkSurfaceKHR surface, int width, int height)
{
    // Check for WSI support
    VkBool32 res;
    vkGetPhysicalDeviceSurfaceSupportKHR(VkContext::g_PhysicalDevice, VkContext::g_QueueFamily, surface, &res);
    if (res != VK_TRUE)
    {
        fprintf(stderr, "Error no WSI support on physical device 0\n");
        exit(-1);
    }

    // Select Surface Format
    const VkFormat requestSurfaceImageFormat[] = { VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_B8G8R8_UNORM, VK_FORMAT_R8G8B8_UNORM };
    const VkColorSpaceKHR requestSurfaceColorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR;
    wd->Surface = surface;
    wd->SurfaceFormat = ImGui_ImplVulkanH_SelectSurfaceFormat(VkContext::g_PhysicalDevice, wd->Surface, requestSurfaceImageFormat, (size_t)IM_COUNTOF(requestSurfaceImageFormat), requestSurfaceColorSpace);

    // Select Present Mode
#ifdef APP_USE_UNLIMITED_FRAME_RATE
    VkPresentModeKHR present_modes[] = { VK_PRESENT_MODE_MAILBOX_KHR, VK_PRESENT_MODE_IMMEDIATE_KHR, VK_PRESENT_MODE_FIFO_KHR };
#else
    VkPresentModeKHR present_modes[] = { VK_PRESENT_MODE_FIFO_KHR };
#endif
    wd->PresentMode = ImGui_ImplVulkanH_SelectPresentMode(VkContext::g_PhysicalDevice, wd->Surface, &present_modes[0], IM_COUNTOF(present_modes));
    //printf("[vulkan] Selected PresentMode = %d\n", wd->PresentMode);

    // Create SwapChain, RenderPass, Framebuffer, etc.
    IM_ASSERT(VkContext::g_MinImageCount >= 2);
    ImGui_ImplVulkanH_CreateOrResizeWindow(VkContext::g_Instance, VkContext::g_PhysicalDevice, VkContext::g_Device, wd, VkContext::g_QueueFamily, VkContext::g_Allocator, width, height, VkContext::g_MinImageCount, 0);
}

void Gui::CleanupVulkanWindow(ImGui_ImplVulkanH_Window* wd)
{
    ImGui_ImplVulkanH_DestroyWindow(VkContext::g_Instance, VkContext::g_Device, wd, VkContext::g_Allocator);
    vkDestroySurfaceKHR(VkContext::g_Instance, wd->Surface, VkContext::g_Allocator);
}

void Gui::FrameRender(ImGui_ImplVulkanH_Window* wd, ImDrawData* draw_data)
{
    VkSemaphore image_acquired_semaphore  = wd->FrameSemaphores[wd->SemaphoreIndex].ImageAcquiredSemaphore;
    VkSemaphore render_complete_semaphore = wd->FrameSemaphores[wd->SemaphoreIndex].RenderCompleteSemaphore;
    VkResult err = vkAcquireNextImageKHR(VkContext::g_Device, wd->Swapchain, UINT64_MAX, image_acquired_semaphore, VK_NULL_HANDLE, &wd->FrameIndex);
    if (err == VK_ERROR_OUT_OF_DATE_KHR || err == VK_SUBOPTIMAL_KHR)
        VkContext::g_SwapChainRebuild = true;
    if (err == VK_ERROR_OUT_OF_DATE_KHR)
        return;
    if (err != VK_SUBOPTIMAL_KHR)
        VkUtils::check_vk_result(err);

    ImGui_ImplVulkanH_Frame* fd = &wd->Frames[wd->FrameIndex];
    {
        err = vkWaitForFences(VkContext::g_Device, 1, &fd->Fence, VK_TRUE, UINT64_MAX);    // wait indefinitely instead of periodically checking
        VkUtils::check_vk_result(err);

        err = vkResetFences(VkContext::g_Device, 1, &fd->Fence);
        VkUtils::check_vk_result(err);
    }
    {
        err = vkResetCommandPool(VkContext::g_Device, fd->CommandPool, 0);
        VkUtils::check_vk_result(err);
        VkCommandBufferBeginInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        info.flags |= VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        err = vkBeginCommandBuffer(fd->CommandBuffer, &info);
        VkUtils::check_vk_result(err);
    }
    {
        VkRenderPassBeginInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        info.renderPass = wd->RenderPass;
        info.framebuffer = fd->Framebuffer;
        info.renderArea.extent.width = wd->Width;
        info.renderArea.extent.height = wd->Height;
        info.clearValueCount = 1;
        info.pClearValues = &wd->ClearValue;
        vkCmdBeginRenderPass(fd->CommandBuffer, &info, VK_SUBPASS_CONTENTS_INLINE);
    }

    // Record dear imgui primitives into command buffer
    ImGui_ImplVulkan_RenderDrawData(draw_data, fd->CommandBuffer);

    // Submit command buffer
    vkCmdEndRenderPass(fd->CommandBuffer);
    {
        VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        info.waitSemaphoreCount = 1;
        info.pWaitSemaphores = &image_acquired_semaphore;
        info.pWaitDstStageMask = &wait_stage;
        info.commandBufferCount = 1;
        info.pCommandBuffers = &fd->CommandBuffer;
        info.signalSemaphoreCount = 1;
        info.pSignalSemaphores = &render_complete_semaphore;

        err = vkEndCommandBuffer(fd->CommandBuffer);
        VkUtils::check_vk_result(err);
        err = vkQueueSubmit(VkContext::g_Queue, 1, &info, fd->Fence);
        VkUtils::check_vk_result(err);
    }
}

void Gui::FramePresent(ImGui_ImplVulkanH_Window* wd)
{
    if (VkContext::g_SwapChainRebuild)
        return;
    VkSemaphore render_complete_semaphore = wd->FrameSemaphores[wd->SemaphoreIndex].RenderCompleteSemaphore;
    VkPresentInfoKHR info = {};
    info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    info.waitSemaphoreCount = 1;
    info.pWaitSemaphores = &render_complete_semaphore;
    info.swapchainCount = 1;
    info.pSwapchains = &wd->Swapchain;
    info.pImageIndices = &wd->FrameIndex;
    VkResult err = vkQueuePresentKHR(VkContext::g_Queue, &info);
    if (err == VK_ERROR_OUT_OF_DATE_KHR || err == VK_SUBOPTIMAL_KHR)
        VkContext::g_SwapChainRebuild = true;
    if (err == VK_ERROR_OUT_OF_DATE_KHR)
        return;
    if (err != VK_SUBOPTIMAL_KHR)
        VkUtils::check_vk_result(err);
    wd->SemaphoreIndex = (wd->SemaphoreIndex + 1) % wd->SemaphoreCount; // Now we can use the next set of semaphores
}
// ============================================================================
#endif

Gui::Gui(){}
Gui::~Gui(){}

void Gui::_set_debug_text(std::string const &_text)
{
#ifndef NDEBUG
    this->_debug_text = _text;
#endif
}

void Gui::_set_timer(std::string const &_text)
{
#ifndef NDEBUG
    this->_timer = _text;
#endif
}

bool Gui::_init(SDL_Window* _window, SDL_GPUDevice* _gpu_device)
{
    if (!_window) {
        Utils::debug_printf("_init(): Invalid SDL window");
        return false;
    }
    if (!_gpu_device) {
        Utils::debug_printf("_init(): Invalid SDL GPU device");
        return false;
    }
    LanguageManager::_get_singleton()._lang_try_load();

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
    io.IniFilename = NULL;
    io.LogFilename = NULL;

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();
    //ImGui::StyleColorsLight();

    // Setup scaling
    ImGuiStyle& style = ImGui::GetStyle();
    float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    style.ScaleAllSizes(main_scale);        // Bake a fixed style scale. (until we have a solution for dynamic style scaling, changing this requires resetting Style + calling this again)
    style.FontScaleDpi = main_scale;        // Set initial font scale. (in docking branch: using io.ConfigDpiScaleFonts=true automatically overrides this for every window depending on the current monitor)

    // Setup Platform/Renderer backends
    ImGui_ImplSDL3_InitForSDLGPU(_window);
    ImGui_ImplSDLGPU3_InitInfo init_info = {};
    init_info.Device = _gpu_device;
    init_info.ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(_gpu_device, _window);
    init_info.MSAASamples = SDL_GPU_SAMPLECOUNT_1;                      // Only used in multi-viewports mode.
    init_info.SwapchainComposition = SDL_GPU_SWAPCHAINCOMPOSITION_SDR;  // Only used in multi-viewports mode.
    init_info.PresentMode = SDL_GPU_PRESENTMODE_VSYNC;
    ImGui_ImplSDLGPU3_Init(&init_info);

    // Load Fonts at size 30.0f
    ImFont* font = io.Fonts->AddFontFromFileTTF(FONT_DEFAULT, 30.0f);
    IM_ASSERT(font != nullptr);

    // Subscribe to receive events
    this->_connect_events();
    return true;
}

void Gui::_deinit()
{
    // Unsubscribe from event manager
    this->_disconnect_events();

    ImGui_ImplSDL3_Shutdown();
    ImGui_ImplSDLGPU3_Shutdown();
    ImGui::DestroyContext();
}

void Gui::_connect_events()
{
    EventManager::_get_singleton().sink<Event::Button>().connect<&Gui::_switch_menu>(*this);
}

void Gui::_disconnect_events()
{
    EventManager::_get_singleton().sink<Event::Button>().disconnect<&Gui::_switch_menu>(*this);
}

void Gui::_event_sdl(SDL_Event const &_event)
{
    ImGui_ImplSDL3_ProcessEvent(&_event);
}

void Gui::_construct_frame(SDL_GPUCommandBuffer* _command_buffer, SDL_GPUTexture* _swapchain_texture)
{
    // Start the Dear ImGui frame
    ImGui_ImplSDLGPU3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    this->_load_menu();

    // Rendering
    ImGui::Render();

    ImDrawData* draw_data = ImGui::GetDrawData();
    const bool is_minimized = (draw_data->DisplaySize.x <= 0.0f || draw_data->DisplaySize.y <= 0.0f);
    if (_swapchain_texture != nullptr && !is_minimized) {
        // GUI will have it's own render pass
        SDL_GPUColorTargetInfo target_info = {};
        target_info.texture = _swapchain_texture;
        target_info.clear_color = SDL_FColor{0.0f, 0.0f, 0.0f, 1.00f};
        target_info.load_op = SDL_GPU_LOADOP_LOAD; // Load previous pass instead of clearing, GUI must not clear background
        target_info.store_op = SDL_GPU_STOREOP_STORE;
        target_info.mip_level = 0;
        target_info.layer_or_depth_plane = 0;
        target_info.cycle = false;

        // This is mandatory: call ImGui_ImplSDLGPU3_PrepareDrawData() to upload the vertex/index buffer!
        ImGui_ImplSDLGPU3_PrepareDrawData(draw_data, _command_buffer);
        SDL_GPURenderPass* render_pass = SDL_BeginGPURenderPass(_command_buffer, &target_info, 1, nullptr);
        // Render ImGui
        ImGui_ImplSDLGPU3_RenderDrawData(draw_data, _command_buffer, render_pass);
        SDL_EndGPURenderPass(render_pass);
    }
}

void Gui::_scale()
{
    // Perform scaling when size change
    ImGuiViewport* view_port = ImGui::GetMainViewport();
    static const ImGuiStyle base_style = ImGui::GetStyle();
    static const ImVec2 base_size = view_port->Size;
    static ImVec2 old_size = view_port->Size;
    ImVec2 new_size = view_port->Size;
    if (new_size.x != old_size.x) {
        ImGuiStyle& style = ImGui::GetStyle();
        style = base_style; // RESET
        ImGui::GetStyle().ScaleAllSizes(new_size.x / base_size.x); // style: apply scale from base
        ImGui::GetIO().FontGlobalScale *= new_size.x / old_size.x; // font: apply scales accumulatively
        old_size = new_size;
    }
}

void Gui::_switch_menu(Event::Button const &_button_event)
{
    // Restart loop audio when switch menu
    AudioManager::_get_singleton()._play_custom_track();
    // AudioManager::_get_singleton()._loop_custom_track();
    // AudioManager::_get_singleton()._play_audio_file("./resources/audio/example.wav");
    // AudioManager::_get_singleton()._loop_audio_file("./resources/audio/example.wav");
    // ----------------------------
    if (!_button_event._subscriber_ids.contains(Utils::get_type_id<Gui>())) {
        Utils::debug_printf("[Gui] Event's subscriber ID found in this event, ignoring");
        return;
    }
    Utils::debug_printf("[Gui] Event's subscriber ID matched, processing");
    // Switch menu
    if ((e_ntry__gui_back       == _button_event._language_id) ||
        (e_ntry__gui_disconnect == _button_event._language_id))
        { this->_history.pop_back(); }
    else{ this->_history.push_back(_button_event._language_id); }
    const char* next_menu = LanguageManager::_get_singleton()._get_entry(this->_history.back()).data();
    Utils::debug_printf("[Gui] Switching menu to (%s)", next_menu);
    // Clear interactives for new menu
    Interactives::_get_singleton().clear();
}

void Gui::_load_menu()
{
    // this->_scale();
    this->_menu_debug();
    this->_find_menu();
}

void Gui::_find_menu()
{
    switch (this->_history.back())
    {
    case e_ntry__gui_main: {
        this->_menu_main();
        EventManager::_get_singleton().trigger(Event::RenderOn{});
    } break;
    case e_ntry__gui_start: {
        this->_menu_start();
        EventManager::_get_singleton().trigger(Event::RenderOn{});
    } break;
    case e_ntry__gui_online: {
        this->_menu_online();
    } break;
    case e_ntry__gui_host: {
        this->_menu_host();
    } break;
    case e_ntry__gui_join: {
        this->_menu_join();
    } break;
    case e_ntry__gui_settings: {
        this->_menu_settings();
    } break;
    case e_ntry__gui_inputs: {
        this->_menu_inputs();
    } break;
    case e_ntry__gui_back:
    case e_ntry__gui_disconnect: {
    } break; // Back and Disconnect is handled at _switch_menu already
    case e_ntry__gui_exit: {
        EventManager::_get_singleton().trigger(Event::Exit{});
    } break;
    default: {
        this->_menu_back();
    } break;
    }
}

