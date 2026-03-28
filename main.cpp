#include "raylib.h"
#include "Ball.h"
#include "Paddle.h"
#include "Brick.h"
#include <vector>

// 球和挡板的碰撞检测
void CheckCollisionBallPaddle(Ball& ball, Paddle& paddle) {
    Rectangle paddleRect = { paddle.GetX(), paddle.GetY(), paddle.GetWidth(), paddle.GetHeight() };
    
    if (CheckCollisionCircleRec(ball.GetPosition(), ball.GetRadius(), paddleRect)) {
        Vector2 speed = ball.GetSpeed();
        speed.y *= -1;
        ball.SetSpeed(speed);
        
        Vector2 pos = ball.GetPosition();
        pos.y = paddleRect.y - ball.GetRadius();
        ball.SetPosition(pos);
    }
}

// 球和砖块的碰撞检测（返回是否打中砖块）
bool CheckCollisionBallBricks(Ball& ball, std::vector<Brick>& bricks, int& score) {
    for (auto& brick : bricks) {
        if (brick.IsActive()) {
            Rectangle brickRect = brick.GetRect();
            
            if (CheckCollisionCircleRec(ball.GetPosition(), ball.GetRadius(), brickRect)) {
                brick.SetActive(false);
                score += 10;  // 打掉一个砖块加10分
                Vector2 speed = ball.GetSpeed();
                speed.y *= -1;
                ball.SetSpeed(speed);
                return true;  // 打中了
            }
        }
    }
    return false;  // 没打中
}

int main() {
    const int screenWidth = 800;
    const int screenHeight = 600;
    InitWindow(screenWidth, screenHeight, "打砖块2D");
    
    // 游戏状态变量
    int lives = 3;      // 生命值
    int score = 0;      // 分数
    bool gameOver = false;
    
    // 创建砖块（三排）
    std::vector<Brick> bricks;
    float brickWidth = 90;
    float brickHeight = 25;
    float spacing = 5;
    int bricksPerRow = 8;
    float totalWidth = brickWidth * bricksPerRow + spacing * (bricksPerRow - 1);
    float startX = (screenWidth - totalWidth) / 2;
    float row1Y = 50, row2Y = 85, row3Y = 120;
    
    for (int i = 0; i < bricksPerRow; i++) {
        bricks.emplace_back(startX + i * (brickWidth + spacing), row1Y, brickWidth, brickHeight, RED);
    }
    for (int i = 0; i < bricksPerRow; i++) {
        bricks.emplace_back(startX + i * (brickWidth + spacing), row2Y, brickWidth, brickHeight, YELLOW);
    }
    for (int i = 0; i < bricksPerRow; i++) {
        bricks.emplace_back(startX + i * (brickWidth + spacing), row3Y, brickWidth, brickHeight, GREEN);
    }
    
    // 创建球和挡板
    Ball ball({400, 500}, {2, -2}, 10);  // 初始向上
    Paddle paddle(350, 550, 100, 20);
    
    SetTargetFPS(60);
    
    while (!WindowShouldClose()) {
        // ========== 更新 ==========
        if (!gameOver) {
            ball.Move();
            ball.BounceEdge(screenWidth, screenHeight);
            
            // 检查球是否掉到底部
            if (ball.GetPosition().y + ball.GetRadius() >= screenHeight) {
                lives--;  // 生命减1
                if (lives <= 0) {
                    gameOver = true;  // 游戏结束
                } else {
                    // 重置球的位置和速度
                    ball.SetPosition({400, 500});
                    ball.SetSpeed({2, -2});
                }
            }
            
            // 挡板移动
            if (IsKeyDown(KEY_LEFT)) paddle.MoveLeft(5);
            if (IsKeyDown(KEY_RIGHT)) paddle.MoveRight(5);
            
            // 碰撞检测
            CheckCollisionBallPaddle(ball, paddle);
            CheckCollisionBallBricks(ball, bricks, score);
            
            // 检查是否胜利（所有砖块都消失了）
            bool allBricksGone = true;
            for (auto& brick : bricks) {
                if (brick.IsActive()) {
                    allBricksGone = false;
                    break;
                }
            }
            if (allBricksGone) {
                gameOver = true;
            }
        } else {
            // 游戏结束，按R重启
            if (IsKeyPressed(KEY_R)) {
                // 重置游戏
                lives = 3;
                score = 0;
                gameOver = false;
                
                // 重置砖块
                bricks.clear();
                for (int i = 0; i < bricksPerRow; i++) {
                    bricks.emplace_back(startX + i * (brickWidth + spacing), row1Y, brickWidth, brickHeight, RED);
                }
                for (int i = 0; i < bricksPerRow; i++) {
                    bricks.emplace_back(startX + i * (brickWidth + spacing), row2Y, brickWidth, brickHeight, YELLOW);
                }
                for (int i = 0; i < bricksPerRow; i++) {
                    bricks.emplace_back(startX + i * (brickWidth + spacing), row3Y, brickWidth, brickHeight, GREEN);
                }
                
                // 重置球和挡板
                ball.SetPosition({400, 500});
                ball.SetSpeed({2, -2});
                paddle = Paddle(350, 550, 100, 20);
            }
        }
        
        // ========== 绘制 ==========
        BeginDrawing();
        ClearBackground(RAYWHITE);
        
        // 绘制墙壁
        DrawRectangle(0, 0, 5, screenHeight, GRAY);
        DrawRectangle(screenWidth-5, 0, 5, screenHeight, GRAY);
        DrawRectangle(0, 0, screenWidth, 5, GRAY);
        DrawRectangle(0, screenHeight-5, screenWidth, 5, GRAY);
        
        // 绘制游戏对象
        ball.Draw();
        paddle.Draw();
        for (auto& brick : bricks) brick.Draw();
        
        // 显示分数和生命值
        DrawText(TextFormat("Score: %d", score), 10, 10, 20, BLACK);
        DrawText(TextFormat("Lives: %d", lives), 10, 35, 20, BLACK);
        
        // 游戏结束/胜利信息
        if (gameOver) {
            bool win = true;
            for (auto& brick : bricks) {
                if (brick.IsActive()) {
                    win = false;
                    break;
                }
            }
            if (win) {
                DrawText("YOU WIN!", screenWidth/2 - 70, screenHeight/2, 40, GREEN);
            } else {
                DrawText("GAME OVER", screenWidth/2 - 80, screenHeight/2, 40, RED);
            }
            DrawText("Press R to restart", screenWidth/2 - 100, screenHeight/2 + 50, 20, DARKGRAY);
        }
        
        EndDrawing();
    }
    
    CloseWindow();
    return 0;
}