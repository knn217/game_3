module;
// Dependencies
#define IMGUI_DEFINE_MATH_OPERATORS
#include <imgui_internal.h>
#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlgpu3.h>

// C++ standard
#include <string>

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

#define FONT_PATH           "./resources/font/"
#define FONT_DEFAULT        FONT_PATH "NotoSans-Regular.ttf"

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

