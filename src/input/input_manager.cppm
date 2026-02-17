module;
// Dependencies
#include <glaze/json/generic.hpp>
#include <SDL3/SDL.h>

// C++ standard
#include <cstdint>
#include <string>
#include <algorithm>
#include <bit>
#include <set>

export module input.manager;

import input.data;
import singleton;
import bimap;

//-------------------------------------------------------------------------
// [1] Input layer: Physical devices and key presses, same for all games
using DeviceID = std::int32_t;
using KeyID = SDL_Scancode;
using InputToggle = std::uint16_t;
export struct InputDevKey{
    DeviceID    _dev_id{};
    KeyID       _key_id{};
};
// template<>
// struct glz::meta<InputDevKey> {
//     static constexpr auto value = object(
//         &InputDevKey::_dev_id,
//         &InputDevKey::_key_id
//     );
// };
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
// template<>
// struct glz::meta<PlayerControl> {
//     static constexpr auto value = object(
//         &PlayerControl::_player_id,
//         &PlayerControl::_control_id
//     );
// };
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

    void _toggle_wait_input(std::uint8_t const &player_id, std::uint8_t const &ctrl_id){ this->_wait_player_control = PlayerControl((PlayerIndex)player_id, (ControlEncoding)ctrl_id); }
    void _clear_wait_input(){ this->_wait_player_control = PlayerControl(e_pn, e_control__key_n); }
    void _activate_input(std::uint8_t const &player_id, bool const &active){ this->_input_active[player_id] = active; }
    bool _config_input(DeviceID const &dev_id, KeyID const &key_id);

    void _input_on(DeviceID const &dev_id, KeyID const &key_id);
    void _input_off(DeviceID const &dev_id, KeyID const &key_id);
    void _input_on_all(KeyID const &key_id);
    void _input_off_all(KeyID const &key_id);

    bool _save_config(std::string file_name);
    bool _load_config(std::string file_name);

    InputToggle _get_toggle_input(std::uint8_t const &player_id) { return (this->_toggle_input[player_id]); }
    InputAligned _get_internal_input(std::uint8_t const &player_id) { return (this->_internal_input[player_id]); }
    InputCompressed _get_send_input(std::uint8_t const &player_id) { return (this->_send_input[player_id]); }
    std::string _get_debug_str(std::uint8_t const &player_id);

    bool _input_2_ctrl(PlayerControl& ret, InputDevKey const &dev_key){ ret = this->_key_map_control.get_safe_value(dev_key); return this->_key_map_control.has_key(dev_key); }
    bool _input_2_ctrl(PlayerControl& ret, DeviceID const &dev_id, KeyID const &key_id){ return (this->_input_2_ctrl(ret, InputDevKey(dev_id, key_id))); }
    bool _ctrl_2_input(InputDevKey& ret, PlayerControl const &play_ctrl){ ret = this->_key_map_control.get_safe_key(play_ctrl); return this->_key_map_control.has_value(play_ctrl); }
    bool _ctrl_2_input(InputDevKey& ret, std::uint8_t const &player_id, std::uint8_t const &ctrl_id){ return (this->_ctrl_2_input(ret, PlayerControl((PlayerIndex)player_id, (ControlEncoding)ctrl_id))); }

    std::uint8_t _get_input(std::uint8_t const &player_id, std::uint8_t const &ctrl_id);
    std::set<KeyID> _get_overlapped_keys() { return this->_overlapped_keys; }
private:
    // const std::endian mEndian{ std::endian::native };
    InputData _input_data{};
    bool _input_active[e_pn]{ true, true }; // Only the 1st 2 players are active on init
    InputToggle _toggle_input[e_pn]{ 0 }; // this class represent each button press as 1 bit, good for toggling by window DeviceID but has no context.
    InputAligned _internal_input[e_pn]{}; // this class is byte aligned, better for internal bit operations to find the context.
    InputCompressed _send_input[e_pn]{}; // this class is only 2 bytes but carry the same context as InputAligned, better for sending than toggle input since we can skip finding context on the other end 
    // operation chart:
    // (window toggle input) -> (find context) -> (compress) -> (send over connection) -> (DeviceID context on other end)

    PlayerControl _wait_player_control{ PlayerControl(e_pn, e_control__key_n) };
    KeyMapControl _key_map_control{ KeyMapControl() };
    // Currently there is a bug where overlapped keys eat key-release events
    // Track overlapped keys, to check the global state of these keys every frame
    std::set<KeyID> _overlapped_keys{};
    std::set<DeviceID> _registered_devices{};

    void _refresh_overlapped_keys_from_map(); // Refresh the overlapped keys based on _key_map_control

    void _update_send_from_toggle(std::uint8_t const &player_id);
    void _update_internal_from_send(std::uint8_t const &player_id);

    void _to_json(glz::generic &json_config);
    void _from_json(glz::generic const &json_config);

};
