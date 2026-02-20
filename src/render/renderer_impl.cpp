module;
// Local headers

// Dependencies
#include <SDL3/SDL.h>

// C++ standard

module renderer;

import utils;
import render.utils;;

#define SHADER_PATH             "./resources/shaders_compiled/"
#define VERT_PATH               SHADER_PATH "RawTriangle.vert.hlsl.spv"
#define FRAG_PATH               SHADER_PATH "SolidColor.frag.hlsl.spv"


Renderer::Renderer(){}
Renderer::~Renderer(){}

bool Renderer::_init(SDL_Window* window, SDL_GPUDevice* gpu_device)
{
    this->_window = window;
    this->_gpu_device = gpu_device;
    if (!this->_window) {
        Utils::debug_printf("_init(): Invalid SDL window");
        return false;
    }
    if (!this->_gpu_device) {
        Utils::debug_printf("_init(): Invalid SDL GPU device");
        return false;
    }
    if (!this->_create_pipeline()) {
        Utils::debug_printf("_init(): Failed to create pipeline");
        return false;
    }
    return true;
}

void Renderer::_deinit()
{
    SDL_ReleaseGPUGraphicsPipeline(this->_gpu_device, this->_pipeline);
}

bool Renderer::_create_pipeline()
{
    // Load shaders
    SDL_GPUShader* vert_shader = RenderUtils::LoadShader(SDL_GPU_SHADERSTAGE_VERTEX, this->_gpu_device, VERT_PATH, 0, 0, 0, 0);
    if (vert_shader == nullptr) { return false; }
    SDL_GPUShader* frag_shader = RenderUtils::LoadShader(SDL_GPU_SHADERSTAGE_FRAGMENT, this->_gpu_device, FRAG_PATH, 0, 0, 0, 0);
    if (frag_shader == nullptr) { return false; }

    // Create pipeline
    SDL_GPUColorTargetDescription color_desc = {};
    color_desc.format = SDL_GetGPUSwapchainTextureFormat(this->_gpu_device, this->_window);
    SDL_GPUGraphicsPipelineCreateInfo pipeline_info = {};
    pipeline_info.target_info.num_color_targets = 1;
    pipeline_info.target_info.color_target_descriptions = &color_desc;
    pipeline_info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    pipeline_info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pipeline_info.vertex_shader = vert_shader;
    pipeline_info.fragment_shader = frag_shader;

    this->_pipeline = SDL_CreateGPUGraphicsPipeline(this->_gpu_device, &pipeline_info);
    if (this->_pipeline == nullptr)
    {
        Utils::debug_printf("Error: SDL_CreateGPUGraphicsPipeline(): %s", SDL_GetError());
        return false;
    }

    // cleanup
    SDL_ReleaseGPUShader(this->_gpu_device, vert_shader);
    SDL_ReleaseGPUShader(this->_gpu_device, frag_shader);

    return true;
}

void Renderer::_render(SDL_GPUCommandBuffer* _command_buffer, SDL_GPUTexture* _swapchain_texture)
{
    // Create a render pass for pipeline
    if (_swapchain_texture != nullptr) {
        SDL_GPUColorTargetInfo target_info = { 0 };
        target_info.texture = _swapchain_texture;
        target_info.clear_color = (SDL_FColor){ 0.0f, 0.0f, 0.0f, 1.0f };
        target_info.load_op = SDL_GPU_LOADOP_CLEAR;
        target_info.store_op = SDL_GPU_STOREOP_STORE;
        SDL_GPURenderPass* render_pass = SDL_BeginGPURenderPass(_command_buffer, &target_info, 1, nullptr);
        SDL_BindGPUGraphicsPipeline(render_pass, this->_pipeline);
        SDL_DrawGPUPrimitives(render_pass, 3, 1, 0, 0);
        SDL_EndGPURenderPass(render_pass);
    }
}
