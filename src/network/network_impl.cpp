module;
// Dependencies
#include <steam/steamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>
#ifndef STEAMNETWORKINGSOCKETS_OPENSOURCE
#include <steam/steam_api.h>
#endif

// C++ standard
#include <assert.h>
#include <thread>
#include <format>
#include <map>

module network;

import language;
import utils;
import event.manager;
import event.gui;
import thread.pool;
import BS.thread_pool;

void Network::_connect_events()
{
    EventManager::_get_singleton().sink<Event::Button>().connect<&Network::_network>(*this);
}

void Network::_disconnect_events()
{
    EventManager::_get_singleton().sink<Event::Button>().disconnect<&Network::_network>(*this);
}

void Network::_init()
{
    Network::_init_SDCS();

    // Select instance to use.  For now we'll always use the default.
    // But we could use SteamGameServerNetworkingSockets() on Steam.
    this->_interface_SNS = SteamNetworkingSockets();
    if (!_interface_SNS) {
        Utils::debug_printf( "[Network] Failed to create interface, forgot to call GameNetworkingSockets_Init");
        return;
    }

    this->_poll_group = this->_interface_SNS->CreatePollGroup();
    if ( k_HSteamNetPollGroup_Invalid == this->_poll_group ) {
        Utils::debug_printf( "[Network] Failed to create poll group");
        return;
    }

    this->_connect_events();
}

void Network::_deinit()
{
    this->_disconnect_events();

    if (k_HSteamNetPollGroup_Invalid != this->_poll_group) {
        this->_interface_SNS->DestroyPollGroup( this->_poll_group );
        this->_poll_group = k_HSteamNetPollGroup_Invalid;
    }
    Network::_deinit_SDCS();
}

void Network::_network(Event::Button const &_button_event)
{
    if (!_button_event._subscriber_ids.contains(Utils::get_type_id<Network>())) {
        Utils::debug_printf("[Network] Event's subscriber ID not found in this event, ignoring");
        return;
    }
    if (e_ntry__gui_host == _button_event._language_id) {
        Utils::debug_printf("[Network] Server triggered");
        int priority = 123;
        ThreadPool::_get_singleton().detach_task([this]{this->_host(1234);}, priority);
    } else if (e_ntry__gui_join == _button_event._language_id) {
        Utils::debug_printf("[Network] Client triggered");
        int priority = 123;
        SteamNetworkingIPAddr addrServer;
        addrServer.ParseString("127.0.0.1:1234");
        ThreadPool::_get_singleton().detach_task([this, addrServer]{this->_join(addrServer);}, priority);
    } else if (e_ntry__gui_disconnect == _button_event._language_id) {
        this->_disconnect();
    }
}

void Network::DebugOutput( ESteamNetworkingSocketsDebugOutputType eType, const char *pszMsg )
{
    SteamNetworkingMicroseconds time = SteamNetworkingUtils()->GetLocalTimestamp() - Network::_log_time;
    Utils::debug_printf( "[DebugOutput] %10.6f %s", time*1e-6, pszMsg );
    fflush(stdout); // print buffer immediately
    if ( eType == k_ESteamNetworkingSocketsDebugOutputType_Bug )
    {
        fflush(stdout);
        fflush(stderr);
        // NukeProcess(1);
    }
}

void Network::_init_SDCS()
{
    #ifdef STEAMNETWORKINGSOCKETS_OPENSOURCE
        SteamDatagramErrMsg errMsg;
        if ( !GameNetworkingSockets_Init( nullptr, errMsg ) )
            Utils::debug_printf( "GameNetworkingSockets_Init failed.  %s", errMsg );
    #else
        SteamDatagram_SetAppID( 570 ); // Just set something, doesn't matter what
        SteamDatagram_SetUniverse( false, k_EUniverseDev );

        SteamDatagramErrMsg errMsg;
        if ( !SteamDatagramClient_Init( errMsg ) )
            Utils::debug_printf( "SteamDatagramClient_Init failed.  %s", errMsg );

        // Disable authentication when running with Steam, for this
        // example, since we're not a real app.
        //
        // Authentication is disabled automatically in the open-source
        // version since we don't have a trusted third party to issue
        // certs.
        SteamNetworkingUtils()->SetGlobalConfigValueInt32( k_ESteamNetworkingConfig_IP_AllowWithoutAuth, 1 );
    #endif

    Network::_log_time = SteamNetworkingUtils()->GetLocalTimestamp();

    SteamNetworkingUtils()->SetDebugOutputFunction( k_ESteamNetworkingSocketsDebugOutputType_Msg, Network::DebugOutput );
}

