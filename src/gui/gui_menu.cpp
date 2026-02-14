module;
// Dependencies
#include <imgui.h>

module gui;

import language;
import gui.utils;
import input.data;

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
            Event::ConfigKb{e_ntry__control__up,      1, e_control__up},
            Event::ConfigKb{e_ntry__control__down,    1, e_control__down},
            Event::ConfigKb{e_ntry__control__m_up,    1, e_control__m_up},
            Event::ConfigKb{e_ntry__control__m_down,  1, e_control__m_down},
            Event::ConfigKb{e_ntry__control__left,    1, e_control__left},
            Event::ConfigKb{e_ntry__control__right,   1, e_control__right},
            Event::ConfigKb{e_ntry__control__m_left,  1, e_control__m_left},
            Event::ConfigKb{e_ntry__control__m_right, 1, e_control__m_right},
            Event::ConfigKb{e_ntry__control__t_punch, 1, e_control__t_punch},
            Event::ConfigKb{e_ntry__control__t_kick,  1, e_control__t_kick},
            Event::ConfigKb{e_ntry__control__s_punch, 1, e_control__s_punch},
            Event::ConfigKb{e_ntry__control__s_kick,  1, e_control__s_kick},
            Event::ConfigKb{e_ntry__control__jump,    1, e_control__jump},
            Event::ConfigKb{e_ntry__control__shield,  1, e_control__shield},
            Event::ConfigKb{e_ntry__control__run,     1, e_control__run},
        },
        {
            Event::ConfigKb{e_ntry__control__up,      2, e_control__up},
            Event::ConfigKb{e_ntry__control__down,    2, e_control__down},
            Event::ConfigKb{e_ntry__control__m_up,    2, e_control__m_up},
            Event::ConfigKb{e_ntry__control__m_down,  2, e_control__m_down},
            Event::ConfigKb{e_ntry__control__left,    2, e_control__left},
            Event::ConfigKb{e_ntry__control__right,   2, e_control__right},
            Event::ConfigKb{e_ntry__control__m_left,  2, e_control__m_left},
            Event::ConfigKb{e_ntry__control__m_right, 2, e_control__m_right},
            Event::ConfigKb{e_ntry__control__t_punch, 2, e_control__t_punch},
            Event::ConfigKb{e_ntry__control__t_kick,  2, e_control__t_kick},
            Event::ConfigKb{e_ntry__control__s_punch, 2, e_control__s_punch},
            Event::ConfigKb{e_ntry__control__s_kick,  2, e_control__s_kick},
            Event::ConfigKb{e_ntry__control__jump,    2, e_control__jump},
            Event::ConfigKb{e_ntry__control__shield,  2, e_control__shield},
            Event::ConfigKb{e_ntry__control__run,     2, e_control__run},
        }
    };
    GuiUtils::center_table(table);
    GuiUtils::top_right_widget(Event::Button{e_ntry__gui_back});
}