module;
// Dependencies
#include <SDL3/SDL.h>

module render.utils;

import utils;

namespace RenderUtils{
    SDL_GPUShader* LoadShader(
        SDL_GPUShaderStage const &_stage,
        SDL_GPUDevice* _device,
        const char* _shader_filename,
        Uint32 const &_sampler_count,
        Uint32 const &_uniform_buffer_count,
        Uint32 const &_storage_buffer_count,
        Uint32 const &_storage_texture_count
    ) {
        Utils::debug_printf("Loading shader at: (%s)", _shader_filename);
        SDL_GPUShaderFormat supported_format = SDL_GPU_SHADERFORMAT_SPIRV;
        size_t code_size = 0;
        void* code = SDL_LoadFile(_shader_filename, &code_size);
        if (code == nullptr) {
            Utils::debug_printf("Error: SDL_LoadFile(): %s", SDL_GetError());
            return nullptr;
        }

        SDL_GPUShaderCreateInfo shader_info = {};
        shader_info.code = (const Uint8 *)code;
        shader_info.code_size = code_size;
        shader_info.entrypoint = "main";
        shader_info.format = supported_format;
        shader_info.stage = _stage;
        shader_info.num_samplers = _sampler_count;
        shader_info.num_uniform_buffers = _uniform_buffer_count;
        shader_info.num_storage_buffers = _storage_buffer_count;
        shader_info.num_storage_textures = _storage_texture_count;
        SDL_GPUShader* shader = SDL_CreateGPUShader(_device, &shader_info);
        if (shader == nullptr) {
            Utils::debug_printf("Error: SDL_CreateGPUShader(): %s", SDL_GetError());
            SDL_free(code);
            return nullptr;
        }

        SDL_free(code);
        return shader;
    }
}