void Network::_deinit_SDCS()
{
    // Give connections time to finish up.  This is an application layer protocol
    // here, it's not TCP.  Note that if you have an application and you need to be
    // more sure about cleanup, you won't be able to do this.  You will need to send
    // a message and then either wait for the peer to close the connection, or
    // you can pool the connection to see if any reliable data is pending.
    std::this_thread::sleep_for( std::chrono::milliseconds( 500 ) );

    #ifdef STEAMNETWORKINGSOCKETS_OPENSOURCE
        GameNetworkingSockets_Kill();
    #else
        SteamDatagramClient_Kill();
    #endif
}

// ==========================================================================================

void Network::_host( uint16 nPort )
{
    if (this->_connected) {
        if (this->_hosting) {
            Utils::debug_printf( "[Network] Already hosting as server");
            return;
        }
        Utils::debug_printf( "[Network] Already connected as client");
        return;
    }
    Utils::debug_printf( "[Network] Starting to host");
    // Create an address for listening
    SteamNetworkingIPAddr serverLocalAddr;
    serverLocalAddr.Clear();
    serverLocalAddr.m_port = nPort;
    // Create a socket with callback from the address
    SteamNetworkingConfigValue_t opt;
    opt.SetPtr( k_ESteamNetworkingConfig_Callback_ConnectionStatusChanged, (void*)Network::_static_cmn_callback );
    this->_listen_socket = this->_interface_SNS->CreateListenSocketIP( serverLocalAddr, 1, &opt );
    char szAddr[ SteamNetworkingIPAddr::k_cchMaxString ];
    serverLocalAddr.ToString( szAddr, sizeof(szAddr), true );
    if ( k_HSteamListenSocket_Invalid == this->_listen_socket ) {
        Utils::debug_printf( "[Network] Failed to listen on %s", szAddr );
        return;
    }
    Utils::debug_printf( "[Network] Server listening on %s", szAddr );
    this->_add_chat("This machine is hosting as server");
    this->_hosting = true;
    this->_connected = true;
    this->_loop();
}
void Network::_join(const SteamNetworkingIPAddr &_server_addr)
{
    if (this->_connected) {
        if (this->_hosting) {
            Utils::debug_printf( "[Network] Already hosting as server");
            return;
        }
        Utils::debug_printf( "[Network] Already joined as client");
        return;
    }
    // Start connecting
    char szAddr[ SteamNetworkingIPAddr::k_cchMaxString ];
    _server_addr.ToString( szAddr, sizeof(szAddr), true );
    Utils::debug_printf( "[Network] Connecting to chat server at %s", szAddr );
    SteamNetworkingConfigValue_t opt;
    opt.SetPtr( k_ESteamNetworkingConfig_Callback_ConnectionStatusChanged, (void*)Network::_static_cmn_callback );
    HSteamNetConnection m_hConnection = this->_interface_SNS->ConnectByIPAddress( _server_addr, 1, &opt );
    if ( k_HSteamNetConnection_Invalid == m_hConnection ) {
        Utils::debug_printf( "[Network] Failed to create connection" );
        return;
    }
    // This must be a new connection
    assert( this->_connections.find( m_hConnection ) == this->_connections.end() );
    // Add them to the client list, using std::map wacky syntax
    this->_connections[ m_hConnection ];
    this->_set_nick( m_hConnection, "SERVER" );
    // Assign the poll group
    if ( !this->_interface_SNS->SetConnectionPollGroup( m_hConnection, this->_poll_group ) )
    {
        this->_interface_SNS->CloseConnection( m_hConnection, 0, nullptr, false );
        Utils::debug_printf( "[Network] Failed to set poll group?" );
        return;
    }
    this->_add_chat(std::format("This machine is joining as client, at server: {}", szAddr));
    this->_connected = true;
    this->_loop();
}
void Network::_loop()
{
    while ( this->_connected )
    {
        this->_poll_recieved_msg();
        this->_poll_conn_changes();
        std::this_thread::sleep_for( std::chrono::milliseconds( 10 ) );
    }
    this->_close();
}
void Network::_close()
{
    // Close all the connections
    Utils::debug_printf( "[Network] Closing connections..." );
    for ( auto it: this->_connections )
    {
        // Send them one more goodbye message.  Note that we also have the
        // connection close reason as a place to send final data.  However,
        // that's usually best left for more diagnostic/debug text not actual
        // protocol strings.
        if (this->_hosting) { this->_send_to_one( it.first, "Server is shutting down.  Goodbye." ); }
        else { this->_send_to_one( it.first, "Disconnecting.  Goodbye." ); }
        // Close the connection.  We use "linger mode" to ask SteamNetworkingSockets
        // to flush this out and close gracefully.
        // This also remove the connection from poll group
        std::this_thread::sleep_for( std::chrono::milliseconds( 1000 ) ); // 1 second sleep to ensure the message reaches
        this->_interface_SNS->CloseConnection( it.first, 0, "Server Shutdown", true );
    }
    this->_connections.clear();
    if (k_HSteamListenSocket_Invalid != this->_listen_socket) {
        this->_interface_SNS->CloseListenSocket( this->_listen_socket );
        this->_listen_socket = k_HSteamListenSocket_Invalid;
    }
    this->_disconnect();
    this->_hosting = false;
    Utils::debug_printf( "[Network] All connections closed");
}
void Network::_send_to_one( HSteamNetConnection conn, const char *str )
{
    std::string nick{"NONE"};
    if (this->_connections.contains(conn)) {
        nick = this->_connections[conn]._nick;
    }
    Utils::debug_printf( "[Network] Sending to (%d) (%s): (%s)", conn, nick.c_str(), str);
    this->_interface_SNS->SendMessageToConnection( conn, str, (uint32)strlen(str), k_nSteamNetworkingSend_Reliable, nullptr );
}
void Network::_send_to_all( const char *str, HSteamNetConnection except )
{
    std::string nick{"NONE"};
    if (this->_connections.contains(except)) {
        nick = this->_connections[except]._nick;
    }
    Utils::debug_printf( "[Network] Sending to all except (%s): (%s)", nick.c_str(), str);
    for ( auto &c: this->_connections )
    {
        if ( c.first != except )
            this->_send_to_one( c.first, str );
    }
}
void Network::_poll_recieved_msg()
{
    char temp[ 1024 ];
    while ( this->_connected )
    {
        ISteamNetworkingMessage *pIncomingMsg = nullptr;
        int numMsgs = this->_interface_SNS->ReceiveMessagesOnPollGroup( this->_poll_group, &pIncomingMsg, 1 );
        if ( numMsgs == 0 )
            break;
        if ( numMsgs < 0 )
            Utils::debug_printf( "[Network] Error checking for messages" );
        assert( numMsgs == 1 && pIncomingMsg );
        auto itClient = this->_connections.find( pIncomingMsg->m_conn );
        assert( itClient != this->_connections.end() );
        // '\0'-terminate it to make it easier to parse
        std::string sCmd;
        sCmd.assign( (const char *)pIncomingMsg->m_pData, pIncomingMsg->m_cbSize );
        // We don't need this anymore.
        pIncomingMsg->Release();
        std::string chat_msg = std::format("{}: {}", itClient->second._nick, sCmd);
        this->_add_chat(chat_msg);
        // Host have to dispatch to everybody else
        if (this->_hosting) {
            _send_to_all( chat_msg, itClient->first );
        }
    }
}
void Network::_add_chat(std::string const &_chat_msg)
{
    // Remove everything after finding a null byte
    std::string chat_clean(_chat_msg.c_str());
    // Push the chat message into deque
    Utils::debug_printf( "[Network] Adding new message to chat: (%s)", chat_clean.c_str());
    this->_queue_chat.push_back(std::move(chat_clean));
    if (this->_chat_max_history < this->_queue_chat.size()) {
        Utils::debug_printf( "[Network] Exceeded number of max messages (%d), poping front", this->_chat_max_history);
        this->_queue_chat.pop_front();
    }
}
std::string Network::_get_chat()
{
    if (!this->_connected) { return "NOT CONNECTED"; }
    std::string combined_chat = "";
    for (auto const &_msg : this->_queue_chat) {
        combined_chat += _msg + "\n";
    }
    return combined_chat;
}
void Network::_set_nick( HSteamNetConnection hConn, const char *nick )
{
    // Remember their nick
    this->_connections[hConn]._nick = nick;
    // Set the connection name, too, which is useful for debugging
    this->_interface_SNS->SetConnectionName( hConn, nick );
}
void Network::_static_cmn_callback( SteamNetConnectionStatusChangedCallback_t *_callback_info )
{
    Network::_callback_instance->_common_callback( _callback_info );
}
void Network::_poll_conn_changes()
{
    Network::_callback_instance = this;
    this->_interface_SNS->RunCallbacks();
}

