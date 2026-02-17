module;

// C++ standard
#include <cstdint>
#include <string>
#include <vector>
#include <variant>

export module event.gui;

struct Widget{
    std::uint32_t _id{};
};

export namespace Event{
    struct Button : public Widget{};
    struct Slider : public Widget{
        float _value{};
    };
    struct CheckBox : public Widget{
        bool _checked{};
    };
    struct Text : public Widget{
        std::string _text{};
    };
    struct TextDebug : public Widget{
        std::string _text{};
    };
    struct TextInput : public Widget{
        std::string _text{};
    };
    struct ConfigKb : public Widget{
        int _player_id{};
        int _control_id{};
    };
    struct Combo : public Widget{
        std::string _text{};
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
        ConfigKb,
        Combo
    >;
}