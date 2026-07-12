module;
// Dependencies
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

// C++ standard
#include <stdio.h>
#include <stdlib.h>
#include <format>
#include <chrono>

module app;

import utils;
import input.manager;
import event.manager;
import event.app;
import audio.manager;

#define INPUT_PATH              "./resources/input/input.json"
#define AUDIO_PATH              "./resources/audio/example.wav"

App::App(){}
App::~App(){}

bool App::_init(std::string _display_server, std::uint8_t const &_fps)
{
    // [1] Set SDL hint
    SDL_SetHintWithPriority(SDL_HINT_WINDOWS_RAW_KEYBOARD, "1", SDL_HINT_OVERRIDE);
    Utils::debug_printf("Current display server: (%s)", _display_server.c_str());
    // [2] Setup SDL
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO)) {
        Utils::debug_printf("Error: SDL_Init(): %s", SDL_GetError());
        return false;
    }
    // [3] Create SDL window graphics context
    float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    this->_window_flags = SDL_WINDOW_RESIZABLE
        | SDL_WINDOW_VULKAN
        | SDL_WINDOW_HIDDEN
        | SDL_WINDOW_HIGH_PIXEL_DENSITY
        ;
    this->_window = SDL_CreateWindow("AlphaBuild", (int)(1920 * main_scale), (int)(1080 * main_scale), this->_window_flags);
    if (this->_window == nullptr) {
        Utils::debug_printf("Error: SDL_CreateWindow(): %s", SDL_GetError());
        return false;
    }
    SDL_SetWindowPosition(this->_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    SDL_ShowWindow(this->_window);
    // [4] Create GPU Device
    const char * gpu_driver = "vulkan"; // Pick vulkan gpu driver
    // const char *gpu_driver = nullptr; // Let SDL pick the optimal driver
    this->_gpu_device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV
        | SDL_GPU_SHADERFORMAT_DXBC
        | SDL_GPU_SHADERFORMAT_DXIL
        | SDL_GPU_SHADERFORMAT_MSL
        | SDL_GPU_SHADERFORMAT_METALLIB
        , true, gpu_driver);
    if (this->_gpu_device == nullptr) {
        Utils::debug_printf("Error: SDL_CreateGPUDevice(): %s", SDL_GetError());
        return false;
    }
    // [5] Claim window for GPU Device
    if (!SDL_ClaimWindowForGPUDevice(this->_gpu_device, this->_window)) {
        Utils::debug_printf("Error: SDL_ClaimWindowForGPUDevice(): %s", SDL_GetError());
        return false;
    }
    if (SDL_WindowSupportsGPUPresentMode(this->_gpu_device, this->_window, SDL_GPU_PRESENTMODE_MAILBOX)) {
        SDL_SetGPUSwapchainParameters(this->_gpu_device, this->_window,
            SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_MAILBOX);
    } else {
        SDL_SetGPUSwapchainParameters(this->_gpu_device, this->_window,
            SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_VSYNC);
    }
    // [6] Init renderer, gui, input manager, audio
    // if (!this->_renderer._init(this->_window, this->_gpu_device)) { return false; }

    std::vector<const char*> extensions;
    {
        uint32_t sdl_extensions_count = 0;
        const char* const* sdl_extensions = SDL_Vulkan_GetInstanceExtensions(&sdl_extensions_count);
        for (uint32_t n = 0; n < sdl_extensions_count; n++)
            extensions.push_back(sdl_extensions[n]);
    }

    // this->_gui.SetupVulkan(extensions);
    if (!this->_gui._init(this->_window, this->_gpu_device)) { return false; }
    this->_gui._set_debug_text(std::format("Current display server: ({}).", _display_server.c_str()));

    // // Create Window Surface
    // VkResult err;
    // if (SDL_Vulkan_CreateSurface(window, g_Instance, g_Allocator, &surface) == 0)
    // {
    //     printf("Failed to create Vulkan surface.\n");
    //     return 1;
    // }

    // // Create Framebuffers
    // int w, h;
    // SDL_GetWindowSize(window, &w, &h);
    // ImGui_ImplVulkanH_Window* wd = &g_MainWindowData;
    // SetupVulkanWindow(wd, surface, w, h);

    InputManager::_get_singleton()._load_config(INPUT_PATH);
    if (!AudioManager::_get_singleton()._init()) { return false; }
    if (!AudioManager::_get_singleton()._play_custom_track()) { return false; }
    // if (!AudioManager::_get_singleton()._loop_custom_track()) { return false; }
    // if (!AudioManager::_get_singleton()._play_audio_file(AUDIO_PATH)) { return false; }
    // if (!AudioManager::_get_singleton()._loop_audio_file(AUDIO_PATH)) { return false; }
    // [7] Set FPS
