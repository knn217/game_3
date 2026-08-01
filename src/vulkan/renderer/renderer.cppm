module;
// Dependencies
#include <SDL3/SDL.h>

export module vk.renderer;

import camera;

export class VkRenderer{
public:
    VkRenderer();
    ~VkRenderer();
    bool _init(SDL_Window* _window);
    bool _init_vertex_buffer();
    bool _create_pipeline();
    void _deinit();
    void _render();
    void _move_camera(float const &_x = 0, float const &_y = 0, float const &_z = 0, float const &_yaw = 0, float const &_pitch = 0);
protected:
    void _connect_events(){}
    void _disconnect_events(){}
    void _upload_storage_buffers();
    void _create_buffers();
    void _upload_verts();
    void _upload_camera();
private:
    bool _ready = false;

    Camera _camera{};
    // bool _camera_changed = false; // Turns out uniform buffer does not persist in SDL GPU design
};