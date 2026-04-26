#include "Game.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>

using json = nlohmann::json;

Game::Game() {
    screenWidth = 800;
    screenHeight = 600;
    ball = nullptr;
    paddle1 = nullptr;
    paddle2 = nullptr;
    currentState = GameState::MENU;
    networkRole = NetworkRole::NONE;
    lives1 = 3;
    lives2 = 3;
    score1 = 0;
    score2 = 0;
    configPath = "config.json";
    powerUpSpawnChance = 0.3f;
    powerUpDuration = 600;
    originalPaddleWidth = 100;
    remotePaddleX = 350;
    interpolatedPaddleX = 350;
    
    netGameState.ballX = screenWidth / 2;
    netGameState.ballY = screenHeight - 100;
    netGameState.ballSpeedX = 2;
    netGameState.ballSpeedY = -2;
    netGameState.paddle1X = screenWidth / 2 - 50;
    netGameState.paddle2X = screenWidth / 2 - 50;
    netGameState.score1 = 0;
    netGameState.score2 = 0;
    netGameState.lives1 = 3;
    netGameState.lives2 = 3;
    netGameState.sequence = 0;
}

Game::~Game() {
    Shutdown();
}

void Game::LoadConfig(const std::string& path) {
    std::ifstream file(path);
    json config = json::parse(file);
    
    screenWidth = config["window"]["width"];
    screenHeight = config["window"]["height"];
    
    brickWidth = config["bricks"]["width"];
    brickHeight = config["bricks"]["height"];
    brickSpacing = config["bricks"]["spacing"];
    brickRows = config["bricks"]["rows"];
    brickCols = config["bricks"]["cols"];
    brickStartY = config["bricks"]["startY"];
    
    lives1 = config["game"]["initialLives"];
    lives2 = lives1;
    
    if (config.contains("powerups")) {
        powerUpSpawnChance = config["powerups"]["spawnChance"];
        powerUpDuration = config["powerups"]["duration"];
    }
}

void Game::InitBricks() {
    bricks.clear();
    float totalWidth = brickCols * brickWidth + (brickCols - 1) * brickSpacing;
    float startX = ((float)screenWidth - totalWidth) / 2.0f;
    
    Color rowColors[] = {RED, YELLOW, GREEN};
    
    for (int row = 0; row < brickRows && row < 3; row++) {
        for (int col = 0; col < brickCols; col++) {
            float x = startX + col * (brickWidth + brickSpacing);
            float y = brickStartY + row * (brickHeight + brickSpacing);
            bricks.emplace_back(x, y, brickWidth, brickHeight, rowColors[row % 3]);
        }
    }
}

void Game::StartServer() {
    if (networkManager.StartServer(12345)) {
        networkRole = NetworkRole::SERVER;
        currentState = GameState::NETWORK_WAIT;
        std::cout << "等待客户端连接..." << std::endl;
    }
}

void Game::ConnectToServer(const std::string& ip) {
    if (networkManager.ConnectToServer(ip, 12345)) {
        networkRole = NetworkRole::CLIENT;
        currentState = GameState::NETWORK_WAIT;
        std::cout << "正在连接服务器..." << std::endl;
    } else {
        std::cout << "连接失败！" << std::endl;
    }
}

void Game::SendGameState() {
    if (!ball || !paddle1) return;
    if (networkRole != NetworkRole::SERVER) return;
    
    NetGameState state;
    state.ballX = ball->GetPosition().x;
    state.ballY = ball->GetPosition().y;
    state.ballSpeedX = ball->GetSpeed().x;
    state.ballSpeedY = ball->GetSpeed().y;
    state.paddle1X = paddle1->GetX();
    state.paddle2X = paddle2 ? paddle2->GetX() : 0;
    state.score1 = score1;
    state.score2 = score2;
    state.lives1 = lives1;
    state.lives2 = lives2;
    state.sequence++;
    
    networkManager.SendGameState(state);
}

void Game::ReceiveGameState() {
    if (networkRole != NetworkRole::CLIENT) return;
    
    NetGameState state;
    if (networkManager.GetReceivedState(state)) {
        netGameState = state;
    }
}

