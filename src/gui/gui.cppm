module;
// Dependencies
#include <SDL3/SDL.h>
#include <imgui_internal.h>

// C++ standard
#include <cstdint>
#include <vector>
#include <string>
#include <map>

export module gui;

import singleton;
import event.gui;
import language;

export class Gui : public Singleton<Gui>
{
public:
    Gui();
    ~Gui();
    bool _init(SDL_Window* _window, SDL_GPUDevice* _gpu_device);
    void _deinit();
    void _event(SDL_Event const &_event);
    void _construct_frame(SDL_GPUCommandBuffer* _command_buffer, SDL_GPUTexture* _swapchain_texture);
    void _set_debug_text(std::string const &_text);
    void _set_timer(std::string const &_text);
    void _add_interactive(std::size_t const &_key, ImRect const &_val);
    bool _get_interactive(std::size_t const &_key, ImRect &_val);
    std::map<std::size_t, ImRect> _get_interactives() { return this->_interactives; }
    std::uint8_t _get_current_menu() { return this->_history.back(); }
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
    std::map<std::size_t, ImRect> _interactives{};
#ifndef NDEBUG
    std::string _debug_text{"Default debug text"};
    std::string _timer{""};
#endif
};