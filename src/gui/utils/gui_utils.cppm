module;
// Dependencies
#include <imgui.h>

// C++ standard
#include <vector>
#include <string>

export module gui.utils;

import event.gui;

export namespace GuiUtils{
    using MenuEventsCol = std::vector<Event::Variant>;
    using MenuEventsTable = std::vector<MenuEventsCol>;
    void create_event_widget(Event::Variant _event, bool const &_fill=false);
    void create_event_widget(Event::Text _event, bool const &_fill=false);
    void create_event_widget(Event::TextDebug _event, bool const &_fill=false);
    void create_event_widget(Event::TextInput _event, bool const &_fill=false);
    void create_event_widget(Event::TextInputMulti _event, bool const &_fill=false);
    void create_event_widget(Event::Button _event, bool const &_fill=false);
    void create_event_widget(Event::ConfigKb _event, bool const &_fill=false);
    void create_event_widget(Event::Combo _event, bool const &_fill=false);
    ImGuiWindowFlags common_window_flags();
    void next_window_center();
    void next_window_top_left();
    void next_window_top_right();
    void next_window_bottom_left();
    void next_window_bottom_right();
    void create_table_window(std::string const &_table_name, MenuEventsTable const &_menu_events);
}