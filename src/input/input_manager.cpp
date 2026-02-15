module;
// Dependencies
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

module input.manager;

import utils;

// Config path
#define SAVE_JSON__PATH             "res://resources/input/input.json"

// Config keys
#define SAVE_JSON__KEY_MAP_CONTROL  "key_map_control"
#define SAVE_JSON__DEV_ID           "dev_id"
#define SAVE_JSON__KEY_ID           "key_id"

struct OptsInputJson : glz::opts {
    bool prettify = true;
    char indentation_char = ' ';
    std::uint8_t indentation_width = 4;
    // static constexprbool new_lines_in_arrays = false;
};

//----------------------------------------------------------------
bool InputManager::_config_input(const DeviceID& dev_id, const KeyID& key_id)
{
    if (e_pn == this->_wait_player_control._player_id || e_control__key_n == this->_wait_player_control._control_id) // there is no player input waiting config
        {return false;}
    InputDevKey input_dev_key(dev_id, key_id);
    this->_key_map_control.erase_key(input_dev_key); // erase the old index
    this->_key_map_control.erase_value(this->_wait_player_control); // erase the old input
    this->_key_map_control.insert(input_dev_key, this->_wait_player_control); // assign the new input
    this->_wait_player_control = PlayerControl(e_pn, e_control__key_n); // no longer waiting
    Utils::debug_printf("Assign: input (%d | %d) -> control (%d | %d)",
        dev_id, key_id, this->_wait_player_control._player_id, this->_wait_player_control._control_id);
    return true;
}
//----------------------------------------------------------------
void InputManager::_input_on(const DeviceID& dev_id, const KeyID& key_id)
{
    this->_config_input(dev_id, key_id);
    InputDevKey input_dev_key(dev_id, key_id);
    if (!this->_key_map_control.has_key(input_dev_key))
        {return;}
    PlayerControl input_player = this->_key_map_control.get_value(input_dev_key);
    if (!this->_input_active[input_player._player_id])
        {return;}
    this->_toggle_input[input_player._player_id] |= (1u << input_player._control_id);
    this->_update_send_from_toggle(input_player._player_id);
    this->_update_internal_from_send(input_player._player_id);
    // this->updateSavedFromSend(input_player._player_id);
    Utils::debug_printf("ON: (%d|%d) -> (%d|%d)",
        dev_id, key_id, input_player._player_id, input_player._control_id);
    return;
}
//----------------------------------------------------------------
void InputManager::_input_off(const DeviceID& dev_id, const KeyID& key_id)
{
    this->_config_input(dev_id, key_id);
    InputDevKey input_dev_key(dev_id, key_id);
    if (!this->_key_map_control.has_key(input_dev_key))
        {return;}
    PlayerControl input_player = this->_key_map_control.get_value(input_dev_key);
    if (!this->_input_active[input_player._player_id])
        {return;}
    this->_toggle_input[input_player._player_id] &= ~(1u << input_player._control_id);
    this->_update_send_from_toggle(input_player._player_id);
    this->_update_internal_from_send(input_player._player_id);
    // this->updateSavedFromSend(input_player._player_id);
    Utils::debug_printf("OFF: (%d|%d) -> (%d|%d)",
        dev_id, key_id, input_player._player_id, input_player._control_id);
    return;
}
//----------------------------------------------------------------
auto InputManager::_update_send_from_toggle(PlayerIndex index) -> void
{
    this->_send_input[index].mMovementX = this->_input_data.mMovementHori[Utils::extract_bits(this->_toggle_input[index], 2, 4 )];
    this->_send_input[index].mMovementY = this->_input_data.mMovementVert[Utils::extract_bits(this->_toggle_input[index], 2, 0 )];
    this->_send_input[index].mMotionX   = this->_input_data.mMotionHori  [Utils::extract_bits(this->_toggle_input[index], 4, 4 )];
    this->_send_input[index].mMotionY   = this->_input_data.mMotionVert  [Utils::extract_bits(this->_toggle_input[index], 4, 0 )];
    this->_send_input[index].mAttack    = Utils::extract_bits(this->_toggle_input[index], 4, 8 ); // edge input
    this->_send_input[index].mJump      = Utils::extract_bits(this->_toggle_input[index], 1, 12); // edge input
    this->_send_input[index].mShield    = Utils::extract_bits(this->_toggle_input[index], 1, 13);
    this->_send_input[index].mRun       = Utils::extract_bits(this->_toggle_input[index], 1, 14);
    return;
}
//----------------------------------------------------------------
auto InputManager::_update_internal_from_send(PlayerIndex index) -> void
{
    this->_internal_input[index].mMovementX = this->_send_input[index].mMovementX;
    this->_internal_input[index].mMovementY = this->_send_input[index].mMovementY;
    this->_internal_input[index].mMotionX   = this->_send_input[index].mMotionX;
    this->_internal_input[index].mMotionY   = this->_send_input[index].mMotionY;
    this->_internal_input[index].mAttack    = this->_send_input[index].mAttack;
    this->_internal_input[index].mJump      = this->_send_input[index].mJump;
    this->_internal_input[index].mShield    = this->_send_input[index].mShield;
    this->_internal_input[index].mRun       = this->_send_input[index].mRun;
    return;
}
//----------------------------------------------------------------
std::uint8_t InputManager::_get_input(std::uint8_t input, std::uint8_t index)
{
    std::uint8_t bit_value = Utils::extract_bits(this->_toggle_input[index], 1, input);
    // Utils::debug_printf("Bit value at (%d|%d): (%d)", index, input, bit_value);
    return bit_value;
}
//----------------------------------------------------------------
std::string InputManager::_get_debug_str(std::uint8_t index)
{
    std::string debug_str = std::bitset<16>(this->_get_toggle_input(index)).to_string();
    // Utils::debug_printf("Toggle input at (%d): (%s)", index, debug_str.c_str());
    return debug_str;
}
//----------------------------------------------------------------
void InputManager::_to_json(glz::generic& json_config) {
    for (int i = 0; i < e_pn; i++){
        for (int j = 0; j < e_control__key_n; j++){
            InputDevKey input_dev_key = this->_key_map_control.get_safe_key(PlayerControl((PlayerIndex)i, (ControlEncoding)j));
            json_config[SAVE_JSON__KEY_MAP_CONTROL][std::to_string(i)][std::to_string(j)][SAVE_JSON__DEV_ID] = input_dev_key._dev_id;
            json_config[SAVE_JSON__KEY_MAP_CONTROL][std::to_string(i)][std::to_string(j)][SAVE_JSON__KEY_ID] = input_dev_key._key_id;
        }
    }
}
//----------------------------------------------------------------
void InputManager::_from_json(const glz::generic& json_config) {
    if (!json_config.contains(SAVE_JSON__KEY_MAP_CONTROL))
        {return;}
    for (int i = 0; i < e_pn; i++){
        for (int j = 0; j < e_control__key_n; j++){
            InputDevKey input_dev_key(
                json_config[SAVE_JSON__KEY_MAP_CONTROL][std::to_string(i)][std::to_string(j)][SAVE_JSON__DEV_ID].as<std::int32_t>(),
                json_config[SAVE_JSON__KEY_MAP_CONTROL][std::to_string(i)][std::to_string(j)][SAVE_JSON__KEY_ID].as<KeyID>());
            this->_key_map_control.insert(input_dev_key, PlayerControl((PlayerIndex)i, (ControlEncoding)j));
        }
    }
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
