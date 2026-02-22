module;
// Dependencies
#include <steam/steamnetworkingsockets.h>

// C++ standard

export module network.manager;

import singleton;

export class NetworkManager :
    public Singleton<NetworkManager>
{
public:
    bool _init();
    void _deinit();
    bool _send_message();
protected:
    HSteamListenSocket m_hListenSock;
    HSteamNetPollGroup m_hPollGroup;
    HSteamNetConnection m_hConnection;
    ISteamNetworkingSockets *m_pInterface;
};