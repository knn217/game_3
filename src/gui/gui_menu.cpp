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
        }
    };
    GuiUtils::center_table(table);
    GuiUtils::top_right_widget(Event::Button{e_ntry__gui_back});
}

void Gui::_menu_inputs()
{
    GuiUtils::MenuEventsTable table{
        {
            Event::Button{e_ntry__control__up},
            Event::Button{e_ntry__control__down},
            Event::Button{e_ntry__control__m_up},
            Event::Button{e_ntry__control__m_down},
            Event::Button{e_ntry__control__left},
            Event::Button{e_ntry__control__right},
            Event::Button{e_ntry__control__m_left},
            Event::Button{e_ntry__control__m_right},
            Event::Button{e_ntry__control__t_punch},
            Event::Button{e_ntry__control__t_kick},
            Event::Button{e_ntry__control__s_punch},
            Event::Button{e_ntry__control__s_kick},
            Event::Button{e_ntry__control__jump},
            Event::Button{e_ntry__control__shield},
            Event::Button{e_ntry__control__run},
        },
        {
            Event::Button{e_ntry__control__up},
            Event::Button{e_ntry__control__down},
            Event::Button{e_ntry__control__m_up},
            Event::Button{e_ntry__control__m_down},
            Event::Button{e_ntry__control__left},
            Event::Button{e_ntry__control__right},
            Event::Button{e_ntry__control__m_left},
            Event::Button{e_ntry__control__m_right},
            Event::Button{e_ntry__control__t_punch},
            Event::Button{e_ntry__control__t_kick},
            Event::Button{e_ntry__control__s_punch},
            Event::Button{e_ntry__control__s_kick},
            Event::Button{e_ntry__control__jump},
            Event::Button{e_ntry__control__shield},
            Event::Button{e_ntry__control__run},
        }
    };
    GuiUtils::center_table(table);
    GuiUtils::top_right_widget(Event::Button{e_ntry__gui_back});
}