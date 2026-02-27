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
    if (Utils::get_type_id<Network>() != _button_event._subscriber_id) {
        Utils::debug_printf("[Network] Event's subscriber ID doesn't match, ignoring (%d)", _button_event._subscriber_id);
        return;
    }
    if (e_ntry__gui_host == _button_event._language_id) {
        Utils::debug_printf("[Network] Server triggered");
        int priority = 123;
        ThreadPool::_get_singleton().detach_task([this]{this->_host(1234);}, priority);
    } else if (e_ntry__gui_connect == _button_event._language_id) {
        Utils::debug_printf("[Network] Client triggered");
        int priority = 123;
        SteamNetworkingIPAddr addrServer;
        addrServer.ParseString("127.0.0.1:1234");
        ThreadPool::_get_singleton().detach_task([this, addrServer]{this->_join(addrServer);}, priority);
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
        this->_send_to_one( it.first, "Server is shutting down.  Goodbye." );
        // Close the connection.  We use "linger mode" to ask SteamNetworkingSockets
        // to flush this out and close gracefully.
        // This also remove the connection from poll group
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
    Utils::debug_printf( "[Network] Sending to (%d) (%s)", conn, nick.c_str());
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
        const char *cmd = sCmd.c_str();
        // We don't need this anymore.
        pIncomingMsg->Release();
        sprintf( temp, "%s: %s", itClient->second._nick.c_str(), cmd );
        printf( "==>> %s\n", temp );
        // Host have to dispatch to everybody else
        if (this->_hosting) {
            _send_to_all( temp, itClient->first );
        }
    }
}
void Network::_set_nick( HSteamNetConnection hConn, const char *nick )
{
    // Remember their nick
    this->_connections[hConn]._nick = nick;
    // Set the connection name, too, which is useful for debugging
    this->_interface_SNS->SetConnectionName( hConn, nick );
}
void Network::_server_callback( SteamNetConnectionStatusChangedCallback_t *_callback_info )
{
    Utils::debug_printf( "_server_callback: (%d)", _callback_info->m_info.m_eState );
    if (!this->_hosting) {
        Utils::debug_printf( "_server_callback when not hosting, abort" );
        return;
    }
    char temp[1024];
    // What's the state of the connection?
    switch ( _callback_info->m_info.m_eState )
    {
        case k_ESteamNetworkingConnectionState_None:
            // NOTE: We will get callbacks here when we destroy connections.  You can ignore these.
            break;
        case k_ESteamNetworkingConnectionState_ClosedByPeer:
        case k_ESteamNetworkingConnectionState_ProblemDetectedLocally:
        {
            // Ignore if they were not previously connected.  (If they disconnected
            // before we accepted the connection.)
            if ( _callback_info->m_eOldState == k_ESteamNetworkingConnectionState_Connected )
            {
                // Locate the client.  Note that it should have been found, because this
                // is the only codepath where we remove clients (except on shutdown),
                // and connection change callbacks are dispatched in queue order.
                auto itClient = this->_connections.find( _callback_info->m_hConn );
                assert( itClient != this->_connections.end() );
                // Select appropriate log messages
                const char *pszDebugLogAction;
                if ( _callback_info->m_info.m_eState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally )
                {
                    pszDebugLogAction = "problem detected locally";
                    sprintf( temp, "[Network] [Server] Lost connection to client: %s.  (%s)", itClient->second._nick.c_str(), _callback_info->m_info.m_szEndDebug );
                }
                else
                {
                    // Note that here we could check the reason code to see if
                    // it was a "usual" connection or an "unusual" one.
                    pszDebugLogAction = "closed by peer";
                    sprintf( temp, "[Network] [Server] A client disconnected: %s", itClient->second._nick.c_str() );
                }
                // Spew something to our own log.  Note that because we put their nick
                // as the connection description, it will show up, along with their
                // transport-specific data (e.g. their IP address)
                Utils::debug_printf( "[Network] Connection %s %s, reason %d: %s",
                    _callback_info->m_info.m_szConnectionDescription,
                    pszDebugLogAction,
                    _callback_info->m_info.m_eEndReason,
                    _callback_info->m_info.m_szEndDebug
                );
                this->_connections.erase( itClient );
                // Send a message so everybody else knows what happened
                _send_to_all( temp );
            }
            else
            {
                assert( _callback_info->m_eOldState == k_ESteamNetworkingConnectionState_Connecting );
            }
            // Clean up the connection.  This is important!
            // The connection is "closed" in the network sense, but
            // it has not been destroyed.  We must close it on our end, too
            // to finish up.  The reason information do not matter in this case,
            // and we cannot linger because it's already closed on the other end,
            // so we just pass 0's.
            this->_interface_SNS->CloseConnection( _callback_info->m_hConn, 0, nullptr, false );
            break;
        }
        case k_ESteamNetworkingConnectionState_Connecting:
        {
            Utils::debug_printf( "[Network] Connection request from %s", _callback_info->m_info.m_szConnectionDescription );
            // This must be a new connection
            assert( this->_connections.find( _callback_info->m_hConn ) == this->_connections.end() );
            // A client is attempting to connect
            // Try to accept the connection.
            if ( this->_interface_SNS->AcceptConnection( _callback_info->m_hConn ) != k_EResultOK )
            {
                // This could fail.  If the remote host tried to connect, but then
                // disconnected, the connection may already be half closed.  Just
                // destroy whatever we have on our side.
                this->_interface_SNS->CloseConnection( _callback_info->m_hConn, 0, nullptr, false );
                Utils::debug_printf( "[Network] Can't accept connection.  (It was already closed?)" );
                break;
            }
            // Assign the poll group
            if ( !_interface_SNS->SetConnectionPollGroup( _callback_info->m_hConn, this->_poll_group ) )
            {
                this->_interface_SNS->CloseConnection( _callback_info->m_hConn, 0, nullptr, false );
                Utils::debug_printf( "[Network] Failed to set poll group?" );
                break;
            }
            // Generate a random nick.  A random temporary nick
            // is really dumb and not how you would write a real chat server.
            // You would want them to have some sort of signon message,
            // and you would keep their client in a state of limbo (connected,
            // but not logged on) until them.  I'm trying to keep this example
            // code really simple.
            char nick[ 64 ];
            sprintf( nick, "BraveWarrior%d", 10000 + ( rand() % 100000 ) );
            // Notify all clients, and send extra info for new client
            sprintf( temp, "Another client has joined, with name: '%s', current room size: %d", nick, (int)_connections.size() ); 
            _send_to_all( temp );
            sprintf( temp, "Welcome to Chat Room, your nick is: '%s'. Here are the existing clients:", nick ); 
            _send_to_one( _callback_info->m_hConn, temp );
            // Send new client a list of everybody who is already connected
            if ( !this->_connections.empty() )
            {
                for ( auto &c: this->_connections )
                    _send_to_one( _callback_info->m_hConn, c.second._nick.c_str() ); 
            }
            // Add them to the client list, using std::map wacky syntax
            this->_connections[ _callback_info->m_hConn ];
            _set_nick( _callback_info->m_hConn, nick );
            break;
        }
        case k_ESteamNetworkingConnectionState_Connected:
            // We will get a callback immediately after accepting the connection.
            // Since we are the server, we can ignore this, it's not news to us.
            break;
        default:
            // Silences -Wswitch
            break;
    }
}
void Network::_client_callback( SteamNetConnectionStatusChangedCallback_t *_callback_info )
{
    Utils::debug_printf( "_client_callback: (%d)", _callback_info->m_info.m_eState );
    if (this->_hosting) {
        Utils::debug_printf( "_client_callback when hosting, abort" );
        return;
    }
    // assert( _callback_info->m_hConn == m_hConnection || m_hConnection == k_HSteamNetConnection_Invalid );
    assert( this->_connections.contains(_callback_info->m_hConn) );
    // What's the state of the connection?
    switch ( _callback_info->m_info.m_eState )
    {
        case k_ESteamNetworkingConnectionState_None:
            // NOTE: We will get callbacks here when we destroy connections.  You can ignore these.
            break;
        case k_ESteamNetworkingConnectionState_ClosedByPeer:
        case k_ESteamNetworkingConnectionState_ProblemDetectedLocally:
        {
            this->_disconnect();
            // Print an appropriate message
            if ( _callback_info->m_eOldState == k_ESteamNetworkingConnectionState_Connecting )
            {
                // Note: we could distinguish between a timeout, a rejected connection,
                // or some other transport problem.
                Utils::debug_printf( "[Network] [Client] Local problem when trying to connect to server .  (%s)", _callback_info->m_info.m_szEndDebug );
            }
            else if ( _callback_info->m_info.m_eState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally )
            {
                Utils::debug_printf( "[Network] [Client] Lost connection to server due to local problem.  (%s)", _callback_info->m_info.m_szEndDebug );
            }
            else
            {
                // NOTE: We could check the reason code for a normal disconnection
                Utils::debug_printf( "[Network] [Client] Server disconnected.  (%s)", _callback_info->m_info.m_szEndDebug );
            }
            // Clean up the connection.  This is important!
            // The connection is "closed" in the network sense, but
            // it has not been destroyed.  We must close it on our end, too
            // to finish up.  The reason information do not matter in this case,
            // and we cannot linger because it's already closed on the other end,
            // so we just pass 0's.
            this->_interface_SNS->CloseConnection( _callback_info->m_hConn, 0, nullptr, false );
            this->_connections.erase(_callback_info->m_hConn);
            break;
        }
        case k_ESteamNetworkingConnectionState_Connecting:
            // We will get this callback when we start connecting.
            // We can ignore this.
            break;
        case k_ESteamNetworkingConnectionState_Connected:
            Utils::debug_printf( "[Network] [Client] Connected to server OK" );
            break;
        default:
            // Silences -Wswitch
            break;
    }
}
void Network::_static_svr_callback( SteamNetConnectionStatusChangedCallback_t *_callback_info )
{
    Network::_callback_instance->_server_callback( _callback_info );
}
void Network::_static_cli_callback( SteamNetConnectionStatusChangedCallback_t *_callback_info )
{
    Network::_callback_instance->_client_callback( _callback_info );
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
    this->_send_to_all(
        std::format("Another client has joined, with nick: '{}', current room size: {}", nick, (int)_connections.size()));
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