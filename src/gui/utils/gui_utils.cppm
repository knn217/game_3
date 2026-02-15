module;
// Dependencies
#include <imgui.h>

// C++ standard
#include <vector>

export module gui.utils;

import event.gui;

export namespace GuiUtils{
    using MenuEventsCol = std::vector<Event::Variant>;
    using MenuEventsTable = std::vector<MenuEventsCol>;
    void create_event_widget(Event::Variant const &_event, bool const &_fill=false);
    void create_event_widget(Event::Text const &_event, bool const &_fill=false);
    void create_event_widget(Event::TextDebug const &_event, bool const &_fill=false);
    void create_event_widget(Event::Button const &_event, bool const &_fill=false);
    void create_event_widget(Event::ConfigKb const &_event, bool const &_fill=false);
    void top_left_widget(Event::Variant const &_widget_event);
    void top_right_widget(Event::Variant const &_widget_event);
    void center_table(MenuEventsTable const &_menu_events);
}