module;
// Local headers
// #include "define.h"
// #include "singleton/singleton.h"
#include "generated/language_generated.h"

// Dependencies
#include <mio/mmap.hpp>

// C++ standard
#include <vector>
#include <string>
#include <cstdint>
#include <cstddef>

export module language;

import singleton;
import event.gui;

#define LANG_PATH           "./resources/language/"
#define LANG_MMAP           "./resources/language/memmap/"
#define LANG_DEFAULT        LANG_PATH "EN_default.json"
#define LANG_DEFAULT_MMAP   LANG_MMAP "EN_default.json"

using LanguageVec = std::vector<std::string>;

export class LanguageManager : public Singleton<LanguageManager>
{
public:
    LanguageManager(){ _connect_events(); }
    ~LanguageManager(){ _disconnect_events(); }

    bool _lang_try_load(std::string const &lang_file_path = LANG_DEFAULT, std::string const &mmap_path = LANG_DEFAULT_MMAP);
    std::string_view _get_entry(uint32_t index) const;
    LanguageVec _get_lang_files() const;
private:
    LanguageVec _generate_key_vector();
    size_t _count() const;
    bool _lang_export_flatbuf(std::string const &lang_file_path = LANG_DEFAULT, std::string const &out_mmap_path = LANG_DEFAULT_MMAP);
    bool _load_mmap(std::string const &mmap_path);
    bool _is_loaded() const { return this->_lang_data != nullptr; }
    void _connect_events();
    void _disconnect_events();
    void _lang_gui_load(Event::Combo const &_event);

    mio::mmap_source _lang_mmap_src;      // Owns the memory mapping
    const LanguagePack* _lang_data = nullptr; // View into that memory
    std::string _prev_mmap{};
};

export enum LanguageEntry : std::size_t {
    e_ntry__gui_main,          // gui.main_menu.buttons
    e_ntry__gui_start,
    e_ntry__gui_online,
    e_ntry__gui_host_port,
    e_ntry__gui_server_ip,
    e_ntry__gui_host,
    e_ntry__gui_join,
    e_ntry__gui_chat,
    e_ntry__gui_disconnect,
    e_ntry__gui_settings,
    e_ntry__gui_language,
    e_ntry__gui_inputs,
    e_ntry__gui_audio,
    e_ntry__gui_exit,
    e_ntry__gui_back,
    e_ntry__player,             // gui.player
    e_ntry__player_1,
    e_ntry__player_2,
    e_ntry__control__up,        // gui.controls
    e_ntry__control__down,
    e_ntry__control__m_up,
    e_ntry__control__m_down,
    e_ntry__control__left,
    e_ntry__control__right,
    e_ntry__control__m_left,
    e_ntry__control__m_right,
    e_ntry__control__t_punch,
    e_ntry__control__t_kick,
    e_ntry__control__s_punch,
    e_ntry__control__s_kick,
    e_ntry__control__jump,
    e_ntry__control__shield,
    e_ntry__control__run,

    //===========
    e_ntry__last,
};
