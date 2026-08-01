module;
// Dependencies
#include <SDL3/SDL.h>
#include <backends/imgui_impl_vulkan.h>
#include <volk.h>

// C++ standard
#include <cstdint>
#include <vector>
#include <string>

export module gui;

import event.gui;
import language;
import vk.renderer;

export class Gui
{
public:
    Gui();
    ~Gui();
    bool _init(SDL_Window* _window);
    void _deinit();
    void _event_sdl(SDL_Event const &_event);
    void _construct_frame(SDL_Window* _window, VkRenderer &_renderer);
    void _set_debug_text(std::string const &_text);
    void _set_timer(std::string const &_text);
    std::uint8_t _get_current_menu() { return this->_history.back(); }

    void _setup_vulkan_window(int width, int height);
    void _cleanup_vulkan_window();
    void _frame_render(ImDrawData* draw_data, VkRenderer &_renderer);
    void _frame_present();
protected:
    void _connect_events();
    void _disconnect_events();
    void _switch_menu(Event::Button const &_menu);
    void _scale();
    void _load_menu();
    void _find_menu();
    void _menu_main();
    void _menu_start();
    void _menu_online();
    void _menu_chat();
    void _menu_join();
    void _menu_host();
    void _menu_disconnect();
    void _menu_settings();
    void _menu_inputs();
    void _menu_back();
    void _menu_debug();
private:
    std::vector<std::uint8_t> _history{e_ntry__gui_main};
#ifndef NDEBUG
    std::string _debug_text{"Default debug text"};
    std::string _timer{""};
#endif
};