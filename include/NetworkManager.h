#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include <enet/enet.h>
#include "NetworkTypes.h"
#include <functional>
#include <string>

class NetworkManager {
private:
    ENetHost* host;
    ENetPeer* peer;
    bool isServer;
    bool isConnected;
    uint32_t sequenceCounter;
    
    // 插值相关
    NetGameState lastState;
    NetGameState currentState;
    double lastStateTime;
    double currentStateTime;
    
public:
    NetworkManager();
    ~NetworkManager();
    
    bool StartServer(int port = 12345);
    bool ConnectToServer(const std::string& ip, int port = 12345);
    void SendGameState(const NetGameState& state);
    void SendClientInput(float paddleX);
    bool Receive(ENetEvent& event);
    bool GetReceivedState(NetGameState& state);
    bool GetReceivedInput(float& paddleX);
    float GetInterpolatedX(float currentX, float targetX);
    void UpdateTimestamp();
    bool IsConnected() { return isConnected; }
    bool IsServer() { return isServer; }
    void Shutdown();
    void HostService();
};

#endif
