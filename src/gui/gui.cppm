module;
#include <SDL3/SDL.h>

export module gui;

#import <cstdint>

export enum GuiId : std::uint8_t {
    e_main,
/*  |--*/e_start,
/*       |---*/e_in_game,
/*  |--*/e_online,
/*  |--*/e_settings,
/*       |---*/e_language,
/*       |---*/e_inputs,
/*       |---*/e_audio,
/*  |--*/e_exit,
    e_back,
    //common gui-----------
};

export class Gui{
public:
    Gui();
    ~Gui();
    void _init(SDL_Window* _window, SDL_GPUDevice* _gpu_device);
    void _deinit();
    void _event(SDL_Event const &_event);
    void _demo(SDL_GPUCommandBuffer* _command_buffer, SDL_GPUTexture* _swapchain_texture);
};