#if defined(_WIN32) || defined(_WIN64)
    _display_server = "windows";
#elif defined(__linux__)
    if ("x11" != _display_server) {
        _display_server = "wayland";
    }
    const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(this->_window));
    if (0 == _fps || (mode->refresh_rate > 0 && mode->refresh_rate < _fps)) {
        _display_server = "x11";
    }
    SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, _display_server.c_str(), SDL_HINT_OVERRIDE);
#endif
    this->_fps = _fps;
    // [8] Subscribe to receive events
    this->_connect_events();
    return true;
}

void App::_deinit(){
    // Unsubscribe from event manager
    this->_disconnect_events();

    InputManager::_get_singleton()._save_config(INPUT_PATH);
    // Cleanup
    // [If using SDL_MAIN_USE_CALLBACKS: all code below would likely be your SDL_AppQuit() function]
    SDL_WaitForGPUIdle(this->_gpu_device);
    this->_gui._deinit();
    // this->_renderer._deinit();
    SDL_ReleaseWindowFromGPUDevice(this->_gpu_device, this->_window);
    SDL_DestroyGPUDevice(this->_gpu_device);
    SDL_DestroyWindow(this->_window);
    SDL_Quit();
}

void App::_connect_events()
{
    EventManager::_get_singleton().sink<Event::Exit>().connect<&App::_exit>(*this);
    EventManager::_get_singleton().sink<Event::RenderOn>().connect<&App::_render_on>(*this);
    EventManager::_get_singleton().sink<Event::RenderOff>().connect<&App::_render_off>(*this);
}

void App::_disconnect_events()
{
    EventManager::_get_singleton().sink<Event::Exit>().disconnect<&App::_exit>(*this);
    EventManager::_get_singleton().sink<Event::RenderOn>().disconnect<&App::_render_on>(*this);
    EventManager::_get_singleton().sink<Event::RenderOff>().disconnect<&App::_render_off>(*this);
}

void App::_loop(){
    std::size_t render_frame_count = 0;
    chrono::steady_clock::time_point start = chrono::steady_clock::now();
    chrono::steady_clock::time_point last_time = start;
    // Main loop
    while (!this->_done)
    {
        this->_poll_events();
        auto now = chrono::steady_clock::now();
        float delta_sec = std::chrono::duration<float>(now - start).count();
        float real_FPS{(float)render_frame_count / delta_sec};
        if (5 < delta_sec) {
            render_frame_count = 0;
            start = chrono::steady_clock::now();
        }
        this->_gui._set_timer(std::format("Time: {}(ms)\nFPS: {}",
            (1000.0f / real_FPS),
            real_FPS
        ));
        this->_render();
        render_frame_count++;
        if (this->_wait_mode) { continue; }
        // Yield based on FPS
        if (0 != this->_fps) {
            last_time = Utils::yield_time(chrono::nanoseconds{1000000000 / this->_fps}, last_time);
        }
    }
}

