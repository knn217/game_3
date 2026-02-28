module;

// C++ standard
#include <cstddef>
#include <set>

export module event.base;

export struct BaseEvent{
    std::set<std::size_t> _subscriber_ids{};
};