void Game::ReceiveClientInput() {
    if (networkRole != NetworkRole::SERVER) return;
    
    float clientPaddleX;
    if (networkManager.GetReceivedInput(clientPaddleX)) {
        remotePaddleX = clientPaddleX;
        if (paddle2) {
            paddle2->SetX(remotePaddleX);
        }
    }
}

void Game::CheckCollisions() {
    if (!ball || !paddle1) return;
    
    Rectangle paddle1Rect = { paddle1->GetX(), paddle1->GetY(), 
                               paddle1->GetWidth(), paddle1->GetHeight() };
    if (CheckCollisionCircleRec(ball->GetPosition(), ball->GetRadius(), paddle1Rect)) {
        Vector2 speed = ball->GetSpeed();
        speed.y *= -1;
        ball->SetSpeed(speed);
        
        Vector2 pos = ball->GetPosition();
        pos.y = paddle1Rect.y - ball->GetRadius();
        ball->SetPosition(pos);
    }
    
    if (paddle2) {
        Rectangle paddle2Rect = { paddle2->GetX(), paddle2->GetY(),
                                   paddle2->GetWidth(), paddle2->GetHeight() };
        if (CheckCollisionCircleRec(ball->GetPosition(), ball->GetRadius(), paddle2Rect)) {
            Vector2 speed = ball->GetSpeed();
            speed.y *= -1;
            ball->SetSpeed(speed);
            
            Vector2 pos = ball->GetPosition();
            pos.y = paddle2Rect.y - ball->GetRadius();
            ball->SetPosition(pos);
        }
    }
    
    for (auto& brick : bricks) {
        if (brick.IsActive()) {
            if (CheckCollisionCircleRec(ball->GetPosition(), ball->GetRadius(), brick.GetRect())) {
                brick.SetActive(false);
                score1 += 10;
                particles.Emit(brick.GetRect().x + brick.GetRect().width/2,
                              brick.GetRect().y + brick.GetRect().height/2,
                              brick.GetColor(), 15);
                SpawnPowerUp(brick.GetRect().x + brick.GetRect().width/2,
                            brick.GetRect().y + brick.GetRect().height/2);
                Vector2 speed = ball->GetSpeed();
                speed.y *= -1;
                ball->SetSpeed(speed);
                break;
            }
        }
    }
}

void Game::CheckGameOver() {
    if (!ball) return;
    
    if (ball->GetPosition().y + ball->GetRadius() >= (float)screenHeight) {
        lives1--;
        if (lives1 <= 0) {
            currentState = GameState::GAMEOVER;
        } else {
            ball->SetPosition({(float)screenWidth / 2.0f, (float)screenHeight - 100.0f});
            ball->SetSpeed({2, -2});
        }
    }
    
    bool allGone = true;
    for (auto& brick : bricks) {
        if (brick.IsActive()) {
            allGone = false;
            break;
        }
    }
    if (allGone) {
        currentState = GameState::GAMEOVER;
    }
}

void Game::ResetGame() {
    if (networkRole == NetworkRole::SERVER) {
        lives1 = 3;
        lives2 = 3;
        score1 = 0;
        score2 = 0;
    } else {
        lives1 = 3;
        score1 = 0;
    }
    
    originalPaddleWidth = 100;
    activeEffects.clear();
    effectTimers.clear();
    powerups.clear();
    InitBricks();
    
    if (ball) {
        ball->SetPosition({(float)screenWidth / 2.0f, (float)screenHeight - 100.0f});
        ball->SetSpeed({2, -2});
    }
    if (paddle1) {
        paddle1->SetWidth(originalPaddleWidth);
        paddle1->SetX((float)screenWidth / 2.0f - originalPaddleWidth / 2.0f);
    }
    if (paddle2) {
        paddle2->SetWidth(originalPaddleWidth);
        paddle2->SetX((float)screenWidth / 2.0f - originalPaddleWidth / 2.0f);
    }
}

