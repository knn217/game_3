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

#define LANG_PATH           "./resources/language/"
#define LANG_MMAP           "./resources/language/memmap/"
#define LANG_DEFAULT        LANG_PATH "EN_default.json"
#define LANG_DEFAULT_MMAP   LANG_MMAP "EN_default"

#define FONT_PATH           "./resources/font/"
#define FONT_DEFAULT        FONT_PATH "NotoSans-Regular.ttf"

Gui::Gui(){}
Gui::~Gui(){}

void Gui::_init(SDL_Window* _window, SDL_GPUDevice* _gpu_device)
{
    LanguageManager::_get_singleton()._lang_try_load(LANG_DEFAULT, LANG_DEFAULT_MMAP);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls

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

    // Load Fonts
    ImFont* font = io.Fonts->AddFontFromFileTTF(FONT_DEFAULT);
    IM_ASSERT(font != nullptr);

    // Subscribe to receive events
    this->_connect_events();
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

void Gui::_event(SDL_Event const &_event)
{
    ImGui_ImplSDL3_ProcessEvent(&_event);
}

void Gui::_switch_menu(Event::Button const &_menu)
{
    if (e_ntry__gui_back == _menu._id){ this->_history.pop_back(); }
    else{ this->_history.push_back(_menu._id); }
    const char* next_menu = LanguageManager::_get_singleton()._get_entry(this->_history.back()).data();
    Utils::debug_printf("Switching menu to (%s)", next_menu);
}

void Gui::_find_menu()
{
    switch (this->_history.back())
    {
    case e_ntry__gui_start: {
        this->_menu_start();
    } break;
    case e_ntry__gui_settings: {
        this->_menu_settings();
    } break;
    case e_ntry__gui_language: {
        // this->_load_language();
    } break;
    case e_ntry__gui_inputs: {
        this->_menu_inputs();
    } break;
    case e_ntry__gui_back: {
    } break; // Back is handled at _go_to already
    case e_ntry__gui_exit: {
        EventManager::_get_singleton().trigger(Event::Exit{});
    } break;
    default: {
        this->_menu_back();
    } break;
    }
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
    if (_swapchain_texture != nullptr && !is_minimized)
    {
        // This is mandatory: call ImGui_ImplSDLGPU3_PrepareDrawData() to upload the vertex/index buffer!
        ImGui_ImplSDLGPU3_PrepareDrawData(draw_data, _command_buffer);
        // Setup and start a render pass
        SDL_GPUColorTargetInfo target_info = {};
        ImVec4 clear_color = ImVec4(0.0f, 0.0f, 0.0f, 1.00f);
        target_info.texture = _swapchain_texture;
        target_info.clear_color = SDL_FColor { clear_color.x, clear_color.y, clear_color.z, clear_color.w };
        target_info.load_op = SDL_GPU_LOADOP_CLEAR;
        target_info.store_op = SDL_GPU_STOREOP_STORE;
        target_info.mip_level = 0;
        target_info.layer_or_depth_plane = 0;
        target_info.cycle = false;
        SDL_GPURenderPass* render_pass = SDL_BeginGPURenderPass(_command_buffer, &target_info, 1, nullptr);
        // Render ImGui
        ImGui_ImplSDLGPU3_RenderDrawData(draw_data, _command_buffer, render_pass);
        SDL_EndGPURenderPass(render_pass);
    }
    // Submit the command buffer
    SDL_SubmitGPUCommandBuffer(_command_buffer);

}

void Gui::_load_menu()
{
    // Default transparent GUI window flags
    ImGuiWindowFlags window_flags = 0;
    window_flags |= ImGuiWindowFlags_NoBackground;
    window_flags |= ImGuiWindowFlags_NoTitleBar;
    window_flags |= ImGuiWindowFlags_NoScrollbar;
    window_flags |= ImGuiWindowFlags_HorizontalScrollbar;
    window_flags |= ImGuiWindowFlags_NoMove;
    window_flags |= ImGuiWindowFlags_NoResize;

    // Always center this window when appearing
    ImGuiViewport* view_port = ImGui::GetMainViewport();
    static ImVec2 old_size = view_port->Size;
    ImVec2 new_size = view_port->Size;
    // Perform scaling when size change
    if (new_size.x != old_size.x) {
        float scale = new_size.x / old_size.x;
        ImGui::GetIO().FontGlobalScale *= scale;
        ImGui::GetStyle().ScaleAllSizes(scale);
        old_size = new_size;
    }
    ImGui::SetNextWindowPos(view_port->Pos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(view_port->Size, ImGuiCond_Always);
    // etc.
    bool open_ptr = true;
    ImGui::Begin("menu_window", &open_ptr, window_flags);
    this->_find_menu();
    this->_menu_debug();
    ImGui::End();
}

void Gui::_set_debug_text(std::string const &_text)
{
#ifndef NDEBUG
    this->_debug_text = _text;
#endif
}
