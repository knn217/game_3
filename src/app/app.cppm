module;
// Dependencies
#include <SDL3/SDL.h>
#include <tsl/ordered_set.h>

export module app;

import singleton;
import gui;

using tsl_set = tsl::ordered_set<std::int32_t,
    std::hash<std::int32_t>, std::equal_to<std::int32_t>,
    std::allocator<std::int32_t>, std::vector<std::int32_t>>;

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
    std::size_t _get_kb_index(std::int32_t const &_kb_id);
    bool _create_pipeline();
    void _event(SDL_Event &event);
    void _exit() { this->_done = true; }
private:
    SDL_WindowFlags _window_flags{};
    SDL_Window* _window = nullptr;
    SDL_GPUDevice* _gpu_device = nullptr;
    SDL_GPUGraphicsPipeline *_pipeline = nullptr;
    Gui _gui{};
    bool _done{false}, _fullscreen{false};
    tsl_set _keyboards{};
};