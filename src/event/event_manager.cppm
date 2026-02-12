module;
// Dependencies
#include <entt/entt.hpp>

// #include <functional>

export module event.manager;

import singleton;

// Only use 1 event queue for now, remove singleton if need more in the future
export class EventManager :
    public Singleton<EventManager>,
    public entt::dispatcher
{};
