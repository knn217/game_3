module;
// Dependencies
#include <SDL3/SDL.h>

export module renderer;

import camera;

export class Renderer{
public:
    Renderer();
    ~Renderer();
    bool _init(SDL_Window* window, SDL_GPUDevice* gpu_device);
    void _deinit();
    void _setup();
    void _release();
    void _render(SDL_GPUCommandBuffer* _command_buffer, SDL_GPUTexture* _swapchain_texture);
    void _move_camera(float const &_x = 0, float const &_y = 0, float const &_z = 0, float const &_yaw = 0, float const &_pitch = 0);
protected:
    void _connect_events(){}
    void _disconnect_events(){}
    void _upload_storage_buffers();
    void _create_buffers();
    bool _create_pipeline();
    void _upload_verts(SDL_GPUCommandBuffer* _command_buffer);
    void _upload_camera(SDL_GPUCommandBuffer* _command_buffer);
private:
    SDL_Window* _window = nullptr;
    SDL_GPUDevice* _gpu_device = nullptr;
    SDL_GPUGraphicsPipeline *_pipeline = nullptr;
    SDL_GPUBuffer* _vertex_buffer = nullptr;          // GPU-only vertex buffer (read by shader)
    SDL_GPUBuffer* _color_data_buffer = nullptr;
    SDL_GPUTransferBuffer* _transfer_buffer = nullptr; // CPU visible staging buffer
    bool _ready = false;

    Camera _camera{};
    // bool _camera_changed = false; // Turns out uniform buffer does not persist in SDL GPU design
};