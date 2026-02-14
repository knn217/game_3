module;
// Dependencies
#define IMGUI_DEFINE_MATH_OPERATORS
#include <imgui_internal.h>

module gui.utils;

import event.manager;
import event.gui;
import language;
import utils;

namespace GuiUtils{
    void create_event_widget(Event::Variant _event)
    {
        Utils::debug_printf("This is the default variant event, please implement the correct event type");
    }

    void create_event_widget(Event::Button _event)
    {
        const char* button_text = LanguageManager::_get_singleton()._get_entry(_event._id).data();
        ImVec2 button_size = ImGui::CalcTextSize(button_text) + ImGui::GetStyle().FramePadding * 2;
        float col_width = ImGui::GetColumnWidth();
        ImVec2 size{-FLT_MIN, 0};
        // ImGui::Text("text: (%.1f x %.1f) | col: (%.1f)", button_size.x, button_size.y, col_width);
        if (button_size.x > col_width) { size = button_size; }
        if (ImGui::Button(button_text, size)) {
           EventManager::_get_singleton().trigger(Event::Button{_event._id});
        }
    }

}