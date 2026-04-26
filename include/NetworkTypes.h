#ifndef NETWORK_TYPES_H
#define NETWORK_TYPES_H

#include <cstdint>

// 网络游戏状态结构体（重命名避免与GameState冲突）
#pragma pack(push, 1)
struct NetGameState {
    float ballX;
    float ballY;
    float ballSpeedX;
    float ballSpeedY;
    float paddle1X;      // 主机自己的板
    float paddle2X;      // 客户端的板
    int score1;
    int score2;
    int lives1;
    int lives2;
    uint32_t sequence;
};
#pragma pack(pop)

// 客户端输入结构体
struct ClientInput {
    float paddleX;
    uint32_t sequence;
};

#endif
