module;
// Dependencies
#include <SDL3/SDL.h>

// C++ standard
#include <stdio.h>
#include <stdlib.h>
#include <format>

module app;

import utils;
import input.manager;
import event.manager;
import event.app;

#define INPUT_PATH              "./resources/input/input.json"
#define SHADER_PATH             "./resources/shaders_compiled/"
#define VERT_PATH               SHADER_PATH "RawTriangle.vert.hlsl"
#define FRAG_PATH               SHADER_PATH "SolidColor.frag.hlsl"

App::App(){}
App::~App(){}

static const char* BasePath = SDL_GetBasePath();

SDL_GPUShader* LoadShader(
    SDL_GPUDevice* device,
    const char* shaderFilename,
    Uint32 samplerCount,
    Uint32 uniformBufferCount,
    Uint32 storageBufferCount,
    Uint32 storageTextureCount
) {
    SDL_GPUShaderStage stage;
    if (SDL_strstr(shaderFilename, ".vert")) {
        stage = SDL_GPU_SHADERSTAGE_VERTEX;
    } else if (SDL_strstr(shaderFilename, ".frag")) {
        stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    } else {
        Utils::debug_printf("Invalid shader stage!");
        return nullptr;
    }

    char fullPath[256];
    SDL_GPUShaderFormat backendFormats = SDL_GetGPUShaderFormats(device);
    SDL_GPUShaderFormat format = SDL_GPU_SHADERFORMAT_INVALID;
    const char *entrypoint;

    // Only support vulkan's format for now
    if (backendFormats & SDL_GPU_SHADERFORMAT_SPIRV) {
        SDL_snprintf(fullPath, sizeof(fullPath), "%s%s.spv", BasePath, shaderFilename);
        format = SDL_GPU_SHADERFORMAT_SPIRV;
        entrypoint = "main";
    } else {
        Utils::debug_printf("Unsupported backend shader format!");
        return nullptr;
    }

    size_t codeSize;
    void* code = SDL_LoadFile(fullPath, &codeSize);
    if (code == nullptr) {
        Utils::debug_printf("Error: SDL_LoadFile(): %s", SDL_GetError());
        return nullptr;
    }

    SDL_GPUShaderCreateInfo shaderInfo = {
        .code = (const Uint8 *)code,
        .code_size = codeSize,
        .entrypoint = entrypoint,
        .format = format,
        .stage = stage,
        .num_samplers = samplerCount,
        .num_uniform_buffers = uniformBufferCount,
        .num_storage_buffers = storageBufferCount,
        .num_storage_textures = storageTextureCount
    };
    SDL_GPUShader* shader = SDL_CreateGPUShader(device, &shaderInfo);
    if (shader == nullptr) {
        Utils::debug_printf("Error: SDL_CreateGPUShader(): %s", SDL_GetError());
        SDL_free(code);
        return nullptr;
    }

    SDL_free(code);
    return shader;
}

// /*
bool App::_create_pipeline()
{
    // Load shaders
    SDL_GPUShader* vertexShader = LoadShader(this->_gpu_device, VERT_PATH, 0, 0, 0, 0);
    if (vertexShader == nullptr) { return false; }
    SDL_GPUShader* fragmentShader = LoadShader(this->_gpu_device, FRAG_PATH, 0, 0, 0, 0);
    if (fragmentShader == nullptr) { return false; }

    // Create pipeline
    SDL_GPUGraphicsPipelineCreateInfo pipelineCreateInfo = {
        .target_info = {
            .num_color_targets = 1,
            .color_target_descriptions = (SDL_GPUColorTargetDescription[]){{
                .format = SDL_GetGPUSwapchainTextureFormat(this->_gpu_device, this->_window)
            }},
        },

        .rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL,
        .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
        .vertex_shader = vertexShader,
        .fragment_shader = fragmentShader,
    };

    this->_pipeline = SDL_CreateGPUGraphicsPipeline(this->_gpu_device, &pipelineCreateInfo);
    if (this->_pipeline == nullptr)
    {
        Utils::debug_printf("Error: SDL_CreateGPUGraphicsPipeline(): %s", SDL_GetError());
        return false;
    }

    // cleanup
    SDL_ReleaseGPUShader(this->_gpu_device, vertexShader);
    SDL_ReleaseGPUShader(this->_gpu_device, fragmentShader);

    return true;
}
// */

bool App::_init(){
    // [1] Set SDL hint
    SDL_SetHintWithPriority(SDL_HINT_WINDOWS_RAW_KEYBOARD, "1", SDL_HINT_OVERRIDE);
#if defined(_WIN32) || defined(_WIN64)
#define CURRENT_DISPLAY_SERVER "windows"
#elif defined(__linux__)
#define CURRENT_DISPLAY_SERVER "wayland"
// #define CURRENT_DISPLAY_SERVER "x11"
    SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, CURRENT_DISPLAY_SERVER, SDL_HINT_OVERRIDE);
    Utils::debug_printf("Current display server: (%s)", CURRENT_DISPLAY_SERVER);