void Network::_common_callback(SteamNetConnectionStatusChangedCallback_t* info)
{
    HSteamNetConnection conn = info->m_hConn;
    auto state = info->m_info.m_eState;

    bool isServerSide =
        (info->m_info.m_hListenSocket != k_HSteamListenSocket_Invalid) &&
        (info->m_info.m_hListenSocket == this->_listen_socket);

    switch (state)
    {
        case k_ESteamNetworkingConnectionState_Connecting:
        {
            // Connecting means client trying to connect to server -> Only server perform action (accept)
            if (isServerSide)
            {
                // ================= SERVER =================
                // Incoming connection request, accept (validate if more advanced)
                if (_interface_SNS->AcceptConnection(conn) != k_EResultOK)
                {
                    _interface_SNS->CloseConnection(conn, 0, nullptr, false);
                    break;
                }
            }
            else
            {
                // ================= CLIENT =================
                // Wait until server accept connection
            }
        } break;
        case k_ESteamNetworkingConnectionState_Connected:
        {
            this->_add_connection(conn);
        } break;
        case k_ESteamNetworkingConnectionState_ClosedByPeer:
        case k_ESteamNetworkingConnectionState_ProblemDetectedLocally:
        {
            this->_del_connection(conn);
        } break;

        default:
            break;
    }
}

