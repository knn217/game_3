module;
// Dependencies
#include <SDL3/SDL.h>
#include <glaze/core/ostream_buffer.hpp>
#include <glaze/core/istream_buffer.hpp>
#include <glaze/core/opts.hpp>
// #include <glaze/core/reflect.hpp>
#include <glaze/json/write.hpp>
#include <glaze/json/read.hpp>
#include <glaze/json/generic.hpp>

// C++ standard
#include <bitset>
#include <fstream>
#include <set>

module input.manager;

import utils;

// Config path
#define SAVE_JSON__PATH                     "res://resources/input/input.json"

// Config keys
#define SAVE_JSON__KEY_MAPPING_CONTROL      "key_mapping_control"
#define SAVE_JSON__DEV_ID                   "dev_id"
#define SAVE_JSON__KEY_ID                   "key_id"

struct OptsInputJson : glz::opts {
    bool prettify = true;
    char indentation_char = ' ';
    std::uint8_t indentation_width = 4;
    // static constexprbool new_lines_in_arrays = false;
};

//----------------------------------------------------------------
bool InputManager::_config_input(DeviceID const &dev_id, KeyID const &key_id)
{
    if (e_pn == this->_wait_player_control._player_id || e_control__key_n == this->_wait_player_control._control_id) // there is no player input waiting config
        {return false;}
    InputDevKey input_dev_key(dev_id, key_id);
    this->_key_map_control.erase_key(input_dev_key); // erase the old index
    this->_key_map_control.erase_value(this->_wait_player_control); // erase the old input
    this->_key_map_control.insert(input_dev_key, this->_wait_player_control); // assign the new input
    this->_wait_player_control = PlayerControl(e_pn, e_control__key_n); // no longer waiting
    this->_registered_devices.emplace(dev_id);
    this->_refresh_overlapped_keys_from_map();
    Utils::debug_printf("Assign: input (%d | %d) -> control (%d | %d)",
        dev_id, key_id, this->_wait_player_control._player_id, this->_wait_player_control._control_id);
    return true;
}
//----------------------------------------------------------------
void InputManager::_input_on(DeviceID const &dev_id, KeyID const &key_id)
{
    InputDevKey input_dev_key(dev_id, key_id);
    if (!this->_key_map_control.has_key(input_dev_key))
        {return;}
    PlayerControl input_player = this->_key_map_control.get_value(input_dev_key);
    if (!this->_input_active[input_player._player_id]) {
        Utils::debug_printf("Inactive player: (%d)", input_player._player_id);
        return;
    }
    this->_toggle_input[input_player._player_id] |= (1u << input_player._control_id);
    this->_update_send_from_toggle(input_player._player_id);
    this->_update_internal_from_send(input_player._player_id);
    // this->updateSavedFromSend(input_player._player_id);
    // Utils::debug_printf("ON: (%d|%s) -> (%d|%d)",
    //     dev_id, SDL_GetKeyName(SDL_GetKeyFromScancode(key_id, SDL_KMOD_NONE, false)), input_player._player_id, input_player._control_id);
    return;
}
//----------------------------------------------------------------
void InputManager::_input_off(DeviceID const &dev_id, KeyID const &key_id)
{
    InputDevKey input_dev_key(dev_id, key_id);
    if (!this->_key_map_control.has_key(input_dev_key))
        {return;}
    PlayerControl input_player = this->_key_map_control.get_value(input_dev_key);
    if (!this->_input_active[input_player._player_id]) {
        Utils::debug_printf("Inactive player: (%d)", input_player._player_id);
        return;
    }
    this->_toggle_input[input_player._player_id] &= ~(1u << input_player._control_id);
    this->_update_send_from_toggle(input_player._player_id);
    this->_update_internal_from_send(input_player._player_id);
    // this->updateSavedFromSend(input_player._player_id);
    // Utils::debug_printf("OFF: (%d|%s) -> (%d|%d)",
    //     dev_id, SDL_GetKeyName(SDL_GetKeyFromScancode(key_id, SDL_KMOD_NONE, false)), input_player._player_id, input_player._control_id);
    return;
}
//----------------------------------------------------------------
void InputManager::_input_on_all(KeyID const &key_id)
{
    for (auto const &_dev_id : this->_registered_devices) {
        this->_input_on(_dev_id, key_id);
    }
}
//----------------------------------------------------------------
void InputManager::_input_off_all(KeyID const &key_id)
{
    for (auto const &_dev_id : this->_registered_devices) {
        this->_input_off(_dev_id, key_id);
    }
}
//----------------------------------------------------------------
void InputManager::_update_send_from_toggle(std::uint8_t const &player_id)
{
    this->_send_input[player_id].mMovementX = this->_input_data.mMovementHori[Utils::extract_bits(this->_toggle_input[player_id], 2, 4 )];
    this->_send_input[player_id].mMovementY = this->_input_data.mMovementVert[Utils::extract_bits(this->_toggle_input[player_id], 2, 0 )];
    this->_send_input[player_id].mMotionX   = this->_input_data.mMotionHori  [Utils::extract_bits(this->_toggle_input[player_id], 4, 4 )];
    this->_send_input[player_id].mMotionY   = this->_input_data.mMotionVert  [Utils::extract_bits(this->_toggle_input[player_id], 4, 0 )];
    this->_send_input[player_id].mAttack    = Utils::extract_bits(this->_toggle_input[player_id], 4, 8 ); // edge input
    this->_send_input[player_id].mJump      = Utils::extract_bits(this->_toggle_input[player_id], 1, 12); // edge input
    this->_send_input[player_id].mShield    = Utils::extract_bits(this->_toggle_input[player_id], 1, 13);
    this->_send_input[player_id].mRun       = Utils::extract_bits(this->_toggle_input[player_id], 1, 14);
    return;
}
//----------------------------------------------------------------
void InputManager::_update_internal_from_send(std::uint8_t const &player_id)
{
    this->_internal_input[player_id].mMovementX = this->_send_input[player_id].mMovementX;
    this->_internal_input[player_id].mMovementY = this->_send_input[player_id].mMovementY;
    this->_internal_input[player_id].mMotionX   = this->_send_input[player_id].mMotionX;
    this->_internal_input[player_id].mMotionY   = this->_send_input[player_id].mMotionY;
    this->_internal_input[player_id].mAttack    = this->_send_input[player_id].mAttack;
    this->_internal_input[player_id].mJump      = this->_send_input[player_id].mJump;
    this->_internal_input[player_id].mShield    = this->_send_input[player_id].mShield;
    this->_internal_input[player_id].mRun       = this->_send_input[player_id].mRun;
    return;
}
//----------------------------------------------------------------
std::uint8_t InputManager::_get_input(std::uint8_t const &player_id, std::uint8_t const &ctrl_id)
{
    std::uint8_t bit_value = Utils::extract_bits(this->_toggle_input[player_id], 1, ctrl_id);
    // Utils::debug_printf("Bit value at (%d|%d): (%d)", player_id, ctrl_id, bit_value);
    return bit_value;
}
//----------------------------------------------------------------
std::string InputManager::_get_debug_str(std::uint8_t const &player_id)
{
    std::string debug_str = std::bitset<16>(this->_get_toggle_input(player_id)).to_string();
    // Utils::debug_printf("Toggle input at (%d): (%s)", player_id, debug_str.c_str());
    return debug_str;
}
//----------------------------------------------------------------
void InputManager::_refresh_overlapped_keys_from_map()
{
    Utils::debug_printf("Refreshing the set of overlapped kb keycodes from mapping");
    // [1] Clear the current set of overlapped
    this->_overlapped_keys.clear();
    std::set<KeyID> keys{};
    for (auto const &_input_crl : this->_key_map_control.get_keys()) {
        Utils::debug_printf("Checking if unique key (%d|%s) for dev(%d)", _input_crl._key_id, SDL_GetKeyName(SDL_GetKeyFromScancode(_input_crl._key_id, SDL_KMOD_NONE, false)), _input_crl._dev_id);
        auto const &[it, success] = keys.emplace(_input_crl._key_id);
        if (success) { continue; }
        // Failed to emplace, this key is overlapped
        Utils::debug_printf("Detected overlapped key (%d|%s) for dev(%d)", _input_crl._key_id, SDL_GetKeyName(SDL_GetKeyFromScancode(_input_crl._key_id, SDL_KMOD_NONE, false)), _input_crl._dev_id);
        this->_overlapped_keys.emplace_hint(this->_overlapped_keys.end(), _input_crl._key_id);
    }
}
//----------------------------------------------------------------
void InputManager::_to_json(glz::generic &json_config) {
    for (int i = 0; i < e_pn; i++){
        for (int j = 0; j < e_control__key_n; j++){
            InputDevKey input_dev_key = this->_key_map_control.get_safe_key(PlayerControl((PlayerIndex)i, (ControlEncoding)j));
            json_config[SAVE_JSON__KEY_MAPPING_CONTROL][std::to_string(i)][std::to_string(j)][SAVE_JSON__DEV_ID] = input_dev_key._dev_id;
            json_config[SAVE_JSON__KEY_MAPPING_CONTROL][std::to_string(i)][std::to_string(j)][SAVE_JSON__KEY_ID] = input_dev_key._key_id;
        }
    }
}
//----------------------------------------------------------------
void InputManager::_from_json(glz::generic const &json_config) {
    if (!json_config.contains(SAVE_JSON__KEY_MAPPING_CONTROL))
        {return;}
    for (int i = 0; i < e_pn; i++){
        for (int j = 0; j < e_control__key_n; j++){
            InputDevKey input_dev_key(
                json_config[SAVE_JSON__KEY_MAPPING_CONTROL][std::to_string(i)][std::to_string(j)][SAVE_JSON__DEV_ID].as<std::int32_t>(),
                json_config[SAVE_JSON__KEY_MAPPING_CONTROL][std::to_string(i)][std::to_string(j)][SAVE_JSON__KEY_ID].as<KeyID>());
            this->_key_map_control.insert(input_dev_key, PlayerControl((PlayerIndex)i, (ControlEncoding)j));
            this->_registered_devices.emplace(input_dev_key._dev_id);
        }
    }
    this->_refresh_overlapped_keys_from_map();
}
//----------------------------------------------------------------
bool InputManager::_save_config(std::string file_name)
{
    if (!Utils::create_parent_path(file_name)) {
        Utils::debug_printf("Error: Could not create path for config file: %s", file_name.c_str());
        return false;
    }
    std::ofstream output_file(file_name);
    if (!output_file) {
        Utils::debug_printf("Error: Could not save config file: %s", file_name.c_str());
        return false;
    }
    glz::generic json_config;
    this->_to_json(json_config);
    glz::basic_ostream_buffer<std::ofstream> output_buffer(output_file);
    auto error = glz::write<OptsInputJson{.prettify = true}>(json_config, output_buffer);
    if (error) {
        Utils::debug_printf("Error: Could not write JSON file: %s", file_name.c_str());
        // std::string descriptive_error = glz::format_error(error, output_buffer);
        // Utils::debug_printf("Error: %s", descriptive_error.c_str());
        return false;
    }
    Utils::debug_printf("Saved input to (%s)", file_name.c_str());
    return true;
}
//----------------------------------------------------------------
bool InputManager::_load_config(std::string file_name)
{
    std::ifstream input_file(file_name);
    if (!input_file.good()) {
        Utils::debug_printf("Could not load config file: %s", file_name.c_str());
        return false;
    }
    glz::generic json_config;
    glz::basic_istream_buffer<std::ifstream> input_buffer(input_file);
    auto error = glz::read_json(json_config, input_buffer);
    if (error) {
        Utils::debug_printf("Error: Could not parse invalid JSON file: %s", file_name.c_str());
        // std::string descriptive_error = glz::format_error(error, input_buffer);
        // Utils::debug_printf("Error: %s", descriptive_error.c_str());
        return false;
    }
    this->_from_json(json_config);
    Utils::debug_printf("Loaded input from (%s)", file_name.c_str());
    return true;
}
