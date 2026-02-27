module;
// Dependencies
#include <steam/steamnetworkingsockets.h>

// C++ standard
#include <cstdint>
#include <string>
#include <map>

export module network;

import singleton;
import event.gui;

export class Network :
    public Singleton<Network>
{
public:
    Network(){ this->_init(); }
    ~Network(){ this->_deinit(); }
    void _disconnect() { this->_connected = false; this->_hosting = false; }
protected:
    void _init();
    void _deinit();
    void _connect_events();
    void _disconnect_events();

    void _network(Event::Button const &_button_event);

    static void _init_SDCS();
    static void _deinit_SDCS();

    static void DebugOutput( ESteamNetworkingSocketsDebugOutputType eType, const char *pszMsg );
    void _host( std::uint16_t nPort );
    void _join(const SteamNetworkingIPAddr &_server_addr);
    void _loop();
    void _close();
    void _add_connection(HSteamNetConnection const &_new_conn);
    void _del_connection(HSteamNetConnection const &_del_conn);
    void _send_to_one( HSteamNetConnection conn, const char *str );
    void _send_to_one( HSteamNetConnection conn, std::string str ) { this->_send_to_one(conn, str.c_str()); }
    void _send_to_all( const char *str, HSteamNetConnection except = k_HSteamNetConnection_Invalid );
    void _send_to_all( std::string str, HSteamNetConnection except = k_HSteamNetConnection_Invalid ) { this->_send_to_all(str.c_str(), except); }
    void _poll_recieved_msg();
    void _set_nick( HSteamNetConnection hConn, const char *nick );
    void _server_callback( SteamNetConnectionStatusChangedCallback_t *_callback_info );
    void _client_callback( SteamNetConnectionStatusChangedCallback_t *_callback_info );
    void _common_callback( SteamNetConnectionStatusChangedCallback_t *_callback_info );
    static void _static_svr_callback( SteamNetConnectionStatusChangedCallback_t *_callback_info );
    static void _static_cli_callback( SteamNetConnectionStatusChangedCallback_t *_callback_info );
    static void _static_cmn_callback( SteamNetConnectionStatusChangedCallback_t *_callback_info );
    void _poll_conn_changes();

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
};