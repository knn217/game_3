module;

// C++ standard
// #include <cstdint>
// #include <string>
// #include <variant>

export module event.app;

import event.base;

export namespace Event{
    struct Exit{}; // Exit does not need to specify subscriber to trigger, all subscriber have to handle
    struct RenderOn : public BaseEvent{};
    struct RenderOff : public BaseEvent{};
}