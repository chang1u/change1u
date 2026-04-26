#include "NetworkManager.h"
#include <iostream>
#include <cstring>
#include <chrono>

NetworkManager::NetworkManager() {
    host = nullptr;
    peer = nullptr;
    isServer = false;
    isConnected = false;
    sequenceCounter = 0;
    lastStateTime = 0;
    currentStateTime = 0;
    
    if (enet_initialize() != 0) {
        std::cerr << "ENet初始化失败" << std::endl;
    }
}

NetworkManager::~NetworkManager() {
    Shutdown();
    enet_deinitialize();
}

bool NetworkManager::StartServer(int port) {
    Shutdown();

    ENetAddress address;
    address.host = ENET_HOST_ANY;
    address.port = port;
    
    host = enet_host_create(&address, 32, 2, 0, 0);
    if (!host) {
        std::cerr << "服务器创建失败" << std::endl;
        return false;
    }
    
    isServer = true;
    isConnected = false;
    peer = nullptr;
    std::cout << "服务器启动，端口: " << port << std::endl;
    return true;
}

bool NetworkManager::ConnectToServer(const std::string& ip, int port) {
    Shutdown();

    host = enet_host_create(nullptr, 1, 2, 0, 0);
    if (!host) {
        std::cerr << "客户端创建失败" << std::endl;
        return false;
    }
    
    ENetAddress address;
    enet_address_set_host(&address, ip.c_str());
    address.port = port;
    
    peer = enet_host_connect(host, &address, 2, 0);
    if (!peer) {
        std::cerr << "连接失败" << std::endl;
        enet_host_destroy(host);
        host = nullptr;
        return false;
    }
    
    isServer = false;
    isConnected = false;
    std::cout << "正在连接服务器 " << ip << ":" << port << std::endl;
    return true;
}

void NetworkManager::SendGameState(const NetGameState& state) {
    if (!isServer || !host) return;
    
    for (size_t i = 0; i < host->connectedPeers; i++) {
        ENetPacket* packet = enet_packet_create(&state, sizeof(NetGameState), 
                                                 ENET_PACKET_FLAG_RELIABLE);
        enet_peer_send(&host->peers[i], 0, packet);
    }
}

void NetworkManager::SendClientInput(float paddleX) {
    if (isServer || !peer) return;
    
    ClientInput input;
    input.paddleX = paddleX;
    input.sequence = sequenceCounter++;
    
    ENetPacket* packet = enet_packet_create(&input, sizeof(ClientInput),
                                             ENET_PACKET_FLAG_RELIABLE);
    enet_peer_send(peer, 0, packet);
}

bool NetworkManager::Receive(ENetEvent& event) {
    if (!host) return false;
    
    int result = enet_host_service(host, &event, 0);
    if (result > 0) {
        if (event.type == ENET_EVENT_TYPE_CONNECT) {
            isConnected = true;
        } else if (event.type == ENET_EVENT_TYPE_DISCONNECT) {
            isConnected = false;
        }
        return true;
    }
    return false;
}

bool NetworkManager::GetReceivedState(NetGameState& state) {
    ENetEvent event;
    if (!Receive(event)) return false;
    
    if (event.type == ENET_EVENT_TYPE_RECEIVE && event.packet) {
        if (event.packet->dataLength == sizeof(NetGameState)) {
            lastState = currentState;
            lastStateTime = currentStateTime;
            
            std::memcpy(&currentState, event.packet->data, sizeof(NetGameState));
            currentStateTime = std::chrono::duration<double>(
                std::chrono::steady_clock::now().time_since_epoch()
            ).count();
            
            state = currentState;
            enet_packet_destroy(event.packet);
            return true;
        }
        enet_packet_destroy(event.packet);
    }
    return false;
}

bool NetworkManager::GetReceivedInput(float& paddleX) {
    if (!isServer) return false;
    
    ENetEvent event;
    if (!Receive(event)) return false;
    
    if (event.type == ENET_EVENT_TYPE_RECEIVE && event.packet) {
        if (event.packet->dataLength == sizeof(ClientInput)) {
            ClientInput input;
            std::memcpy(&input, event.packet->data, sizeof(ClientInput));
            paddleX = input.paddleX;
            enet_packet_destroy(event.packet);
            return true;
        }
        enet_packet_destroy(event.packet);
    }
    return false;
}

float NetworkManager::GetInterpolatedX(float currentX, float targetX) {
    double now = std::chrono::duration<double>(
        std::chrono::steady_clock::now().time_since_epoch()
    ).count();
    
    float t = 0.5f;
    if (currentStateTime > lastStateTime) {
        t = (now - lastStateTime) / (currentStateTime - lastStateTime);
        t = std::max(0.0f, std::min(1.0f, t));
    }
    
    return currentX * (1 - t) + targetX * t;
}

void NetworkManager::UpdateTimestamp() {
    currentStateTime = std::chrono::duration<double>(
        std::chrono::steady_clock::now().time_since_epoch()
    ).count();
}

void NetworkManager::Shutdown() {
    if (peer && host) {
        enet_peer_disconnect(peer, 0);
        ENetEvent event;
        while (enet_host_service(host, &event, 3000) > 0) {
            if (event.type == ENET_EVENT_TYPE_DISCONNECT) break;
        }
    }
    if (host) {
        enet_host_destroy(host);
        host = nullptr;
    }
    peer = nullptr;
    isServer = false;
    isConnected = false;
}

void NetworkManager::HostService() {
    if (host) {
        enet_host_service(host, nullptr, 0);
    }
}
