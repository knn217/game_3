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
    void _disconnect() {this->_connected = false; }
protected:
    void _init();
    void _deinit();
    void _connect_events();
    void _disconnect_events();

    void _network(Event::Button const &_button_event);

    static void InitSteamDatagramConnectionSockets();
    static void ShutdownSteamDatagramConnectionSockets();

    static void DebugOutput( ESteamNetworkingSocketsDebugOutputType eType, const char *pszMsg );
    inline static SteamNetworkingMicroseconds g_logTimeZero{};
    struct Client_t {
        std::string m_sNick;
    };
    std::map< HSteamNetConnection, Client_t > m_mapClients{};
    HSteamListenSocket m_hListenSock{}; // This is for accepting new connections
    HSteamNetPollGroup m_hPollGroup{}; // This is for group of connections
    ISteamNetworkingSockets *m_pInterface = nullptr;
    inline static Network *s_pCallbackInstance = nullptr;
    bool _connected = false;
    bool _hosting = false;

    void _host( std::uint16_t nPort );
    void _connect(const SteamNetworkingIPAddr &_server_addr);
    void SendStringToOne( HSteamNetConnection conn, const char *str );
    void SendStringToAll( const char *str, HSteamNetConnection except = k_HSteamNetConnection_Invalid );
    void PollIncomingMessages();
    // void PollLocalUserInput();
    void SetClientNick( HSteamNetConnection hConn, const char *nick );
    void OnServerChanged( SteamNetConnectionStatusChangedCallback_t *pInfo );
    static void ServerCallback( SteamNetConnectionStatusChangedCallback_t *pInfo );
    void OnClientChanged( SteamNetConnectionStatusChangedCallback_t *pInfo );
    static void ClientCallback( SteamNetConnectionStatusChangedCallback_t *pInfo );
    void PollConnectionStateChanges();

};