void Game::SpawnPowerUp(float x, float y) {
    float chance = (float)(rand() % 100) / 100.0f;
    if (chance > powerUpSpawnChance) return;
    
    int typeIndex = rand() % 3;
    Color colors[] = {GREEN, RED, YELLOW};
    std::string types[] = {"ExpandPaddle", "ShrinkPaddle", "ExtraLife"};
    
    powerups.emplace_back(x, y, types[typeIndex], colors[typeIndex], powerUpDuration);
}

void Game::ApplyPowerUp(PowerUp& p) {
    std::string type = p.GetType();
    
    if (type == "ExpandPaddle") {
        if (paddle1->GetWidth() < originalPaddleWidth * 1.8f) {
            paddle1->SetWidth(paddle1->GetWidth() * 1.3f);
            activeEffects["ExpandPaddle"] = true;
            effectTimers["ExpandPaddle"] = powerUpDuration;
        }
    }
    else if (type == "ShrinkPaddle") {
        if (paddle1->GetWidth() > originalPaddleWidth * 0.5f) {
            paddle1->SetWidth(paddle1->GetWidth() * 0.7f);
            activeEffects["ShrinkPaddle"] = true;
            effectTimers["ShrinkPaddle"] = powerUpDuration;
        }
    }
    else if (type == "ExtraLife") {
        lives1++;
    }
}

void Game::UpdateEffects() {
    for (auto it = effectTimers.begin(); it != effectTimers.end();) {
        it->second--;
        if (it->second <= 0) {
            if (it->first == "ExpandPaddle") {
                paddle1->SetWidth(originalPaddleWidth);
            }
            else if (it->first == "ShrinkPaddle") {
                paddle1->SetWidth(originalPaddleWidth);
            }
            activeEffects.erase(it->first);
            it = effectTimers.erase(it);
        } else {
            ++it;
        }
    }
}

void Game::UpdatePlaying() {
    if (!ball || !paddle1) return;
    
    if (networkRole == NetworkRole::SERVER) {
        ball->Move();
        ball->BounceEdge(screenWidth, screenHeight);
        
        if (IsKeyDown(KEY_LEFT)) paddle1->MoveLeft(5);
        if (IsKeyDown(KEY_RIGHT)) paddle1->MoveRight(5);
        
        ReceiveClientInput();
        
        for (auto it = powerups.begin(); it != powerups.end();) {
            it->Update();
            if (!it->IsAlive()) {
                it = powerups.erase(it);
            } else {
                ++it;
            }
        }
        particles.Update();
        UpdateEffects();
        
        CheckCollisions();
        CheckGameOver();
        
        SendGameState();
        
    } else if (networkRole == NetworkRole::CLIENT) {
        if (IsKeyDown(KEY_LEFT)) paddle1->MoveLeft(5);
        if (IsKeyDown(KEY_RIGHT)) paddle1->MoveRight(5);
        
        networkManager.SendClientInput(paddle1->GetX());
        
        ReceiveGameState();
        
        // 使用网络状态更新显示
        if (ball) {
            ball->SetPosition({netGameState.ballX, netGameState.ballY});
            ball->SetSpeed({netGameState.ballSpeedX, netGameState.ballSpeedY});
        }
        
        if (paddle2) {
            paddle2->SetX(netGameState.paddle1X);
        }
        
        score1 = netGameState.score1;
        score2 = netGameState.score2;
        lives1 = netGameState.lives1;
        lives2 = netGameState.lives2;
        
    } else {
        ball->Move();
        ball->BounceEdge(screenWidth, screenHeight);
        
        if (IsKeyDown(KEY_LEFT)) paddle1->MoveLeft(5);
        if (IsKeyDown(KEY_RIGHT)) paddle1->MoveRight(5);
        
        for (auto it = powerups.begin(); it != powerups.end();) {
            it->Update();
            if (!it->IsAlive()) {
                it = powerups.erase(it);
            } else {
                ++it;
            }
        }
        particles.Update();
        UpdateEffects();
        
        CheckCollisions();
        CheckGameOver();
    }
}

