module;
// Local headers
// #include "define.h"
// #include "language.h"
// #include "log/log.hpp"
// #include "utils/utils.h"
#include "generated/language_generated.h"

// Dependencies
#include <flatbuffers/flatbuffers.h>
#include <flatbuffers/idl.h>
#include <glaze/json/generic.hpp>

// C++ standard
#include <iostream>
#include <fstream>

module language;

import event.manager;
import event.gui;
import utils;

#define LANG_PATH           "./resources/language/"
#define LANG_MMAP           "./resources/language/memmap/"
#define LANG_DEFAULT        LANG_PATH "EN_default.json"
#define LANG_DEFAULT_MMAP   LANG_MMAP "EN_default.json"

bool LanguageManager::_lang_try_load(std::string const &lang_file_path, std::string const &mmap_path)
{
    Utils::debug_printf("Loading language from (%s) into map (%s)", lang_file_path.c_str(), mmap_path.c_str());
    if (this->_load_mmap(mmap_path)) { return true; }
    if (!this->_lang_export_flatbuf(lang_file_path, mmap_path)) { return false; }
    if (!this->_load_mmap(mmap_path)) { return false; }
    return true;
}

void LanguageManager::_lang_gui_load(Event::Combo const &_event)
{
    const std::string lang_file_path = LANG_PATH + _event._current;
    const std::string mmap_path = LANG_MMAP + _event._current;
    if (!this->_lang_try_load(lang_file_path, mmap_path)){
        // Load previous language mmap if failed
        this->_load_mmap(this->_prev_mmap);
    }
}

LanguageVec LanguageManager::_get_lang_files() const
{
    auto files = Utils::list_dir_files(LANG_PATH);
    LanguageVec file_names{};
    for (auto const &_file : files) {
        file_names.push_back(_file.filename().string());
    }
    return file_names;
}

bool LanguageManager::_lang_export_flatbuf(std::string const &lang_file_path, std::string const &out_mmap_path)
{
    Utils::debug_printf("Loading language from (%s)", lang_file_path.c_str());
    // [1] Load language keys
    LanguageVec lang_vector = this->_generate_key_vector();
    // [2] Load language from JSON
    glz::error_ctx ec{};
    std::unordered_map<std::string, std::string> values_map;
    if (ec = glz::read_file_json(values_map, lang_file_path, std::string{}); ec != glz::error_code::none) {
        Utils::debug_printf("Load key json failed with error code (%s)", glz::format_error(ec).c_str());
        return false;
    }
    if (values_map.size() != lang_vector.size()){
        Utils::debug_printf("Loaded language map should have size (%d), please check file again (%s)", (int)lang_vector.size(), lang_file_path.c_str());
        return false;
    }
    // [3] Convert to vector of strings
    for (auto &record : lang_vector) {
        auto iter = values_map.find(record);
        if (iter == values_map.end()) {
            record = "";           // or fallback / error
            return false;
        }
        record = iter->second;   // replace key with localized string
    }
    // [4] Build FlatBuffer
    flatbuffers::FlatBufferBuilder builder(1024);
    auto strings_vec = builder.CreateVectorOfStrings(lang_vector);
    auto root = CreateLanguagePack(builder, strings_vec);
    builder.Finish(root);
    // [5] Save for future mmap
    Utils::debug_printf("Saving language bin to (%s)", out_mmap_path.c_str());
    if(!Utils::create_parent_path(out_mmap_path)){
        return false;
    }
    std::ofstream out(out_mmap_path, std::ios::binary);
    out.write((char*)builder.GetBufferPointer(), builder.GetSize());

    return true;
}

// Load a file: returns true on success, false on failure
bool LanguageManager::_load_mmap(std::string const &mmap_path) {
    std::error_code ec;
    // 1. Remap the source (automatically unmaps the old file)
    this->_lang_mmap_src.map(mmap_path, ec);
    if (ec) {
        Utils::debug_printf("Mio Error when loading (%s): (%s)", mmap_path.c_str(), ec.message().c_str());
        this->_lang_data = nullptr; // Invalidate current pointer
        return false;
    }
    // 2. Refresh the FlatBuffer root pointer to the new memory location
    this->_lang_data = GetLanguagePack(this->_lang_mmap_src.data());
    // 3. Validate mmap size
    if (e_ntry__last != this->_count()) {
        Utils::debug_printf("Incorrect vector size, this mmap might be deprecated (%s)", mmap_path.c_str());
        this->_lang_data = nullptr; // Invalidate current pointer
        return false;
    }
    this->_prev_mmap = mmap_path;
    return true;
}