#endif
    // [2] Setup SDL
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        Utils::debug_printf("Error: SDL_Init(): %s", SDL_GetError());
        return false;
    }
    // [3] Create SDL window graphics context
    float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    this->_window_flags = SDL_WINDOW_RESIZABLE
        | SDL_WINDOW_HIDDEN
        | SDL_WINDOW_HIGH_PIXEL_DENSITY
        ;
    this->_window = SDL_CreateWindow("Dear ImGui SDL3+SDL_GPU example", (int)(1280 * main_scale), (int)(800 * main_scale), this->_window_flags);
    if (this->_window == nullptr) {
        Utils::debug_printf("Error: SDL_CreateWindow(): %s", SDL_GetError());
        return false;
    }
    SDL_SetWindowPosition(this->_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    SDL_ShowWindow(this->_window);
    // [4] Create GPU Device
    // const char * gpu_driver = "vulkan"; // Pick vulkan gpu driver
    const char *gpu_driver = nullptr; // Let SDL pick the optimal driver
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
    SDL_SetGPUSwapchainParameters(this->_gpu_device, this->_window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_VSYNC);
    if (!this->_create_pipeline()) { return false; }
    // [6] Init gui, input manager
    this->_gui._init(this->_window, this->_gpu_device);
    this->_gui._set_debug_text(std::format("Current display server: ({}).", CURRENT_DISPLAY_SERVER));
    InputManager::_get_singleton()._load_config(INPUT_PATH);
    // [7] Subscribe to receive events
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
    SDL_ReleaseGPUGraphicsPipeline(this->_gpu_device, this->_pipeline);
    SDL_ReleaseWindowFromGPUDevice(this->_gpu_device, this->_window);
    SDL_DestroyGPUDevice(this->_gpu_device);
    SDL_DestroyWindow(this->_window);
    SDL_Quit();
}

void App::_connect_events()
{
    EventManager::_get_singleton().sink<Event::Exit>().connect<&App::_exit>(*this);
}

void App::_disconnect_events()
{
    EventManager::_get_singleton().sink<Event::Exit>().disconnect<&App::_exit>(*this);
}

void App::_event(SDL_Event &event){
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
    } break;
    case SDL_EVENT_KEY_UP: {
        std::size_t kb_index = this->_get_kb_index(event.key.which);
        InputManager::_get_singleton()._input_off(kb_index, event.key.scancode);
        this->_gui._set_debug_text(std::format("Released ({}|{}).", SDL_GetKeyName(SDL_GetKeyFromScancode(event.key.scancode, SDL_KMOD_NONE, false)), kb_index));
    } break;
    default: {
        // Utils::debug_printf("Un-implemented event (%d)", event.type);
    } break;
    }
}

void App::_loop(){
    // Main loop
    while (!this->_done)
    {
        // [1] Handle reseting all overlapped keys before checking events
        const bool* state = SDL_GetKeyboardState(nullptr);
        for (auto const &_key : InputManager::_get_singleton()._get_overlapped_keys()) {
            // Check if key is currently released on all keyboards
            if (!state[_key]) {
                // Release this key for all devices
                Utils::debug_printf("Current overlapped key is off (%s)", SDL_GetKeyName(SDL_GetKeyFromScancode(_key, SDL_KMOD_NONE, false)));
                InputManager::_get_singleton()._input_off_all(_key);
            }
        }
        // [2] Handle SDL events
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            this->_gui._event(event);
            this->_event(event);
        }
        // [If using SDL_MAIN_USE_CALLBACKS: all code below would likely be your SDL_AppIterate() function]
        if (SDL_GetWindowFlags(this->_window) & SDL_WINDOW_MINIMIZED) {
            SDL_Delay(10);
            continue;
        }

        // [3] Acquire GPU command buffer and swapchain texture
        SDL_GPUCommandBuffer* command_buffer = SDL_AcquireGPUCommandBuffer(this->_gpu_device);
        SDL_GPUTexture* swapchain_texture = nullptr;
        SDL_WaitAndAcquireGPUSwapchainTexture(command_buffer, this->_window, &swapchain_texture, nullptr, nullptr);

        // [4] Create a render pass for pipeline
        if (swapchain_texture != nullptr) {
            SDL_GPUColorTargetInfo target_info = { 0 };
            target_info.texture = swapchain_texture;
            target_info.clear_color = (SDL_FColor){ 0.0f, 0.0f, 0.0f, 1.0f };
            target_info.load_op = SDL_GPU_LOADOP_CLEAR;
            target_info.store_op = SDL_GPU_STOREOP_STORE;
            SDL_GPURenderPass* render_pass = SDL_BeginGPURenderPass(command_buffer, &target_info, 1, nullptr);
            SDL_BindGPUGraphicsPipeline(render_pass, this->_pipeline);
            SDL_DrawGPUPrimitives(render_pass, 3, 1, 0, 0);
            SDL_EndGPURenderPass(render_pass);
        }

        // [5] Draw ImGui, which overlays with another render pass
        this->_gui._construct_frame(command_buffer, swapchain_texture);
        SDL_SubmitGPUCommandBuffer(command_buffer);
    }
}

std::size_t App::_get_kb_index(std::int32_t const &_kb_id)
{
    this->_keyboards.insert(_kb_id);
    auto it = this->_keyboards.find(_kb_id);
    std::size_t index = std::distance(this->_keyboards.begin(), it);
    return index;
}