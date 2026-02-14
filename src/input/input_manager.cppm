module;
// Local headers
#include "bidirectional_map.hpp"

// Dependencies
#include <glaze/json/generic.hpp>
#include <SDL3/SDL.h>

// C++ standard
#include <cstdint>
#include <string>
#include <algorithm>
#include <bit>

export module input.manager;

import input.data;
import singleton;

//-------------------------------------------------------------------------
// [1] Input layer: Physical devices and key presses, same for all games
using DeviceID = std::int32_t;
using KeyID = SDL_Keycode;
using InputToggle = std::uint16_t;
export struct InputDevKey{
    DeviceID    mDevId{};
    KeyID       mKeyId{};
};
inline bool operator==(InputDevKey const &_x, InputDevKey const &_y){ return _x.mDevId == _y.mDevId && _x.mKeyId == _y.mKeyId; }
inline bool operator< (InputDevKey const &_x, InputDevKey const &_y){ return _x.mDevId < _y.mDevId || (!(_y.mDevId < _x.mDevId) && _x.mKeyId < _y.mKeyId); }
inline bool operator> (InputDevKey const &_x, InputDevKey const &_y){ return _y < _x; }
//-------------------------------------------------------------------------
// [2] Control layer: Define an input as a control concept,
// depends on each game's definition
export struct PlayerControl{
    PlayerIndex     mPlayer{};
    ControlEncoding mControl{};
};
inline bool operator==(PlayerControl const &_x, PlayerControl const &_y){ return _x.mPlayer == _y.mPlayer && _x.mControl == _y.mControl; }
inline bool operator< (PlayerControl const &_x, PlayerControl const &_y){ return _x.mPlayer < _y.mPlayer || (!(_y.mPlayer < _x.mPlayer) && _x.mControl < _y.mControl); }
inline bool operator> (PlayerControl const &_x, PlayerControl const &_y){ return _y < _x; }
//-------------------------------------------------------------------------
// Bidirectional mapping between layer [1] and [2]
using KeyMapControl = BiMap<InputDevKey, PlayerControl>;
//-------------------------------------------------------------------------

export class InputManager : public Singleton<InputManager>
{
public:
    InputManager(){}
    ~InputManager(){}

    PlayerControl getWaitInput(){ return (this->mWaitPlayerControl); }

    void toggleWaitInput(PlayerIndex player_idx, ControlEncoding ctrl){ this->mWaitPlayerControl = PlayerControl(player_idx, ctrl); }
    void toggleWaitInput(std::uint8_t player_idx, std::uint8_t ctrl){ this->mWaitPlayerControl = PlayerControl((PlayerIndex)player_idx, (ControlEncoding)ctrl); }
    void clearWaitInput(){ this->mWaitPlayerControl = PlayerControl(e_pn, e_control__key_n); }
    void setInputActive(std::uint8_t index, bool value){ this->mInputActive[index] = value; }
    bool configInput(const DeviceID& dev_id, const KeyID& key_id);

    void physInputOn(const DeviceID& dev_id, const KeyID& key_id);
    void physInputOff(const DeviceID& dev_id, const KeyID& key_id);

    bool saveConfig(std::string file_name);
    bool loadConfig(std::string file_name);

    InputToggle getToggleInput(std::uint8_t index) { return (this->mToggleInput[index]); }
    InputAligned getInternalInput(std::uint8_t index) { return (this->mInternalInput[index]); }
    InputCompressed getSendInput(std::uint8_t index) { return (this->mSendInput[index]); }
    std::string getDebugStr(PlayerIndex index);

    bool Input2Ctrl(PlayerControl& ret, InputDevKey input){ ret = this->mKeyMapControl.get_safe_value(input); return this->mKeyMapControl.has_key(input); }
    bool Input2Ctrl(PlayerControl& ret, DeviceID dev_id, KeyID key_id){ return (this->Input2Ctrl(ret, InputDevKey(dev_id, key_id))); }
    bool Ctrl2Input(InputDevKey& ret, PlayerControl play){ ret = this->mKeyMapControl.get_safe_key(play); return this->mKeyMapControl.has_value(play); }
    bool Ctrl2Input(InputDevKey& ret, std::uint8_t index, std::uint8_t ctrl){ return (this->Ctrl2Input(ret, PlayerControl((PlayerIndex)index, (ControlEncoding)ctrl))); }

    std::uint8_t getInput(std::uint8_t input, std::uint8_t index){ return this->extractBits(this->mToggleInput[index], 1, input); }
private:
    // const std::endian mEndian{ std::endian::native };
    InputData mInputData{};
    bool mInputActive[e_pn]{ false };
    InputToggle mToggleInput[e_pn]{ 0 }; // this class represent each button press as 1 bit, good for toggling by window DeviceID but has no context.
    InputAligned mInternalInput[e_pn]{}; // this class is byte aligned, better for internal bit operations to find the context.
    InputCompressed mSendInput[e_pn]{}; // this class is only 2 bytes but carry the same context as InputAligned, better for sending than toggle input since we can skip finding context on the other end 
    // operation chart:
    // (window toggle input) -> (find context) -> (compress) -> (send over connection) -> (DeviceID context on other end)

    PlayerControl mWaitPlayerControl{ PlayerControl(e_pn, e_control__key_n) };
    KeyMapControl mKeyMapControl{ KeyMapControl() };

    void updateSendFromToggle(PlayerIndex index);
    void updateInternalFromSend(PlayerIndex index);
    void toggleInputOn(const DeviceID& dev_id, const KeyID& key_id);
    void toggleInputOff(const DeviceID& dev_id, const KeyID& key_id);

    inline std::uint8_t extractBits(std::uint16_t number, std::uint8_t size, std::uint8_t pos){ return (((1 << size) - 1) & (number >> pos)); }

    void to_json(glz::generic& json_config);
    void from_json(const glz::generic& json_config);

};