std::string_view LanguageManager::_get_entry(uint32_t index) const {
    // 1. Ensure the file is loaded
    if (nullptr == this->_lang_data) { return ""; }
    // 2. Get the vector pointer
    auto entries = this->_lang_data->entry();
    // 3. Check if the vector exists and the index is safe
    if (nullptr == entries) { return ""; }
    // 4. Get the specific string pointer from the map
    if (index >= entries->size()) { return ""; }
    const flatbuffers::String* fb_str = entries->Get(index);
    if (nullptr == fb_str) { return ""; }
    // Return a view pointing to the mio memory
    return std::string_view(fb_str->c_str(), fb_str->size());
}

size_t LanguageManager::_count() const {
    // 1. Check if a file is actually loaded
    if (nullptr == this->_lang_data) { return 0; }
    // 2. Get the pointer to the entry vector
    auto entries = this->_lang_data->entry();
    // 3. Ensure the vector itself isn't null in the buffer
    if (nullptr == entries) { return 0; }
    return entries->size();
}

void LanguageManager::_connect_events()
{
    EventManager::_get_singleton().sink<Event::Combo>().connect<&LanguageManager::_lang_gui_load>(*this);
}

void LanguageManager::_disconnect_events()
{
    EventManager::_get_singleton().sink<Event::Combo>().disconnect<&LanguageManager::_lang_gui_load>(*this);
}

LanguageVec LanguageManager::_generate_key_vector()
{
    LanguageVec key_vector(e_ntry__last);
    key_vector[e_ntry__gui_main] = "gui_main";                    // gui.main_menu.buttons
    key_vector[e_ntry__gui_start] = "gui_start";
    key_vector[e_ntry__gui_online] = "gui_online";
    key_vector[e_ntry__gui_host_port] = "gui_host_port";
    key_vector[e_ntry__gui_server_ip] = "gui_server_ip";
    key_vector[e_ntry__gui_host] = "gui_host";
    key_vector[e_ntry__gui_join] = "gui_join";
    key_vector[e_ntry__gui_chat] = "gui_chat";
    key_vector[e_ntry__gui_disconnect] = "gui_disconnect";
    key_vector[e_ntry__gui_settings] = "gui_settings";
    key_vector[e_ntry__gui_language] = "gui_language";
    key_vector[e_ntry__gui_inputs] = "gui_inputs";
    key_vector[e_ntry__gui_audio] = "gui_audio";
    key_vector[e_ntry__gui_exit] = "gui_exit";
    key_vector[e_ntry__gui_back] = "gui_back";
    key_vector[e_ntry__player] = "player";                          // gui.player
    key_vector[e_ntry__player_1] = "player_1";
    key_vector[e_ntry__player_2] = "player_2";
    key_vector[e_ntry__control__up] = "control__up";                // gui.controls
    key_vector[e_ntry__control__down] = "control__down";
    key_vector[e_ntry__control__m_up] = "control__m_up";
    key_vector[e_ntry__control__m_down] = "control__m_down";
    key_vector[e_ntry__control__left] = "control__left";
    key_vector[e_ntry__control__right] = "control__right";
    key_vector[e_ntry__control__m_left] = "control__m_left";
    key_vector[e_ntry__control__m_right] = "control__m_right";
    key_vector[e_ntry__control__t_punch] = "control__t_punch";
    key_vector[e_ntry__control__t_kick] = "control__t_kick";
    key_vector[e_ntry__control__s_punch] = "control__s_punch";
    key_vector[e_ntry__control__s_kick] = "control__s_kick";
    key_vector[e_ntry__control__jump] = "control__jump";
    key_vector[e_ntry__control__shield] = "control__shield";
    key_vector[e_ntry__control__run] = "control__run";

    return key_vector;
}