void Game::UpdateNetworkWait() {
    if (networkRole == NetworkRole::SERVER) {
        ENetEvent event;
        while (networkManager.Receive(event)) {
            if (event.type == ENET_EVENT_TYPE_CONNECT) {
                std::cout << "客户端已连接！开始游戏" << std::endl;
                ResetGame();
                currentState = GameState::PLAYING;
            }
        }
    } else if (networkRole == NetworkRole::CLIENT) {
        ENetEvent event;
        while (networkManager.Receive(event)) {
            if (event.type == ENET_EVENT_TYPE_CONNECT) {
                std::cout << "已连接到服务器！开始游戏" << std::endl;
                ResetGame();
                currentState = GameState::PLAYING;
            } else if (event.type == ENET_EVENT_TYPE_DISCONNECT) {
                std::cout << "与服务器断开连接" << std::endl;
                networkManager.Shutdown();
                networkRole = NetworkRole::NONE;
                currentState = GameState::MENU;
                return;
            }
        }
    }
    
    if (IsKeyPressed(KEY_ESCAPE)) {
        networkManager.Shutdown();
        networkRole = NetworkRole::NONE;
        currentState = GameState::MENU;
    }
}

void Game::UpdateMenu() {
    if (IsKeyPressed(KEY_ENTER)) {
        networkRole = NetworkRole::NONE;
        ResetGame();
        currentState = GameState::PLAYING;
    }
    else if (IsKeyPressed(KEY_S)) {
        StartServer();
    }
    else if (IsKeyPressed(KEY_C)) {
        ConnectToServer("127.0.0.1");
    }
}

void Game::UpdatePaused() {
    if (IsKeyPressed(KEY_P)) {
        currentState = GameState::PLAYING;
    }
}

void Game::UpdateGameOver() {
    if (IsKeyPressed(KEY_R)) {
        if (networkRole != NetworkRole::NONE) {
            networkManager.Shutdown();
            networkRole = NetworkRole::NONE;
        }
        ResetGame();
        currentState = GameState::MENU;
    }
}

void Game::DrawPlaying() {
    if (!ball || !paddle1) return;
    
    ball->Draw();
    paddle1->Draw();
    if (paddle2) paddle2->Draw();
    for (auto& brick : bricks) brick.Draw();
    for (auto& p : powerups) p.Draw();
    particles.Draw();
    
    if (networkRole == NetworkRole::SERVER) {
        DrawText(TextFormat("Score: %d", score1), 10, 10, 20, BLACK);
        DrawText(TextFormat("Lives: %d", lives1), 10, 35, 20, BLACK);
        DrawText("SERVER", screenWidth - 80, 10, 20, BLUE);
    } else if (networkRole == NetworkRole::CLIENT) {
        DrawText(TextFormat("Your Score: %d", score2), 10, 10, 20, BLACK);
        DrawText(TextFormat("Your Lives: %d", lives2), 10, 35, 20, BLACK);
        DrawText("CLIENT", screenWidth - 80, 10, 20, GREEN);
    } else {
        DrawText(TextFormat("Score: %d", score1), 10, 10, 20, BLACK);
        DrawText(TextFormat("Lives: %d", lives1), 10, 35, 20, BLACK);
    }
    
    DrawText("P: pause", screenWidth - 80, screenHeight - 25, 15, DARKGRAY);
}

void Game::DrawMenu() {
    DrawText("BREAKOUT - MULTIPLAYER", screenWidth / 2 - 180, screenHeight / 2 - 80, 30, BLUE);
    DrawText("ENTER: single player", screenWidth / 2 - 120, screenHeight / 2 - 20, 20, DARKGRAY);
    DrawText("S: start as SERVER", screenWidth / 2 - 120, screenHeight / 2 + 20, 20, DARKGRAY);
    DrawText("C: connect as CLIENT", screenWidth / 2 - 120, screenHeight / 2 + 60, 20, DARKGRAY);
}

void Game::DrawNetworkWait() {
    DrawText("Waiting for connection...", screenWidth / 2 - 150, screenHeight / 2, 25, BLUE);
    if (networkRole == NetworkRole::SERVER) {
        DrawText("Server mode - waiting for client", screenWidth / 2 - 170, screenHeight / 2 + 50, 20, DARKGRAY);
    } else {
        DrawText("Client mode - connecting to server", screenWidth / 2 - 170, screenHeight / 2 + 50, 20, DARKGRAY);
    }
    DrawText("ESC to cancel", screenWidth / 2 - 80, screenHeight / 2 + 100, 15, RED);
}

