#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include "Ball.h"
#include "Paddle.h"
#include "Brick.h"
#include "PowerUp.h"
#include "Particle.h"
#include "AsyncLoader.h"
#include <vector>
#include <string>
#include <map>

enum class GameState {
    MENU,
    PLAYING,
    PAUSED,
    GAMEOVER,
    LOADING
};

class Game {
private:
    int screenWidth;
    int screenHeight;
    
    Ball* ball;
    Paddle* paddle1;
    std::vector<Brick> bricks;
    std::vector<PowerUp> powerups;
    ParticleSystem particles;
    
    GameState currentState;
    int lives;
    int score;
    
    int brickRows;
    int brickCols;
    float brickWidth;
    float brickHeight;
    float brickSpacing;
    float brickStartY;
    
    AsyncLoader asyncLoader;
    bool useNewTextures;
    bool loadCancelled;
    float loadingAnimationTime;
    
    std::string configPath;
    float powerUpSpawnChance;
    int powerUpDuration;
    float originalPaddleWidth;
    
    std::map<std::string, bool> activeEffects;
    std::map<std::string, int> effectTimers;
    
    void LoadConfig(const std::string& path);
    void InitBricks();
    void CheckCollisions();
    void CheckGameOver();
    void ResetGame();
    void UpdatePlaying();
    void UpdateMenu();
    void UpdatePaused();
    void UpdateGameOver();
    void UpdateLoading();
    void DrawPlaying();
    void DrawMenu();
    void DrawPaused();
    void DrawGameOver();
    void DrawLoading();
    void SpawnPowerUp(float x, float y);
    void ApplyPowerUp(PowerUp& p);
    void UpdateEffects();
    
public:
    Game();
    ~Game();
    void Init();
    void Update();
    void Draw();
    void Shutdown();
};

#endif
