module;
// Dependencies
#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlgpu3.h>

// C++ standard
#include <stdio.h>
#include <functional>
#include <vector>

module gui;

import event.manager;
import event.gui;
import language;

Gui::Gui(){}
Gui::~Gui(){}

void Gui::_init(SDL_Window* _window, SDL_GPUDevice* _gpu_device)
{
    LanguageManager::_get_singleton()._lang_try_load("./resources/language/EN_default.json", "./resources/language/memmap/EN_default");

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
    // - If fonts are not explicitly loaded, Dear ImGui will call AddFontDefault() to select an embedded font: either AddFontDefaultVector() or AddFontDefaultBitmap().
    //   This selection is based on (style.FontSizeBase * style.FontScaleMain * style.FontScaleDpi) reaching a small threshold.
    // - You can load multiple fonts and use ImGui::PushFont()/PopFont() to select them.
    // - If a file cannot be loaded, AddFont functions will return a nullptr. Please handle those errors in your code (e.g. use an assertion, display an error and quit).
    // - Read 'docs/FONTS.md' for more instructions and details.
    // - Use '#define IMGUI_ENABLE_FREETYPE' in your imconfig file to use FreeType for higher quality font rendering.
    // - Remember that in C/C++ if you want to include a backslash \ in a string literal you need to write a double backslash \\ !
    //style.FontSizeBase = 20.0f;
    //io.Fonts->AddFontDefaultVector();
    //io.Fonts->AddFontDefaultBitmap();
    //io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\segoeui.ttf");
    //io.Fonts->AddFontFromFileTTF("../../misc/fonts/DroidSans.ttf");
    //io.Fonts->AddFontFromFileTTF("../../misc/fonts/Roboto-Medium.ttf");
    //io.Fonts->AddFontFromFileTTF("../../misc/fonts/Cousine-Regular.ttf");
    //ImFont* font = io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\ArialUni.ttf");
    //IM_ASSERT(font != nullptr);

    // Subscribe to receive events
    EventManager::_get_singleton().sink<Event::Button>().connect<&Gui::_switch_menu>(*this);
    printf("connected\n");

}

void Gui::_deinit()
{
    // Unsubscribe from event manager
    EventManager::_get_singleton().sink<Event::Button>().disconnect<&Gui::_switch_menu>(*this);

    ImGui_ImplSDL3_Shutdown();
    ImGui_ImplSDLGPU3_Shutdown();
    ImGui::DestroyContext();
}

void Gui::_event(SDL_Event const &_event)
{
    ImGui_ImplSDL3_ProcessEvent(&_event);
}

void Gui::_switch_menu(Event::Button const &_menu)
{
    printf("Switching menu\n");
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
        ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);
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

void Gui::_find_menu()
{
    switch(this->_menu_id)
    {
    case e_main:
        this->_menu_main();
        break;
    case e_start:
        // this->_load_start();
        break;
    case e_settings:
        // this->_load_settings();
        break;
    case e_language:
        // this->_load_language();
        break;
    case e_inputs:
        // this->_load_inputs();
        break;
    case e_back:
        break; // Back is handled at _go_to already
    case e_exit:
        // this->get_tree()->quit(); // Close the app
        break;
    default:
        // this->_create_back_button();
        break;
    }
}

void Gui::_load_menu()
{
    ImGuiWindowFlags window_flags = 0;
    window_flags |= ImGuiWindowFlags_NoBackground;
    window_flags |= ImGuiWindowFlags_NoTitleBar;
    window_flags |= ImGuiWindowFlags_NoScrollbar;
    window_flags |= ImGuiWindowFlags_HorizontalScrollbar;
    window_flags |= ImGuiWindowFlags_NoMove;
    window_flags |= ImGuiWindowFlags_NoResize;

    // Always center this window when appearing
    ImVec2 full_size = ImGui::GetMainViewport()->Size;
    ImGui::SetNextWindowSize(full_size, ImGuiCond_Always);
    // etc.
    bool open_ptr = true;
    ImGui::Begin("menu_window", &open_ptr, window_flags);
    this->_find_menu();
    ImGui::End();
}

void Gui::_menu_main()
{
    std::vector<std::uint8_t> buttons{
        e_ntry__gui_start,
        e_ntry__gui_online,
        e_ntry__gui_settings,
        e_ntry__gui_exit,
    };
    for (auto const &_button : buttons) {
        std::string_view button_text = LanguageManager::_get_singleton()._get_entry(_button);
        if (ImGui::Button(button_text.data())) { EventManager::_get_singleton().trigger(Event::Button{_button}); }
    }
}