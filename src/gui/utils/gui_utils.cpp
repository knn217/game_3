module;
// Dependencies
#define IMGUI_DEFINE_MATH_OPERATORS
#include <imgui_internal.h>

// C++ standard
#include <variant>
#include <algorithm>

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

    void center_table(MenuEventsTable const &_menu_events)
    {
        if (!_menu_events.size()) { return; }
        static ImVec2 table_size{1, 0};
        ImVec2 offset = (ImGui::GetContentRegionAvail() - table_size) * 0.5f;
        ImGui::SetCursorPos(ImGui::GetCursorPos() + offset);
        ImGuiTableFlags flags = ImGuiTableFlags_SizingFixedFit
            | ImGuiTableFlags_NoHostExtendX
            | ImGuiTableFlags_NoHostExtendY
            ;
        if (ImGui::BeginTable("CenteredTable", _menu_events.size(), flags, table_size)) {
            // ImGui::TableSetupColumn("StretchCol", ImGuiTableColumnFlags_WidthStretch);
            ImGui::PushItemWidth(-1);
            table_size = ImVec2{0, 0};
            ImGui::TableNextRow();
            for (auto const &_col : _menu_events) {
                ImVec2 col_size{0, 0};
                ImGui::TableNextColumn();
                for (auto const &_widget : _col) {
                    std::visit([](auto&& _arg){ GuiUtils::create_event_widget(_arg); }, _widget);
                    ImVec2 size = ImGui::GetItemRectSize();
                    col_size.y += size.y + ImGui::GetStyle().FramePadding.y * 2;
                    col_size.x = std::max(col_size.x, size.x);
                }
                table_size.x += col_size.x + ImGui::GetStyle().FramePadding.x * 2;
                table_size.y = std::max(table_size.y, col_size.y);
            }
            ImGui::PopItemWidth();
            ImGui::EndTable();
            // table_size = ImGui::GetItemRectSize();
            ImGui::Text("Table size: %.1f x %.1f", table_size.x, table_size.y);
        }
    }


}