void App::_poll_events(){
    // [1] Handle resetting all overlapped keys before checking events
    const bool* state = SDL_GetKeyboardState(nullptr);
    for (auto const &_key : InputManager::_get_singleton()._get_overlapped_keys()) {
        // Check if key is currently released on all keyboards
        if (!state[_key]) {
            // Release this key for all devices
            // Utils::debug_printf("Current overlapped key is off (%s)", SDL_GetKeyName(SDL_GetKeyFromScancode(_key, SDL_KMOD_NONE, false)));
            InputManager::_get_singleton()._input_off_all(_key);
        }
    }
    // [2] Handle SDL events
    SDL_Event event;
    if (this->_wait_mode) {
        SDL_WaitEvent(&event); // Halt execution until user input
        this->_event_sdl(event);
    }
    while (SDL_PollEvent(&event)) {
        this->_event_sdl(event);
    }
}

void App::_render(){
    // [1] Acquire GPU command buffer and swapchain texture
    SDL_GPUCommandBuffer* command_buffer = SDL_AcquireGPUCommandBuffer(this->_gpu_device);
    SDL_GPUTexture* swapchain_texture = nullptr;
    SDL_WaitAndAcquireGPUSwapchainTexture(command_buffer, this->_window, &swapchain_texture, nullptr, nullptr);
// #ifdef SHOW_3D_RENDER
    // [2] Create a render pass for pipeline
    // this->_renderer._render(command_buffer, swapchain_texture);
// #endif
    // [3] Draw ImGui, which overlays with another render pass
    this->_gui._construct_frame(command_buffer, swapchain_texture);
    SDL_SubmitGPUCommandBuffer(command_buffer);
}

void App::_event_sdl(SDL_Event &event){
    this->_gui._event_sdl(event);
    switch (event.type)
    {
    case SDL_EVENT_QUIT: {
        Utils::debug_printf("Closing app");
        this->_done = true;
    } break;
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED: {
        if (event.window.windowID == SDL_GetWindowID(this->_window)) {
            Utils::debug_printf("Closing app");
            this->_done = true;
        }
    } break;
    case SDL_EVENT_KEY_DOWN: {
        std::size_t kb_index = this->_get_kb_index(event.key.which);
        // Only press should config input
        // Release has OS-level bug that needs to release for all devices -> not reliable for detecting which device to config
        InputManager::_get_singleton()._config_input(kb_index, event.key.scancode);
        InputManager::_get_singleton()._input_on(kb_index, event.key.scancode);
        this->_gui._set_debug_text(std::format("Pressed ({}|{}).", SDL_GetKeyName(SDL_GetKeyFromScancode(event.key.scancode, SDL_KMOD_NONE, false)), kb_index));
        switch (event.key.scancode)
        {
        case SDL_SCANCODE_A: {
            // this->_renderer._move_camera(0, 0, -0.05);
        } break;
        case SDL_SCANCODE_D: {
            // this->_renderer._move_camera(0, 0, 0.05);
        } break;
        case SDL_SCANCODE_W: {
            // this->_renderer._move_camera(0, -0.05);
        } break;
        case SDL_SCANCODE_S: {
            // this->_renderer._move_camera(0, 0.05);
        } break;
        default: {
        } break;
        }
    } break;
    case SDL_EVENT_KEY_UP: {
        std::size_t kb_index = this->_get_kb_index(event.key.which);
        InputManager::_get_singleton()._input_off(kb_index, event.key.scancode);
        this->_gui._set_debug_text(std::format("Released ({}|{}).", SDL_GetKeyName(SDL_GetKeyFromScancode(event.key.scancode, SDL_KMOD_NONE, false)), kb_index));
    } break;
    case SDL_EVENT_MOUSE_MOTION: {
        this->_gui._set_debug_text(std::format("Mouse moved ({}|{}).", event.motion.x, event.motion.y));
    } break;
    default: {
        // Utils::debug_printf("Un-implemented event (%d)", event.type);
    } break;
    }
}

std::size_t App::_get_kb_index(std::int32_t const &_kb_id)
{
    this->_keyboards.insert(_kb_id);
    auto it = this->_keyboards.find(_kb_id);
    std::size_t index = std::distance(this->_keyboards.begin(), it);
    return index;
}