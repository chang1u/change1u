#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include "Ball.h"
#include "Paddle.h"
#include "Brick.h"
#include "PowerUp.h"
#include "Particle.h"
#include "NetworkManager.h"
#include "NetworkTypes.h"
#include <vector>
#include <string>
#include <map>

enum class GameState {
    MENU,
    PLAYING,
    PAUSED,
    GAMEOVER,
    NETWORK_WAIT
};

enum class NetworkRole {
    NONE,
    SERVER,
    CLIENT
};

class Game {
private:
    int screenWidth;
    int screenHeight;
    
    Ball* ball;
    Paddle* paddle1;
    Paddle* paddle2;
    std::vector<Brick> bricks;
    std::vector<PowerUp> powerups;
    ParticleSystem particles;
    
    GameState currentState;
    NetworkRole networkRole;
    int lives1;
    int lives2;
    int score1;
    int score2;
    
    int brickRows;
    int brickCols;
    float brickWidth;
    float brickHeight;
    float brickSpacing;
    float brickStartY;
    
    NetworkManager networkManager;
    NetGameState netGameState;
    float remotePaddleX;
    float interpolatedPaddleX;
    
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
    void UpdateNetworkWait();
    void DrawPlaying();
    void DrawMenu();
    void DrawPaused();
    void DrawGameOver();
    void DrawNetworkWait();
    void SpawnPowerUp(float x, float y);
    void ApplyPowerUp(PowerUp& p);
    void UpdateEffects();
    
    void StartServer();
    void ConnectToServer(const std::string& ip);
    void SendGameState();
    void ReceiveGameState();
    void ReceiveClientInput();
    
public:
    Game();
    ~Game();
    void Init();
    void Update();
    void Draw();
    void Shutdown();
};

#endif
