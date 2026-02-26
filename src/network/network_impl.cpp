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
// #include <chrono>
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
    Network::InitSteamDatagramConnectionSockets();

    // Select instance to use.  For now we'll always use the default.
    // But we could use SteamGameServerNetworkingSockets() on Steam.
    m_pInterface = SteamNetworkingSockets();
    if (!m_pInterface) {
        Utils::debug_printf( "[Network] Failed to create interface, forgot to call GameNetworkingSockets_Init");
        return;
    }

    m_hPollGroup = m_pInterface->CreatePollGroup();
    if ( m_hPollGroup == k_HSteamNetPollGroup_Invalid ) {
        Utils::debug_printf( "[Network] Failed to create poll group");
        return;
    }

    this->_connect_events();
}

void Network::_deinit()
{
    this->_disconnect_events();
    Network::ShutdownSteamDatagramConnectionSockets();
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
        ThreadPool::_get_singleton().detach_task([this, addrServer]{this->_connect(addrServer);}, priority);
    }
}

void Network::DebugOutput( ESteamNetworkingSocketsDebugOutputType eType, const char *pszMsg )
{
    SteamNetworkingMicroseconds time = SteamNetworkingUtils()->GetLocalTimestamp() - Network::g_logTimeZero;
    Utils::debug_printf( "[DebugOutput] %10.6f %s", time*1e-6, pszMsg );
    fflush(stdout); // print buffer immediately
    if ( eType == k_ESteamNetworkingSocketsDebugOutputType_Bug )
    {
        fflush(stdout);
        fflush(stderr);
        // NukeProcess(1);
    }
}

void Network::InitSteamDatagramConnectionSockets()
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

    Network::g_logTimeZero = SteamNetworkingUtils()->GetLocalTimestamp();

    SteamNetworkingUtils()->SetDebugOutputFunction( k_ESteamNetworkingSocketsDebugOutputType_Msg, DebugOutput );
}