void Game::DrawPaused() {
    DrawRectangle(0, 0, screenWidth, screenHeight, {0, 0, 0, 150});
    DrawText("PAUSED", screenWidth / 2 - 70, screenHeight / 2, 40, WHITE);
    DrawText("P to resume", screenWidth / 2 - 60, screenHeight / 2 + 50, 20, WHITE);
}

void Game::DrawGameOver() {
    DrawRectangle(0, 0, screenWidth, screenHeight, {0, 0, 0, 200});
    
    bool win = true;
    for (auto& brick : bricks) {
        if (brick.IsActive()) {
            win = false;
            break;
        }
    }
    
    if (win) {
        DrawText("YOU WIN!", screenWidth / 2 - 70, screenHeight / 2 - 30, 40, GREEN);
    } else {
        DrawText("GAME OVER", screenWidth / 2 - 80, screenHeight / 2 - 30, 40, RED);
    }
    DrawText(TextFormat("Final Score: %d", score1), screenWidth / 2 - 90, screenHeight / 2 + 20, 25, WHITE);
    DrawText("R to return", screenWidth / 2 - 60, screenHeight / 2 + 70, 20, LIGHTGRAY);
}

void Game::Init() {
    LoadConfig(configPath);
    
    InitWindow(screenWidth, screenHeight, "Breakout - Multiplayer");
    
    ball = new Ball(Vector2{(float)screenWidth / 2.0f, (float)screenHeight - 100.0f}, 
                    Vector2{2, -2}, 10.0f);
    paddle1 = new Paddle((float)screenWidth / 2.0f - 50.0f, 550.0f, 100.0f, 20.0f);
    paddle1->SetScreenWidth(screenWidth);
    
    paddle2 = new Paddle((float)screenWidth / 2.0f - 50.0f, 530.0f, 100.0f, 20.0f);
    paddle2->SetScreenWidth(screenWidth);
    
    originalPaddleWidth = paddle1->GetWidth();
    
    InitBricks();
    SetTargetFPS(60);
}

void Game::Update() {
    networkManager.HostService();
    
    switch (currentState) {
        case GameState::MENU:
            UpdateMenu();
            break;
        case GameState::PLAYING:
            UpdatePlaying();
            break;
        case GameState::PAUSED:
            UpdatePaused();
            break;
        case GameState::GAMEOVER:
            UpdateGameOver();
            break;
        case GameState::NETWORK_WAIT:
            UpdateNetworkWait();
            break;
    }
    
    if (currentState == GameState::PLAYING && IsKeyPressed(KEY_P)) {
        currentState = GameState::PAUSED;
    }
}

void Game::Draw() {
    BeginDrawing();
    ClearBackground(RAYWHITE);
    
    DrawRectangle(0, 0, 5, screenHeight, GRAY);
    DrawRectangle(screenWidth - 5, 0, 5, screenHeight, GRAY);
    DrawRectangle(0, 0, screenWidth, 5, GRAY);
    DrawRectangle(0, screenHeight - 5, screenWidth, 5, GRAY);
    
    switch (currentState) {
        case GameState::MENU:
            DrawMenu();
            break;
        case GameState::PLAYING:
            DrawPlaying();
            break;
        case GameState::PAUSED:
            DrawPlaying();
            DrawPaused();
            break;
        case GameState::GAMEOVER:
            DrawGameOver();
            break;
        case GameState::NETWORK_WAIT:
            DrawNetworkWait();
            break;
    }
    
    EndDrawing();
}

void Game::Shutdown() {
    if (ball) {
        delete ball;
        ball = nullptr;
    }
    if (paddle1) {
        delete paddle1;
        paddle1 = nullptr;
    }
    if (paddle2) {
        delete paddle2;
        paddle2 = nullptr;
    }
    bricks.clear();
    powerups.clear();
    networkManager.Shutdown();
}