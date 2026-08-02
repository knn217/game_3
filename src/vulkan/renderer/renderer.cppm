module;
// Dependencies
#define VMA_IMPLEMENTATION // This can only be defined onece in the entire code base (maybe some VMA impl fuctions are defined as static)
#include <vk_mem_alloc.h>
#include <SDL3/SDL.h>

export module vk.renderer;

import camera;

export class VkRenderer{
public:
    VkRenderer();
    ~VkRenderer();
    bool _init(SDL_Window* _window);
    void _deinit();
    bool _setup_VMA();
    bool _create_pipeline();
    void _render(VkCommandBuffer _cmd);
    bool _init_vertex_buffer();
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
    VmaAllocator _VMA_allocator = VK_NULL_HANDLE;
    VmaAllocation _vert_buffer_alloc = VK_NULL_HANDLE;
    VkBuffer _vertex_buffer = VK_NULL_HANDLE;
    VkPipelineLayout _pipeline_layout = VK_NULL_HANDLE;
    VkPipeline _pipeline = VK_NULL_HANDLE;

    Camera _camera{};
    // bool _camera_changed = false; // Turns out uniform buffer does not persist in SDL GPU design
};