void Network::ShutdownSteamDatagramConnectionSockets()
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
    // Start listening
    SteamNetworkingIPAddr serverLocalAddr;
    serverLocalAddr.Clear();
    serverLocalAddr.m_port = nPort;
    SteamNetworkingConfigValue_t opt;
    opt.SetPtr( k_ESteamNetworkingConfig_Callback_ConnectionStatusChanged, (void*)ServerCallback );
    m_hListenSock = m_pInterface->CreateListenSocketIP( serverLocalAddr, 1, &opt );
    char szAddr[ SteamNetworkingIPAddr::k_cchMaxString ];
    serverLocalAddr.ToString( szAddr, sizeof(szAddr), true );
    if ( m_hListenSock == k_HSteamListenSocket_Invalid ) {
        Utils::debug_printf( "[Network] Failed to listen on %s", szAddr );
        return;
    }
    Utils::debug_printf( "[Network] Server listening on %s", szAddr );
    this->_connected = true;
    this->_hosting = true;
    while ( this->_connected )
    {
        PollIncomingMessages();
        PollConnectionStateChanges();
        // PollLocalUserInput();
        std::this_thread::sleep_for( std::chrono::milliseconds( 10 ) );
    }
    // Close all the connections
    Utils::debug_printf( "[Network] Closing connections..." );
    for ( auto it: m_mapClients )
    {
        // Send them one more goodbye message.  Note that we also have the
        // connection close reason as a place to send final data.  However,
        // that's usually best left for more diagnostic/debug text not actual
        // protocol strings.
        SendStringToOne( it.first, "Server is shutting down.  Goodbye." );
        // Close the connection.  We use "linger mode" to ask SteamNetworkingSockets
        // to flush this out and close gracefully.
        m_pInterface->CloseConnection( it.first, 0, "Server Shutdown", true );
    }
    m_mapClients.clear();
    m_pInterface->CloseListenSocket( m_hListenSock );
    m_hListenSock = k_HSteamListenSocket_Invalid;
    m_pInterface->DestroyPollGroup( m_hPollGroup );
    m_hPollGroup = k_HSteamNetPollGroup_Invalid;
    this->_disconnect();
    this->_hosting = false;
    Utils::debug_printf( "[Network] Finished hosting");
}
void Network::_connect(const SteamNetworkingIPAddr &_server_addr)
{
    if (this->_connected) {
        if (this->_hosting) {
            Utils::debug_printf( "[Network] Already hosting as server");
            return;
        }
        Utils::debug_printf( "[Network] Already connected as client");
        return;
    }
    // Start connecting
    char szAddr[ SteamNetworkingIPAddr::k_cchMaxString ];
    _server_addr.ToString( szAddr, sizeof(szAddr), true );
    Utils::debug_printf( "[Network] Connecting to chat server at %s", szAddr );
    SteamNetworkingConfigValue_t opt;
    opt.SetPtr( k_ESteamNetworkingConfig_Callback_ConnectionStatusChanged, (void*)ClientCallback );
    HSteamNetConnection m_hConnection = m_pInterface->ConnectByIPAddress( _server_addr, 1, &opt );
    if ( m_hConnection == k_HSteamNetConnection_Invalid ) {
        Utils::debug_printf( "[Network] Failed to create connection" );
        return;
    }
    // This must be a new connection
    assert( m_mapClients.find( m_hConnection ) == m_mapClients.end() );
    // Add them to the client list, using std::map wacky syntax
    m_mapClients[ m_hConnection ];
    SetClientNick( m_hConnection, "SERVER" );
    // Assign the poll group
    if ( !m_pInterface->SetConnectionPollGroup( m_hConnection, m_hPollGroup ) )
    {
        m_pInterface->CloseConnection( m_hConnection, 0, nullptr, false );
        Utils::debug_printf( "[Network] Failed to set poll group?" );
        return;
    }
    this->_connected = true;
    while ( this->_connected )
    {
        PollIncomingMessages();
        PollConnectionStateChanges();
        // PollLocalUserInput();
        std::this_thread::sleep_for( std::chrono::milliseconds( 10 ) );
    }
    this->_disconnect();
    Utils::debug_printf( "[Network] Finished connecting");
}
void Network::SendStringToOne( HSteamNetConnection conn, const char *str )
{
    m_pInterface->SendMessageToConnection( conn, str, (uint32)strlen(str), k_nSteamNetworkingSend_Reliable, nullptr );
}
void Network::SendStringToAll( const char *str, HSteamNetConnection except )
{
    for ( auto &c: m_mapClients )
    {
        if ( c.first != except )
            SendStringToOne( c.first, str );
    }
}
void Network::PollIncomingMessages()
{
    char temp[ 1024 ];
    while ( this->_connected )
    {
        ISteamNetworkingMessage *pIncomingMsg = nullptr;
        int numMsgs = m_pInterface->ReceiveMessagesOnPollGroup( m_hPollGroup, &pIncomingMsg, 1 );
        if ( numMsgs == 0 )
            break;
        if ( numMsgs < 0 )
            Utils::debug_printf( "[Network] Error checking for messages" );
        assert( numMsgs == 1 && pIncomingMsg );
        auto itClient = m_mapClients.find( pIncomingMsg->m_conn );
        assert( itClient != m_mapClients.end() );
        // '\0'-terminate it to make it easier to parse
        std::string sCmd;
        sCmd.assign( (const char *)pIncomingMsg->m_pData, pIncomingMsg->m_cbSize );
        const char *cmd = sCmd.c_str();
        // We don't need this anymore.
        pIncomingMsg->Release();
        // // Check for known commands.  None of this example code is secure or robust.
        // // Don't write a real server like this, please.
        // if ( strncmp( cmd, "/nick", 5 ) == 0 )
        // {
        //     const char *nick = cmd+5;
        //     while ( isspace(*nick) )
        //         ++nick;
        //     // Let everybody else know they changed their name
        //     sprintf( temp, "%s shall henceforth be known as %s", itClient->second.m_sNick.c_str(), nick );
        //     SendStringToAll( temp, itClient->first );
        //     // Respond to client
        //     sprintf( temp, "Ye shall henceforth be known as %s", nick );
        //     SendStringToOne( itClient->first, temp );
        //     // Actually change their name
        //     SetClientNick( itClient->first, nick );
        //     continue;
        // }
        // Assume it's just a ordinary chat message, dispatch to everybody else
        sprintf( temp, "%s: %s", itClient->second.m_sNick.c_str(), cmd );
        SendStringToAll( temp, itClient->first );
    }
}
void Network::SetClientNick( HSteamNetConnection hConn, const char *nick )
{
    // Remember their nick
    m_mapClients[hConn].m_sNick = nick;
    // Set the connection name, too, which is useful for debugging
    m_pInterface->SetConnectionName( hConn, nick );
}
void Network::OnServerChanged( SteamNetConnectionStatusChangedCallback_t *pInfo )
{
    char temp[1024];
    // What's the state of the connection?
    switch ( pInfo->m_info.m_eState )
    {
        case k_ESteamNetworkingConnectionState_None:
            // NOTE: We will get callbacks here when we destroy connections.  You can ignore these.
            break;
        case k_ESteamNetworkingConnectionState_ClosedByPeer:
        case k_ESteamNetworkingConnectionState_ProblemDetectedLocally:
        {
            // Ignore if they were not previously connected.  (If they disconnected
            // before we accepted the connection.)
            if ( pInfo->m_eOldState == k_ESteamNetworkingConnectionState_Connected )
            {
                // Locate the client.  Note that it should have been found, because this
                // is the only codepath where we remove clients (except on shutdown),
                // and connection change callbacks are dispatched in queue order.
                auto itClient = m_mapClients.find( pInfo->m_hConn );
                assert( itClient != m_mapClients.end() );
                // Select appropriate log messages
                const char *pszDebugLogAction;
                if ( pInfo->m_info.m_eState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally )
                {
                    pszDebugLogAction = "problem detected locally";
                    sprintf( temp, "[Network] [Server] Lost connection to client: %s.  (%s)", itClient->second.m_sNick.c_str(), pInfo->m_info.m_szEndDebug );
                }
                else
                {
                    // Note that here we could check the reason code to see if
                    // it was a "usual" connection or an "unusual" one.
                    pszDebugLogAction = "closed by peer";
                    sprintf( temp, "[Network] [Server] A client disconnected: %s", itClient->second.m_sNick.c_str() );
                }
                // Spew something to our own log.  Note that because we put their nick
                // as the connection description, it will show up, along with their
                // transport-specific data (e.g. their IP address)
                Utils::debug_printf( "[Network] Connection %s %s, reason %d: %s",
                    pInfo->m_info.m_szConnectionDescription,
                    pszDebugLogAction,
                    pInfo->m_info.m_eEndReason,
                    pInfo->m_info.m_szEndDebug
                );
                m_mapClients.erase( itClient );
                // Send a message so everybody else knows what happened
                SendStringToAll( temp );
            }
            else
            {
                assert( pInfo->m_eOldState == k_ESteamNetworkingConnectionState_Connecting );
            }
            // Clean up the connection.  This is important!
            // The connection is "closed" in the network sense, but
            // it has not been destroyed.  We must close it on our end, too
            // to finish up.  The reason information do not matter in this case,
            // and we cannot linger because it's already closed on the other end,
            // so we just pass 0's.
            m_pInterface->CloseConnection( pInfo->m_hConn, 0, nullptr, false );
            break;
        }
        case k_ESteamNetworkingConnectionState_Connecting:
        {
            Utils::debug_printf( "[Network] Connection request from %s", pInfo->m_info.m_szConnectionDescription );
            // This must be a new connection
            assert( m_mapClients.find( pInfo->m_hConn ) == m_mapClients.end() );
            // A client is attempting to connect
            // Try to accept the connection.
            if ( m_pInterface->AcceptConnection( pInfo->m_hConn ) != k_EResultOK )
            {
                // This could fail.  If the remote host tried to connect, but then
                // disconnected, the connection may already be half closed.  Just
                // destroy whatever we have on our side.
                m_pInterface->CloseConnection( pInfo->m_hConn, 0, nullptr, false );
                Utils::debug_printf( "[Network] Can't accept connection.  (It was already closed?)" );
                break;
            }
            // Assign the poll group
            if ( !m_pInterface->SetConnectionPollGroup( pInfo->m_hConn, m_hPollGroup ) )
            {
                m_pInterface->CloseConnection( pInfo->m_hConn, 0, nullptr, false );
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
            // Send them a welcome message
            sprintf( temp, "[Server] Welcome to Chat Room, your nick is: '%s'", nick ); 
            SendStringToOne( pInfo->m_hConn, temp ); 
            // Also send them a list of everybody who is already connected
            if ( m_mapClients.empty() )
            {
                SendStringToOne( pInfo->m_hConn, "[Server] There is no other client here." ); 
            }
            else
            {
                sprintf( temp, "[Server] Current Chat Room size: %d", (int)m_mapClients.size() ); 
                for ( auto &c: m_mapClients )
                    SendStringToOne( pInfo->m_hConn, c.second.m_sNick.c_str() ); 
            }
            // Let everybody else know who they are for now
            sprintf( temp, "[Server] Another client has joined Chat Room, with name: '%s'", nick ); 
            SendStringToAll( temp, pInfo->m_hConn ); 
            // Add them to the client list, using std::map wacky syntax
            m_mapClients[ pInfo->m_hConn ];
            SetClientNick( pInfo->m_hConn, nick );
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
void Network::OnClientChanged( SteamNetConnectionStatusChangedCallback_t *pInfo )
{
    // assert( pInfo->m_hConn == m_hConnection || m_hConnection == k_HSteamNetConnection_Invalid );
    assert( m_mapClients.contains(pInfo->m_hConn) );
    // What's the state of the connection?
    switch ( pInfo->m_info.m_eState )
    {
        case k_ESteamNetworkingConnectionState_None:
            // NOTE: We will get callbacks here when we destroy connections.  You can ignore these.
            break;
        case k_ESteamNetworkingConnectionState_ClosedByPeer:
        case k_ESteamNetworkingConnectionState_ProblemDetectedLocally:
        {
            this->_disconnect();
            // Print an appropriate message
            if ( pInfo->m_eOldState == k_ESteamNetworkingConnectionState_Connecting )
            {
                // Note: we could distinguish between a timeout, a rejected connection,
                // or some other transport problem.
                Utils::debug_printf( "[Network] [Client] Local problem when trying to connect to server .  (%s)", pInfo->m_info.m_szEndDebug );
            }
            else if ( pInfo->m_info.m_eState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally )
            {
                Utils::debug_printf( "[Network] [Client] Lost connection to server due to local problem.  (%s)", pInfo->m_info.m_szEndDebug );
            }
            else
            {
                // NOTE: We could check the reason code for a normal disconnection
                Utils::debug_printf( "[Network] [Client] Server disconnected.  (%s)", pInfo->m_info.m_szEndDebug );
            }
            // Clean up the connection.  This is important!
            // The connection is "closed" in the network sense, but
            // it has not been destroyed.  We must close it on our end, too
            // to finish up.  The reason information do not matter in this case,
            // and we cannot linger because it's already closed on the other end,
            // so we just pass 0's.
            m_pInterface->CloseConnection( pInfo->m_hConn, 0, nullptr, false );
            m_mapClients.erase(pInfo->m_hConn);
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
void Network::ServerCallback( SteamNetConnectionStatusChangedCallback_t *pInfo )
{
    Network::s_pCallbackInstance->OnServerChanged( pInfo );
}
void Network::ClientCallback( SteamNetConnectionStatusChangedCallback_t *pInfo )
{
    Network::s_pCallbackInstance->OnClientChanged( pInfo );
}
void Network::PollConnectionStateChanges()
{
    Network::s_pCallbackInstance = this;
    m_pInterface->RunCallbacks();
}

