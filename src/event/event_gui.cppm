module;

// C++ standard
#include <cstdint>
#include <string>
#include <vector>
#include <variant>

export module event.gui;

import event.base;

export namespace Event{
    struct Button : public BaseEvent{
        std::size_t _language_id{};
    };
    struct Slider : public BaseEvent{
        float _value{};
    };
    struct CheckBox : public BaseEvent{
        bool _checked{};
    };
    // Display text dont trigger events
    struct Text{
        std::string _text{};
    };
    struct TextDebug{
        std::string _text{};
    };
    // ====================
    struct TextInput : public BaseEvent{
        std::size_t _language_id{}; // For the guide text
        std::string _text{};        // For the input text
    };
    struct TextInputMulti : public BaseEvent{
        std::size_t _language_id{}; // For the guide text
        std::string _text{};        // For the input text
    };
    struct ConfigKb : public BaseEvent{
        std::size_t _language_id{};
        std::uint8_t _player_id{};
        std::uint8_t _control_id{};
    };
    struct Combo : public BaseEvent{
        std::size_t _language_id{};
        std::string _current{};
        std::vector<std::string> _options{};
    };
    using Variant =  std::variant<
        Button,
        Slider,
        CheckBox,
        Text,
        TextDebug,
        TextInput,
        TextInputMulti,
        ConfigKb,
        Combo
    >;
}