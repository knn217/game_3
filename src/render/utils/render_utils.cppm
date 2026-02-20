module;
// Dependencies
#include <SDL3/SDL.h>

export module render.utils;

export namespace RenderUtils{
    SDL_GPUShader* LoadShader(
        SDL_GPUShaderStage const &_stage,
        SDL_GPUDevice* _device,
        const char* _shader_filename,
        Uint32 const &_sampler_count,
        Uint32 const &_uniform_buffer_count,
        Uint32 const &_storage_buffer_count,
        Uint32 const &_storage_texture_count
    );
}