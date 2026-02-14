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
    DeviceID    _dev_id{};
    KeyID       _key_id{};
};
inline bool operator==(InputDevKey const &_x, InputDevKey const &_y){ return _x._dev_id == _y._dev_id && _x._key_id == _y._key_id; }
inline bool operator< (InputDevKey const &_x, InputDevKey const &_y){ return _x._dev_id < _y._dev_id || (!(_y._dev_id < _x._dev_id) && _x._key_id < _y._key_id); }
inline bool operator> (InputDevKey const &_x, InputDevKey const &_y){ return _y < _x; }
//-------------------------------------------------------------------------
// [2] Control layer: Define an input as a control concept,
// depends on each game's definition
export struct PlayerControl{
    PlayerIndex     _player_id{};
    ControlEncoding _control_id{};
};
inline bool operator==(PlayerControl const &_x, PlayerControl const &_y){ return _x._player_id == _y._player_id && _x._control_id == _y._control_id; }
inline bool operator< (PlayerControl const &_x, PlayerControl const &_y){ return _x._player_id < _y._player_id || (!(_y._player_id < _x._player_id) && _x._control_id < _y._control_id); }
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

    PlayerControl _get_wait_input(){ return (this->_wait_player_control); }

    void _toggle_wait_input(PlayerIndex player_idx, ControlEncoding ctrl){ this->_wait_player_control = PlayerControl(player_idx, ctrl); }
    void _toggle_wait_input(std::uint8_t player_idx, std::uint8_t ctrl){ this->_wait_player_control = PlayerControl((PlayerIndex)player_idx, (ControlEncoding)ctrl); }
    void _clear_wait_input(){ this->_wait_player_control = PlayerControl(e_pn, e_control__key_n); }
    void _activate_input(std::uint8_t index, bool value){ this->_input_active[index] = value; }
    bool _config_input(const DeviceID& dev_id, const KeyID& key_id);

    void _input_on(const DeviceID& dev_id, const KeyID& key_id);
    void _input_off(const DeviceID& dev_id, const KeyID& key_id);

    bool _save_config(std::string file_name);
    bool _load_config(std::string file_name);

    InputToggle _get_toggle_input(std::uint8_t index) { return (this->_toggle_input[index]); }
    InputAligned _get_internal_input(std::uint8_t index) { return (this->_internal_input[index]); }
    InputCompressed _get_send_input(std::uint8_t index) { return (this->_send_input[index]); }
    std::string _get_debug_str(PlayerIndex index);

    bool _input_2_ctrl(PlayerControl& ret, InputDevKey input){ ret = this->_key_map_control.get_safe_value(input); return this->_key_map_control.has_key(input); }
    bool _input_2_ctrl(PlayerControl& ret, DeviceID dev_id, KeyID key_id){ return (this->_input_2_ctrl(ret, InputDevKey(dev_id, key_id))); }
    bool _ctrl_2_input(InputDevKey& ret, PlayerControl play){ ret = this->_key_map_control.get_safe_key(play); return this->_key_map_control.has_value(play); }
    bool _ctrl_2_input(InputDevKey& ret, std::uint8_t index, std::uint8_t ctrl){ return (this->_ctrl_2_input(ret, PlayerControl((PlayerIndex)index, (ControlEncoding)ctrl))); }

    std::uint8_t getInput(std::uint8_t input, std::uint8_t index){ return this->_extract_bits(this->_toggle_input[index], 1, input); }
private:
    // const std::endian mEndian{ std::endian::native };
    InputData _input_data{};
    bool _input_active[e_pn]{ false };
    InputToggle _toggle_input[e_pn]{ 0 }; // this class represent each button press as 1 bit, good for toggling by window DeviceID but has no context.
    InputAligned _internal_input[e_pn]{}; // this class is byte aligned, better for internal bit operations to find the context.
    InputCompressed _send_input[e_pn]{}; // this class is only 2 bytes but carry the same context as InputAligned, better for sending than toggle input since we can skip finding context on the other end 
    // operation chart:
    // (window toggle input) -> (find context) -> (compress) -> (send over connection) -> (DeviceID context on other end)

    PlayerControl _wait_player_control{ PlayerControl(e_pn, e_control__key_n) };
    KeyMapControl _key_map_control{ KeyMapControl() };

    void _update_send_from_toggle(PlayerIndex index);
    void _update_internal_from_send(PlayerIndex index);

    inline std::uint8_t _extract_bits(std::uint16_t number, std::uint8_t size, std::uint8_t pos){ return (((1 << size) - 1) & (number >> pos)); }

    void _to_json(glz::generic& json_config);
    void _from_json(const glz::generic& json_config);

};
