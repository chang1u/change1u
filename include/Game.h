#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include "Ball.h"
#include "Paddle.h"
#include "Brick.h"
#include <vector>
#include <string>

// 游戏状态枚举
enum class GameState {
    MENU,       // 主菜单
    PLAYING,    // 游戏中
    PAUSED,     // 暂停
    GAMEOVER    // 游戏结束
};

class Game {
private:
    // 窗口参数
    int screenWidth;
    int screenHeight;
    
    // 游戏对象
    Ball* ball;
    Paddle* paddle;
    std::vector<Brick> bricks;
    
    // 游戏状态
    GameState currentState;
    int lives;
    int score;
    
    // 砖块参数
    int brickRows;
    int brickCols;
    float brickWidth;
    float brickHeight;
    float brickSpacing;
    float brickStartY;
    
    // 配置文件路径
    std::string configPath;
    
    // 私有方法
    void LoadConfig(const std::string& path);
    void InitBricks();
    void CheckCollisions();
    void CheckGameOver();
    void ResetGame();
    void UpdatePlaying();
    void UpdateMenu();
    void UpdatePaused();
    void UpdateGameOver();
    void DrawPlaying();
    void DrawMenu();
    void DrawPaused();
    void DrawGameOver();
    
public:
    Game();
    ~Game();
    void Init();
    void Update();
    void Draw();
    void Shutdown();
};

#endif