void Network::_add_connection(HSteamNetConnection const &_new_conn)
{
    if (this->_connections.contains(_new_conn)) {
        Utils::debug_printf( "Connection (%d) already existed as (%s)", _new_conn, _connections[_new_conn]._nick.c_str());
        return;
    }
    if (!this->_interface_SNS->SetConnectionPollGroup(_new_conn, this->_poll_group)) {
        Utils::debug_printf( "[Network] Failed to set poll group?" );
        return;
    }
    std::string nick = std::format("BraveWarrior{}", 10000 + ( rand() % 100000 ));
    this->_connections[_new_conn]; // add to map
    this->_connections[_new_conn]._nick = nick;
    if (!this->_hosting) { return; }
    // Below here are host only logic
    std::string noti = std::format("Another client has joined, with nick: '{}', current room size: {}", nick, (int)_connections.size());
    this->_add_chat(noti);
    this->_send_to_all(noti);
    this->_send_to_one(_new_conn, std::format("Welcome to Chat Room, your nick is: '{}'", nick)); 
    this->_send_to_one(_new_conn, std::format("Here are the current {} client(s):", this->_connections.size())); 
    for (auto const &_old_conn: this->_connections)
        this->_send_to_one(_new_conn, _old_conn.second._nick.c_str() ); 
}

void Network::_del_connection(HSteamNetConnection const &_del_conn)
{
    if (!this->_connections.contains(_del_conn)) {
        Utils::debug_printf( "Connection (%d) not found to delete", _del_conn);
    } else {
        std::string nick = this->_connections[_del_conn]._nick;
        this->_send_to_all(std::format("A client has disconnected: '{}'", nick));
    }
    this->_interface_SNS->CloseConnection(_del_conn, 0, nullptr, false);
    this->_connections.erase(_del_conn);
}