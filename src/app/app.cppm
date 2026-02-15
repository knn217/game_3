module;
// Dependencies
#include <SDL3/SDL.h>

export module app;

import singleton;
import gui;

export class App : public Singleton<App> {
protected:
    App();
    ~App();
public:
    bool _init();
    void _loop();
    void _deinit();
protected:
    void _connect_events();
    void _disconnect_events();
    void _event(SDL_Event &event);
    void _exit() { this->_done = true; }
private:
    SDL_WindowFlags _window_flags{};
    SDL_Window* _window = nullptr;
    SDL_GPUDevice* _gpu_device = nullptr;
    Gui _gui{};
    bool _done{false}, _fullscreen{false};
};