module;
// Dependencies
#include <imgui.h>

module gui;

import language;
import gui.utils;

void Gui::_menu_start()
{
    GuiUtils::MenuEventsTable table{
        {
            Event::Button{e_ntry__gui_start},
            Event::Button{e_ntry__gui_online},
            Event::Button{e_ntry__gui_settings},
            Event::Button{e_ntry__gui_exit},
        }
    };
    GuiUtils::center_table(table);
}

void Gui::_menu_settings()
{
    GuiUtils::MenuEventsTable table{
        {
            Event::Button{e_ntry__gui_language},
            Event::Button{e_ntry__gui_inputs},
            Event::Button{e_ntry__gui_audio},
            Event::Button{e_ntry__gui_back},
        }
    };
    GuiUtils::center_table(table);
}

void Gui::_menu_inputs()
{
    GuiUtils::MenuEventsTable table{
        {
            Event::Button{e_ntry__control__up},
            Event::Button{e_ntry__control__down},
            Event::Button{e_ntry__control__m_up},
        },
        {
            Event::Button{e_ntry__control__m_down},
            Event::Button{e_ntry__control__left},
            Event::Button{e_ntry__control__right},
        },
        {
            Event::Button{e_ntry__control__m_left},
            Event::Button{e_ntry__control__m_right},
            Event::Button{e_ntry__control__t_punch},
        }
    };
    GuiUtils::center_table(table);
}