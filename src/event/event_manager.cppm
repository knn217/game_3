module;

#import <entt/entt.hpp>

export module event:manager;

import singleton;

// Only use 1 event queue for now, remove singleton if need more in the future
class EventManager : public
    Singleton<EventManager>,
    entt::dispatcher
{};
