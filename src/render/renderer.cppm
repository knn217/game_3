module;
// Dependencies
#include <SDL3/SDL.h>

export module renderer;

export class Renderer{
public:
    Renderer();
    ~Renderer();
    bool _init(SDL_Window* window, SDL_GPUDevice* gpu_device);
    void _deinit();
    void _render(SDL_GPUCommandBuffer* _command_buffer, SDL_GPUTexture* _swapchain_texture);
protected:
    void _connect_events(){}
    void _disconnect_events(){}
    bool _create_pipeline();
private:
    SDL_Window* _window = nullptr;
    SDL_GPUDevice* _gpu_device = nullptr;
    SDL_GPUGraphicsPipeline *_pipeline = nullptr;
};