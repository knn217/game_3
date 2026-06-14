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
import utils;
import network;

void Gui::_menu_main()
{
    GuiUtils::MenuEventsTable table{
        {
            Event::Button{Utils::get_type_ids<Gui>(), e_ntry__gui_start},
            Event::Button{Utils::get_type_ids<Gui>(), e_ntry__gui_online},
            Event::Button{Utils::get_type_ids<Gui>(), e_ntry__gui_settings},
            Event::Button{Utils::get_type_ids<Gui>(), e_ntry__gui_exit},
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
            Event::TextDebug{this->_timer},
            Event::TextDebug{this->_debug_text}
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
            Event::Button{Utils::get_type_ids<Gui>(), e_ntry__gui_back}
        }
    };
    GuiUtils::next_window_top_right();
    GuiUtils::create_table_window("WinBack", table);
}

void Gui::_menu_disconnect()
{
    GuiUtils::MenuEventsTable table{
        {
            Event::Button{Utils::get_type_ids<Gui, Network>(), e_ntry__gui_disconnect}
        }
    };
    GuiUtils::next_window_top_right();
    GuiUtils::create_table_window("WinBack", table);
}

void Gui::_menu_start()
{
    this->_menu_back();
}

void Gui::_menu_online()
{
    Network::_get_singleton();
    GuiUtils::MenuEventsTable table{
        {
            Event::TextInput{Utils::get_type_ids<Network>(), e_ntry__gui_host_port, Network::_get_singleton()._get_port_number()},
            Event::Button{Utils::get_type_ids<Gui, Network>(), e_ntry__gui_host},
        },
        {
            Event::TextInput{Utils::get_type_ids<Network>(), e_ntry__gui_server_ip, Network::_get_singleton()._get_server_addr()},
            Event::Button{Utils::get_type_ids<Gui, Network>(), e_ntry__gui_join},
        }
    };
    GuiUtils::next_window_center();
    GuiUtils::create_table_window("WinSettings", table);
    this->_menu_chat();
    this->_menu_back();
}

void Gui::_menu_chat()
{
    int orig_font_size = ImGui::GetIO().FontGlobalScale;
    ImGui::GetIO().FontGlobalScale = 0.5 * orig_font_size; // Scale down font size for chat
    GuiUtils::MenuEventsTable table{
        {
            Event::Text{Network::_get_singleton()._get_chat()},
            Event::TextInputMulti{Utils::get_type_ids<Network>(), e_ntry__gui_chat},
        }
    };
    GuiUtils::next_window_bottom_left();
    GuiUtils::create_table_window("WinChat", table);
    ImGui::GetIO().FontGlobalScale = orig_font_size; // Revert to original font size
}

void Gui::_menu_join()
{
    this->_menu_chat();
    this->_menu_disconnect();
}

void Gui::_menu_host()
{
    this->_menu_join();
}

void Gui::_menu_settings()
{
    GuiUtils::MenuEventsTable table{
        {
            Event::Combo{Utils::get_type_ids<>(), e_ntry__gui_language, "EN_default.json", LanguageManager::_get_singleton()._get_lang_files()},
            Event::Button{Utils::get_type_ids<Gui>(), e_ntry__gui_inputs},
            Event::Button{Utils::get_type_ids<Gui>(), e_ntry__gui_audio},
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
            Event::Text{""},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__up).data()},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__down).data()},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__m_up).data()},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__m_down).data()},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__left).data()},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__right).data()},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__m_left).data()},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__m_right).data()},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__t_punch).data()},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__t_kick).data()},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__s_punch).data()},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__s_kick).data()},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__jump).data()},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__shield).data()},
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__control__run).data()},
            Event::TextDebug{"Bits"},
        },
        {
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__player_1).data()},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__up,      0, e_control__up},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__down,    0, e_control__down},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__m_up,    0, e_control__m_up},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__m_down,  0, e_control__m_down},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__left,    0, e_control__left},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__right,   0, e_control__right},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__m_left,  0, e_control__m_left},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__m_right, 0, e_control__m_right},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__t_punch, 0, e_control__t_punch},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__t_kick,  0, e_control__t_kick},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__s_punch, 0, e_control__s_punch},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__s_kick,  0, e_control__s_kick},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__jump,    0, e_control__jump},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__shield,  0, e_control__shield},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__run,     0, e_control__run},
            Event::TextDebug{InputManager::_get_singleton()._get_debug_str(0)},
        },
        {
            Event::Text{LanguageManager::_get_singleton()._get_entry(e_ntry__player_2).data()},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__up,      1, e_control__up},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__down,    1, e_control__down},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__m_up,    1, e_control__m_up},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__m_down,  1, e_control__m_down},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__left,    1, e_control__left},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__right,   1, e_control__right},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__m_left,  1, e_control__m_left},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__m_right, 1, e_control__m_right},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__t_punch, 1, e_control__t_punch},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__t_kick,  1, e_control__t_kick},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__s_punch, 1, e_control__s_punch},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__s_kick,  1, e_control__s_kick},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__jump,    1, e_control__jump},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__shield,  1, e_control__shield},
            Event::ConfigKb{Utils::get_type_ids<>(), e_ntry__control__run,     1, e_control__run},
            Event::TextDebug{InputManager::_get_singleton()._get_debug_str(1)},
        }
    };
    GuiUtils::next_window_center();
    GuiUtils::create_table_window("WinInputs", table);
    this->_menu_back();
}