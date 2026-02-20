module;
// Dependencies
#include <imgui.h>

// C++ standard
#include <string>

module gui;

import language;
import gui.utils;
import input.data;
import input.manager;

void Gui::_menu_main()
{
    GuiUtils::MenuEventsTable table{
        {
            Event::Button{e_ntry__gui_start},
            Event::Button{e_ntry__gui_online},
            Event::Button{e_ntry__gui_settings},
            Event::Button{e_ntry__gui_exit},
        }
    };
    GuiUtils::next_window_center();
    GuiUtils::create_table_window("WinMain", table);
}

void Gui::_menu_debug()
{
#ifndef NDEBUG
    GuiUtils::MenuEventsTable table{
        {
            Event::TextDebug{0, this->_timer},
            Event::TextDebug{0, this->_debug_text}
        }
    };
    GuiUtils::next_window_top_left();
    GuiUtils::create_table_window("WinDebug", table);
#endif
}

void Gui::_menu_back()
{
    GuiUtils::MenuEventsTable table{
        {
            Event::Button{e_ntry__gui_back}
        }
    };
    GuiUtils::next_window_top_right();
    GuiUtils::create_table_window("WinBack", table);
}

void Gui::_menu_start()
{
    this->_menu_back();
}

void Gui::_menu_settings()
{
    GuiUtils::MenuEventsTable table{
        {
            Event::Combo{0, LanguageManager::_get_singleton()._get_entry(e_ntry__gui_language).data(), "EN_default.json", LanguageManager::_get_singleton()._get_lang_files()},
            Event::Button{e_ntry__gui_inputs},
            Event::Button{e_ntry__gui_audio},
        }
    };
    GuiUtils::next_window_center();
    GuiUtils::create_table_window("WinSettings", table);
    this->_menu_back();
}

void Gui::_menu_inputs()
{
    GuiUtils::MenuEventsTable table{
        {
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__up).data()},
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__down).data()},
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__m_up).data()},
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__m_down).data()},
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__left).data()},
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__right).data()},
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__m_left).data()},
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__m_right).data()},
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__t_punch).data()},
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__t_kick).data()},
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__s_punch).data()},
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__s_kick).data()},
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__jump).data()},
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__shield).data()},
            Event::Text{0, LanguageManager::_get_singleton()._get_entry(e_ntry__control__run).data()},
            Event::TextDebug{0, "Bits"},
        },
        {
            Event::ConfigKb{e_ntry__control__up,      0, e_control__up},
            Event::ConfigKb{e_ntry__control__down,    0, e_control__down},
            Event::ConfigKb{e_ntry__control__m_up,    0, e_control__m_up},
            Event::ConfigKb{e_ntry__control__m_down,  0, e_control__m_down},
            Event::ConfigKb{e_ntry__control__left,    0, e_control__left},
            Event::ConfigKb{e_ntry__control__right,   0, e_control__right},
            Event::ConfigKb{e_ntry__control__m_left,  0, e_control__m_left},
            Event::ConfigKb{e_ntry__control__m_right, 0, e_control__m_right},
            Event::ConfigKb{e_ntry__control__t_punch, 0, e_control__t_punch},
            Event::ConfigKb{e_ntry__control__t_kick,  0, e_control__t_kick},
            Event::ConfigKb{e_ntry__control__s_punch, 0, e_control__s_punch},
            Event::ConfigKb{e_ntry__control__s_kick,  0, e_control__s_kick},
            Event::ConfigKb{e_ntry__control__jump,    0, e_control__jump},
            Event::ConfigKb{e_ntry__control__shield,  0, e_control__shield},
            Event::ConfigKb{e_ntry__control__run,     0, e_control__run},
            Event::TextDebug{0, InputManager::_get_singleton()._get_debug_str(0)},
        },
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
            Event::TextDebug{0, InputManager::_get_singleton()._get_debug_str(1)},
        }
    };
    GuiUtils::next_window_center();
    GuiUtils::create_table_window("WinInputs", table);
    this->_menu_back();
}