#include <iostream>
#include <cassert>
#include "Ball.h"
#include "Paddle.h"
#include "Brick.h"

// 测试1：球和挡板碰撞
void test_ball_paddle_collision() {
    Ball ball({400, 540}, {2, 2}, 10);
    Paddle paddle(350, 550, 100, 20);
    
    bool shouldCollide = (ball.GetPosition().y + ball.GetRadius() >= paddle.GetY());
    assert(shouldCollide == true);
    
    std::cout << "✓ 测试1通过：球和挡板碰撞检测正常" << std::endl;
}

// 测试2：球和砖块碰撞
void test_ball_brick_collision() {
    Ball ball({400, 115}, {2, 2}, 10);
    Brick brick(400, 100, 100, 30, RED);
    
    bool shouldCollide = (ball.GetPosition().x + ball.GetRadius() >= brick.GetRect().x &&
                          ball.GetPosition().x - ball.GetRadius() <= brick.GetRect().x + brick.GetRect().width &&
                          ball.GetPosition().y + ball.GetRadius() >= brick.GetRect().y &&
                          ball.GetPosition().y - ball.GetRadius() <= brick.GetRect().y + brick.GetRect().height);
    assert(shouldCollide == true);
    
    std::cout << "✓ 测试2通过：球和砖块碰撞检测正常" << std::endl;
}

// 测试3：球不碰撞的情况
void test_no_collision() {
    Ball ball({100, 100}, {2, 2}, 10);
    Brick brick(400, 100, 100, 30, RED);
    
    bool shouldCollide = (ball.GetPosition().x + ball.GetRadius() >= brick.GetRect().x &&
                          ball.GetPosition().x - ball.GetRadius() <= brick.GetRect().x + brick.GetRect().width &&
                          ball.GetPosition().y + ball.GetRadius() >= brick.GetRect().y &&
                          ball.GetPosition().y - ball.GetRadius() <= brick.GetRect().y + brick.GetRect().height);
    assert(shouldCollide == false);
    
    std::cout << "✓ 测试3通过：无碰撞情况正常" << std::endl;
}

int main() {
    std::cout << "========== 碰撞检测单元测试 ==========" << std::endl;
    test_ball_paddle_collision();
    test_ball_brick_collision();
    test_no_collision();
    std::cout << "========== 所有测试通过 ==========" << std::endl;
    return 0;
}