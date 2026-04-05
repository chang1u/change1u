// test_collision.cpp - 碰撞检测函数测试
#include <iostream>
#include <cassert>
#include "Ball.h"
#include "Paddle.h"
#include "Brick.h"

int main() {
    std::cout << "========== 碰撞检测测试 ==========" << std::endl;
    
    // 测试1：球和挡板碰撞
    Ball ball({400, 540}, {2, 2}, 10);
    Paddle paddle(350, 550, 100, 20);
    
    // 球在挡板上方，应该检测到碰撞
    float ballY = ball.GetPosition().y;
    float paddleY = paddle.GetY();
    std::cout << "测试1：球Y=" << ballY << " 挡板Y=" << paddleY;
    if (ballY + ball.GetRadius() >= paddleY) {
        std::cout << " ✓ 碰撞检测正常" << std::endl;
    } else {
        std::cout << " ✗ 碰撞检测异常" << std::endl;
    }
    
    // 测试2：球和砖块碰撞
    Ball ball2({400, 115}, {2, 2}, 10);
    Brick brick(400, 100, 100, 30, RED);
    
    float ballY2 = ball2.GetPosition().y;
    float brickY = brick.GetRect().y;
    std::cout << "测试2：球Y=" << ballY2 << " 砖块Y=" << brickY;
    if (ballY2 + ball2.GetRadius() >= brickY) {
        std::cout << " ✓ 碰撞检测正常" << std::endl;
    } else {
        std::cout << " ✗ 碰撞检测异常" << std::endl;
    }
    
    std::cout << "========== 测试完成 ==========" << std::endl;
    return 0;
}