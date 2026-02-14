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
    void create_event_widget(Event::Variant _event);
    void create_event_widget(Event::Button _event);
    void center_table(MenuEventsTable const &_menu_events);
}