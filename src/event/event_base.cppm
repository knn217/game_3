module;

// C++ standard
#include <cstddef>

export module event.base;

export struct BaseEvent{
    std::size_t _subscriber_id{};
};
