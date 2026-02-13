module;
// Dependencies
#include <SDL3/SDL.h>

// C++ standard
#include <cstdint>
#include <vector>

export module gui;

import event.gui;
import language;

using MenuButtons = std::vector<std::uint8_t>;

export class Gui{
public:
    Gui();
    ~Gui();
    void _init(SDL_Window* _window, SDL_GPUDevice* _gpu_device);
    void _deinit();
    void _event(SDL_Event const &_event);
    void _construct_frame(SDL_GPUCommandBuffer* _command_buffer, SDL_GPUTexture* _swapchain_texture);
protected:
    void _switch_menu(Event::Button const &_menu);
    void _load_menu();
    void _find_menu();
    void _menu_template(MenuButtons const &_menu_buttons);
    void _menu_start();
    void _menu_settings();
private:
    std::vector<std::uint8_t> _history{e_ntry__gui_start};
};