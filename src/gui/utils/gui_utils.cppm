module;
// Dependencies
#include <imgui.h>

export module gui.utils;

import event.gui;

export namespace GuiUtils{
    void create_event_widget(Event::Variant _event);
    void create_event_widget(Event::Button _event);
}