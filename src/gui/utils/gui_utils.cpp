module;
// Dependencies
#define IMGUI_DEFINE_MATH_OPERATORS
#include <imgui_internal.h>
#include <SDL3/SDL.h>

// C++ standard
#include <variant>
#include <algorithm>
#include <string>

module gui.utils;

import event.manager;
import event.gui;
import language;
import utils;
import input.manager;

namespace GuiUtils{
    void create_event_widget(Event::Variant _event, bool const &_fill)
    {
        Utils::debug_printf("This is the default variant event, please implement the correct event type");
    }

    void create_event_widget(Event::Text _event, bool const &_fill)
    {
        ImGui::AlignTextToFramePadding();
        ImGui::Text("%s", _event._text.c_str());
    }

    void create_event_widget(Event::TextDebug _event, bool const &_fill)
    {
#ifndef NDEBUG
        ImGui::AlignTextToFramePadding();
        ImGui::Text("%s", _event._text.c_str());
#endif
    }

    void create_event_widget(Event::Button _event, bool const &_fill)
    {
        std::string button_text{LanguageManager::_get_singleton()._get_entry(_event._id)};
        ImVec2 button_size = ImGui::CalcTextSize(button_text.c_str()) + ImGui::GetStyle().FramePadding * 2;
        ImVec2 group_size = ImGui::GetContentRegionAvail();
        if (_fill && (button_size.x < group_size.x)) { button_size.x = group_size.x; }
        if (ImGui::Button(button_text.c_str(), button_size)) {
           EventManager::_get_singleton().trigger(_event);
        }
    }

    void create_event_widget(Event::ConfigKb _event, bool const &_fill)
    {
        const ImVec4 player_colors[e_pn]{
            {1.0f, 0.0f, 0.0f, 1.0f},
            {0.0f, 0.0f, 1.0f, 1.0f}
        };
        std::string button_text{std::to_string(_event._player_id) + ": "};
        InputDevKey input_dev_key{};
        bool active = (InputManager::_get_singleton()._ctrl_2_input(input_dev_key, _event._player_id, _event._control_id))
            && (0 != input_dev_key._key_id);
        if (active) {
            button_text += std::to_string(input_dev_key._dev_id)
                + " | " + std::string(SDL_GetKeyName(SDL_GetKeyFromScancode(input_dev_key._key_id, SDL_KMOD_NONE, false)));
        } else {
            button_text.append(LanguageManager::_get_singleton()._get_entry(_event._id));
        }
        ImVec2 button_size = ImGui::CalcTextSize(button_text.c_str()) + ImGui::GetStyle().FramePadding * 2;
        ImVec2 group_size = ImGui::GetContentRegionAvail();
        if (_fill && (button_size.x < group_size.x)) { button_size.x = group_size.x; }
        InputManager::_get_singleton()._get_debug_str(_event._player_id);
        bool pressed = InputManager::_get_singleton()._get_input(_event._player_id, _event._control_id);
        if (active && pressed){ ImGui::PushStyleColor(ImGuiCol_Button, player_colors[_event._player_id]); }
        if (ImGui::Button(button_text.c_str(), button_size)) {
            // Correct design is to trigger via EventManager so that all class can receive event
            // But this event is too specific for Keyboard -> only InputManager use this
            InputManager::_get_singleton()._toggle_wait_input(_event._player_id, _event._control_id);
        }
        if (active && pressed){ ImGui::PopStyleColor(1); }
    }

    void create_event_widget(Event::Combo _event, bool const &_fill)
    {
        static std::string current_item = _event._current;
        static float width = ImGui::CalcTextSize(current_item.c_str()).x + ImGui::GetFrameHeight() + ImGui::GetStyle().FramePadding.x * 2;
        ImGui::SetNextItemWidth(width);
        if (ImGui::BeginCombo(_event._text.c_str(), current_item.c_str())) // The second parameter is the label previewed before opening the combo.
        {
            for (auto const &_option : _event._options)
            {
                bool is_selected = (current_item == _option); // You can store your selection however you want, outside or inside your objects
                if (ImGui::Selectable(_option.c_str(), is_selected)) {
                    current_item = _option;
                    _event._current = _option;
                    width = ImGui::CalcTextSize(current_item.c_str()).x + ImGui::GetFrameHeight() + ImGui::GetStyle().FramePadding.x * 2;
                    EventManager::_get_singleton().trigger(_event);
                }
                if (is_selected) { ImGui::SetItemDefaultFocus(); } // Focus on the selected item
            }
            ImGui::EndCombo();
        }
    }

    void top_left_widget(Event::Variant const &_widget_event)
    {
        const ImVec2 top_left{ImGui::GetStyle().FramePadding};
        ImGui::SetCursorPos(top_left);
        std::visit([](auto&& _arg){ GuiUtils::create_event_widget(_arg); }, _widget_event);
    }

    void top_right_widget(Event::Variant const &_widget_event)
    {
        static ImVec2 top_right{ImGui::GetContentRegionAvail().x, ImGui::GetStyle().FramePadding.y};
        ImGui::SetCursorPos(top_right);
        std::visit([](auto&& _arg){ GuiUtils::create_event_widget(_arg); }, _widget_event);
        top_right.x = ImGui::GetContentRegionAvail().x - ImGui::GetItemRectSize().x;
    }

    void center_table(MenuEventsTable const &_menu_events)
    {
        if (!_menu_events.size()) { return; }
        static ImVec2 table_size{1, 0};
        ImVec2 offset = (ImGui::GetContentRegionAvail() - table_size) * 0.5f;
        // Floor the offset to handle odd pixel count, which cause jitter
        offset.x = floorf(offset.x);
        offset.y = floorf(offset.y);
        ImGui::SetCursorPos(ImGui::GetCursorPos() + offset);
        ImGuiTableFlags flags = ImGuiTableFlags_SizingFixedFit
            | ImGuiTableFlags_NoHostExtendX
            | ImGuiTableFlags_NoHostExtendY
            ;
        if (ImGui::BeginTable("CenteredTable", _menu_events.size(), flags, table_size)) {
            // ImGui::TableSetupColumn("StretchCol", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableNextRow();
            // Use group to capture min/max cursor pos of all widgets -> full table size
            ImGui::BeginGroup();
            for (auto const &_col : _menu_events) {
                ImGui::TableNextColumn();
                for (auto const &_widget : _col) {
                    std::visit([](auto&& _arg){ GuiUtils::create_event_widget(_arg, true); }, _widget);
                }
            }
            ImGui::EndGroup();
            table_size = ImGui::GetItemRectSize();
            ImGui::EndTable();
            // ImGui::Text("Table size: %.1f x %.1f", table_size.x, table_size.y);
        }
    }
}