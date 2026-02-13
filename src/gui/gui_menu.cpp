module;
// Dependencies
#include <imgui.h>

module gui;

import language;

void Gui::_menu_start()
{
    MenuButtons buttons{
        e_ntry__gui_start,
        e_ntry__gui_online,
        e_ntry__gui_settings,
        e_ntry__gui_exit,
    };
    this->_menu_template(buttons);
}

void Gui::_menu_settings()
{
    MenuButtons buttons{
        e_ntry__gui_language,
        e_ntry__gui_inputs,
        e_ntry__gui_audio,
        e_ntry__gui_back,
    };
    this->_menu_template(buttons);
}