module;
// Dependencies
#include <steam/steamnetworkingsockets.h>

// C++ standard
#include <cstdint>
#include <string>
#include <map>
#include <deque>

export module network;

import singleton;
import event.gui;

export class Network :
    public Singleton<Network>
{
public:
    Network(){ this->_init(); }
    ~Network(){ this->_deinit(); }
    void _disconnect() { this->_connected = false; }
    std::string _get_chat();
    std::string _get_port_number() { return this->_port_number; }
    std::string _get_server_addr() { return this->_server_addr; }
protected:
    void _init();
    void _deinit();
    void _connect_events();
    void _disconnect_events();

    void _button(Event::Button const &_button_event);
    void _txt_input(Event::TextInput const &_txt_input_event);
    void _txt_input_multi(Event::TextInputMulti const &_txt_input_multi_event);

    static void _init_SDCS();
    static void _deinit_SDCS();

    static void _debug_output(ESteamNetworkingSocketsDebugOutputType _output_type, const char *_psz_msg);
    void _host();
    void _join();
    void _loop();
    void _close();
    void _add_connection(HSteamNetConnection const &_new_conn);
    void _del_connection(HSteamNetConnection const &_del_conn);
    void _send_to_one(HSteamNetConnection const &_send_conn, std::string const &_send_msg);
    void _send_to_all(std::string const &_send_msg, HSteamNetConnection const &_excluded_conn = k_HSteamNetConnection_Invalid);
    void _poll_recieved_msg();
    void _set_nick(HSteamNetConnection const &_set_conn, std::string const &_nickname);
    void _common_callback(SteamNetConnectionStatusChangedCallback_t *_callback_info);
    static void _static_cmn_callback(SteamNetConnectionStatusChangedCallback_t *_callback_info);
    void _poll_conn_changes();
    void _add_chat(std::string const &_chat_msg);

    inline static SteamNetworkingMicroseconds _log_time{};
    struct Client_t {
        std::string _nick;
    };
    std::map< HSteamNetConnection, Client_t > _connections{};
    HSteamListenSocket _listen_socket = k_HSteamListenSocket_Invalid; // This is for accepting new connections
    HSteamNetPollGroup _poll_group = k_HSteamNetPollGroup_Invalid; // This is for group of connections
    ISteamNetworkingSockets *_interface_SNS = nullptr;
    inline static Network *_callback_instance = nullptr;
    bool _connected = false;
    bool _hosting = false;
    std::string _port_number = "1234";
    std::string _server_addr = "127.0.0.1:1234";
    std::string _error_msg = "";

    std::deque<std::string> _queue_chat{}; // Use circle queue with size 256
    std::size_t _chat_max_history = 256;
};