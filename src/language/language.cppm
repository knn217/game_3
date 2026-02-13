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

using LanguageVec = std::vector<std::string>;

export class LanguageManager : public Singleton<LanguageManager>
{
public:
    LanguageManager(){}
    ~LanguageManager(){}

    bool _lang_try_load(std::string const &lang_file_path, std::string const &mmap_path);
    bool _lang_export_flatbuf(std::string const &lang_file_path, std::string const &out_mmap_path);
    bool _load_mmap(std::string const &mmap_path);
    bool _is_loaded() const { return this->_lang_data != nullptr; }
    std::string_view _get_entry(uint32_t index) const;
    size_t _count() const;
private:
    LanguageVec _generate_key_vector();

    mio::mmap_source _lang_mmap_src;      // Owns the memory mapping
    const LanguagePack* _lang_data = nullptr; // View into that memory
};

export enum LanguageEntry : std::size_t {
    e_ntry__gui_start,          // gui.main_menu.buttons
    e_ntry__gui_online,
    e_ntry__gui_settings,
    e_ntry__gui_language,
    e_ntry__gui_inputs,
    e_ntry__gui_audio,
    e_ntry__gui_exit,
    e_ntry__gui_back,
    e_ntry__player,             // gui.player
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
