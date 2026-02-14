module;
// Dependencies
#include <imgui.h>

module gui;

import language;

void Gui::_menu_start()
{
    MenuEventsTable buttons{
        {
            Event::Button{e_ntry__gui_start},
            Event::Button{e_ntry__gui_online},
            Event::Button{e_ntry__gui_settings},
            Event::Button{e_ntry__gui_exit},
        }
    };
    this->_menu_template(buttons);
}

void Gui::_menu_settings()
{
    MenuEventsTable buttons{
        {
            Event::Button{e_ntry__gui_language},
            Event::Button{e_ntry__gui_inputs},
            Event::Button{e_ntry__gui_audio},
            Event::Button{e_ntry__gui_back},
        }
    };
    this->_menu_template(buttons);
}

void Gui::_menu_inputs()
{
    MenuEventsTable buttons{
        // {
        //     Event::Button{e_ntry__gui_language},
        //     Event::Button{e_ntry__gui_inputs},
        //     // Event::Button{e_ntry__gui_audio},
        //     Event::Button{e_ntry__gui_back},
        // },
        // {
        //     Event::Button{e_ntry__gui_language},
        //     Event::Button{e_ntry__gui_inputs},
        //     // Event::Button{e_ntry__gui_audio},
        //     Event::Button{e_ntry__gui_back},
        // },
        // {
        //     Event::Button{e_ntry__gui_language},
        //     Event::Button{e_ntry__gui_inputs},
        //     // Event::Button{e_ntry__gui_audio},
        //     Event::Button{e_ntry__gui_back},
        // }
    };
    this->_menu_template(buttons);
}