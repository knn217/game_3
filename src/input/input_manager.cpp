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
bool InputManager::configInput(const DeviceID& dev_id, const KeyID& key_id)
{
    if (e_pn == this->mWaitPlayerControl.mPlayer || e_control__key_n == this->mWaitPlayerControl.mControl) // there is no player input waiting config
        {return false;}
    InputDevKey input_dev_key(dev_id, key_id);
    this->mKeyMapControl.erase_key(input_dev_key); // erase the old index
    this->mKeyMapControl.erase_value(this->mWaitPlayerControl); // erase the old input
    this->mKeyMapControl.insert(input_dev_key, this->mWaitPlayerControl); // assign the new input
    this->mWaitPlayerControl = PlayerControl(e_pn, e_control__key_n); // no longer waiting
    return true;
}
//----------------------------------------------------------------
void InputManager::physInputOn(const DeviceID& dev_id, const KeyID& key_id)
{
    this->toggleInputOn(dev_id, key_id);
    return;
}
//----------------------------------------------------------------
void InputManager::physInputOff(const DeviceID& dev_id, const KeyID& key_id)
{
    this->toggleInputOff(dev_id, key_id);
    return;
}
//----------------------------------------------------------------
void InputManager::toggleInputOn(const DeviceID& dev_id, const KeyID& key_id)
{
    InputDevKey input_dev_key(dev_id, key_id);
    if (!this->mKeyMapControl.has_key(input_dev_key))
        {return;}
    PlayerControl input_player = this->mKeyMapControl.get_value(input_dev_key);
    if (!this->mInputActive[input_player.mPlayer])
        {return;}
    this->mToggleInput[input_player.mPlayer] |= (1u << input_player.mControl);
    this->updateSendFromToggle(input_player.mPlayer);
    this->updateInternalFromSend(input_player.mPlayer);
    // this->updateSavedFromSend(input_player.mPlayer);
    return;
}
//----------------------------------------------------------------
void InputManager::toggleInputOff(const DeviceID& dev_id, const KeyID& key_id)
{
    InputDevKey input_dev_key(dev_id, key_id);
    if (!this->mKeyMapControl.has_key(input_dev_key))
        {return;}
    PlayerControl input_player = this->mKeyMapControl.get_value(input_dev_key);
    if (!this->mInputActive[input_player.mPlayer])
        {return;}
    this->mToggleInput[input_player.mPlayer] &= ~(1u << input_player.mControl);
    this->updateSendFromToggle(input_player.mPlayer);
    this->updateInternalFromSend(input_player.mPlayer);
    // this->updateSavedFromSend(input_player.mPlayer);
    return;
}
//----------------------------------------------------------------
auto InputManager::updateSendFromToggle(PlayerIndex index) -> void
{
    this->mSendInput[index].mMovementX = this->mInputData.mMovementHori[this->extractBits(this->mToggleInput[index], 2, 4 )];
    this->mSendInput[index].mMovementY = this->mInputData.mMovementVert[this->extractBits(this->mToggleInput[index], 2, 0 )];
    this->mSendInput[index].mMotionX   = this->mInputData.mMotionHori  [this->extractBits(this->mToggleInput[index], 4, 4 )];
    this->mSendInput[index].mMotionY   = this->mInputData.mMotionVert  [this->extractBits(this->mToggleInput[index], 4, 0 )];
    this->mSendInput[index].mAttack    = this->extractBits(this->mToggleInput[index], 4, 8 ); // edge input
    this->mSendInput[index].mJump      = this->extractBits(this->mToggleInput[index], 1, 12); // edge input
    this->mSendInput[index].mShield    = this->extractBits(this->mToggleInput[index], 1, 13);
    this->mSendInput[index].mRun       = this->extractBits(this->mToggleInput[index], 1, 14);
    return;
}
//----------------------------------------------------------------
auto InputManager::updateInternalFromSend(PlayerIndex index) -> void
{
    this->mInternalInput[index].mMovementX = this->mSendInput[index].mMovementX;
    this->mInternalInput[index].mMovementY = this->mSendInput[index].mMovementY;
    this->mInternalInput[index].mMotionX   = this->mSendInput[index].mMotionX;
    this->mInternalInput[index].mMotionY   = this->mSendInput[index].mMotionY;
    this->mInternalInput[index].mAttack    = this->mSendInput[index].mAttack;
    this->mInternalInput[index].mJump      = this->mSendInput[index].mJump;
    this->mInternalInput[index].mShield    = this->mSendInput[index].mShield;
    this->mInternalInput[index].mRun       = this->mSendInput[index].mRun;
    return;
}
//----------------------------------------------------------------
std::string InputManager::getDebugStr(PlayerIndex index)
{
    std::string debug_str = std::bitset< 16 >(this->getToggleInput(index)).to_string();
    return debug_str;
}
//----------------------------------------------------------------
void InputManager::to_json(glz::generic& json_config) {
    for (int i = 0; i < e_pn; i++){
        for (int j = 0; j < e_control__key_n; j++){
            InputDevKey input_dev_key = this->mKeyMapControl.get_safe_key(PlayerControl((PlayerIndex)i, (ControlEncoding)j));
            json_config[SAVE_JSON__KEY_MAP_CONTROL][std::to_string(i)][std::to_string(j)][SAVE_JSON__DEV_ID] = input_dev_key.mDevId;
            json_config[SAVE_JSON__KEY_MAP_CONTROL][std::to_string(i)][std::to_string(j)][SAVE_JSON__KEY_ID] = input_dev_key.mKeyId;
        }
    }
}
//----------------------------------------------------------------
void InputManager::from_json(const glz::generic& json_config) {
    if (!json_config.contains(SAVE_JSON__KEY_MAP_CONTROL))
        {return;}
    for (int i = 0; i < e_pn; i++){
        for (int j = 0; j < e_control__key_n; j++){
            InputDevKey input_dev_key(
                json_config[SAVE_JSON__KEY_MAP_CONTROL][std::to_string(i)][std::to_string(j)][SAVE_JSON__DEV_ID].as<std::int32_t>(),
                json_config[SAVE_JSON__KEY_MAP_CONTROL][std::to_string(i)][std::to_string(j)][SAVE_JSON__KEY_ID].as<KeyID>());
            this->mKeyMapControl.insert(input_dev_key, PlayerControl((PlayerIndex)i, (ControlEncoding)j));
        }
    }
}
//----------------------------------------------------------------
bool InputManager::saveConfig(std::string file_name)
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
    this->to_json(json_config);
    glz::basic_ostream_buffer<std::ofstream> output_buffer(output_file);
    auto error = glz::write<OptsInputJson{.prettify = true}>(json_config, output_buffer);
    if (error) {
        Utils::debug_printf("Error: Could not write JSON file: %s", file_name.c_str());
        // std::string descriptive_error = glz::format_error(error, output_buffer);
        // Utils::debug_printf("Error: %s", descriptive_error.c_str());
        return false;
    }
    return true;
}
//----------------------------------------------------------------
bool InputManager::loadConfig(std::string file_name)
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
    this->from_json(json_config);
    return true;
}
