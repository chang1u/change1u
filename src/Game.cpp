#include "Game.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
#include <chrono>
#include "PerformanceTest.h"  // 性能测试类头文件



using json = nlohmann::json;

Game::Game() {
    screenWidth = 800;
    screenHeight = 600;
    ball = nullptr;
    paddle1 = nullptr;
    currentState = GameState::MENU;
    lives = 3;
    score = 0;
    configPath = "config.json";
    powerUpSpawnChance = 0.3f;
    powerUpDuration = 600;
    originalPaddleWidth = 100;
    useNewTextures = false;
    loadCancelled = false;
    loadingAnimationTime = 0;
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
    
    lives = config["game"]["initialLives"];
    
    if (config.contains("powerups")) {
        powerUpSpawnChance = config["powerups"]["spawnChance"];
        powerUpDuration = config["powerups"]["duration"];
    }
}

void Game::InitBricks() {
    bricks.clear();
    float totalWidth = brickCols * brickWidth + (brickCols - 1) * brickSpacing;
    float startX = ((float)screenWidth - totalWidth) / 2.0f;
    
    if (useNewTextures) {
        Color rowColors[] = {PURPLE, VIOLET, MAGENTA};
        for (int row = 0; row < brickRows && row < 3; row++) {
            for (int col = 0; col < brickCols; col++) {
                float x = startX + col * (brickWidth + brickSpacing);
                float y = brickStartY + row * (brickHeight + brickSpacing);
                bricks.emplace_back(x, y, brickWidth, brickHeight, rowColors[row % 3]);
            }
        }
    } else {
        Color rowColors[] = {RED, YELLOW, GREEN};
        for (int row = 0; row < brickRows && row < 3; row++) {
            for (int col = 0; col < brickCols; col++) {
                float x = startX + col * (brickWidth + brickSpacing);
                float y = brickStartY + row * (brickHeight + brickSpacing);
                bricks.emplace_back(x, y, brickWidth, brickHeight, rowColors[row % 3]);
            }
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
    
    for (auto& brick : bricks) {
        if (brick.IsActive()) {
            if (CheckCollisionCircleRec(ball->GetPosition(), ball->GetRadius(), brick.GetRect())) {
                brick.SetActive(false);
                score += 10;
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
        lives--;
        if (lives <= 0) {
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
    lives = 3;
    score = 0;
    useNewTextures = false;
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
        lives++;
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

void Game::UpdateLoading() {
    loadingAnimationTime += GetFrameTime();

    if (IsKeyPressed(KEY_ESCAPE)) {
        asyncLoader.CancelLoad();
        loadCancelled = true;
        currentState = GameState::PLAYING;
    }
}

void Game::UpdatePlaying() {
    if (!ball || !paddle1) return;
    
    if (IsKeyPressed(KEY_L) && asyncLoader.IsIdle()) {
        asyncLoader.StartLoad("level_texture_big.png");
        currentState = GameState::LOADING;
        return;
    }
    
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

void Game::UpdateMenu() {
    if (IsKeyPressed(KEY_ENTER)) {
        ResetGame();
        currentState = GameState::PLAYING;
    }
}

void Game::UpdatePaused() {
    if (IsKeyPressed(KEY_P)) {
        currentState = GameState::PLAYING;
    }
}

void Game::UpdateGameOver() {
    if (IsKeyPressed(KEY_R)) {
        ResetGame();
        currentState = GameState::MENU;
    }
}

void Game::DrawLoading() {
    DrawPlaying();
    
    DrawRectangle(0, 0, screenWidth, screenHeight, {0, 0, 0, 180});
    
    float angle = loadingAnimationTime * 360;
    int centerX = screenWidth / 2;
    int centerY = screenHeight / 2;
    
    for (int i = 0; i < 8; i++) {
        float a = angle + i * 45;
        float rad = a * 3.14159f / 180.0f;
        float x = centerX + cos(rad) * 30;
        float y = centerY + sin(rad) * 30;
        DrawCircle(x, y, 8, WHITE);
    }
    
    DrawText("LOADING...", centerX - 60, centerY - 60, 30, WHITE);
    DrawText("Press ESC to cancel", centerX - 110, centerY + 50, 20, LIGHTGRAY);
    DrawText("Loading new textures in background...", centerX - 150, centerY + 100, 15, GRAY);
    DrawText("Game is NOT frozen!", centerX - 100, centerY + 130, 15, GREEN);
}

void Game::DrawPlaying() {
    if (ball) ball->Draw();
    if (paddle1) paddle1->Draw();
    for (auto& brick : bricks) brick.Draw();
    for (auto& p : powerups) p.Draw();
    particles.Draw();
    
    DrawText(TextFormat("Score: %d", score), 10, 10, 20, BLACK);
    DrawText(TextFormat("Lives: %d", lives), 10, 35, 20, BLACK);
    DrawText("Press L to load new textures (async)", screenWidth - 250, 10, 15, DARKGRAY);
    
    if (useNewTextures) {
        DrawText("NEW TEXTURES LOADED!", screenWidth - 200, 35, 15, PURPLE);
    }
    
    DrawText("P: pause", screenWidth - 80, screenHeight - 25, 15, DARKGRAY);
    double fps = perfTest.GetFPS();
    double frameTime = perfTest.GetLastFrameTime();
    DrawText(TextFormat("FPS: %.1f", fps), 10, 60, 15, DARKGRAY);
    DrawText(TextFormat("Frame: %.2f ms", frameTime), 10, 80, 12, DARKGRAY);
}


void Game::DrawMenu() {
    DrawText("BREAKOUT - MULTITHREADING", screenWidth / 2 - 180, screenHeight / 2 - 80, 30, BLUE);
    DrawText("Press ENTER to start", screenWidth / 2 - 120, screenHeight / 2 - 20, 20, DARKGRAY);
    DrawText("In game: Press L to load new textures", screenWidth / 2 - 160, screenHeight / 2 + 30, 20, DARKGRAY);
    DrawText("The game stays responsive during loading!", screenWidth / 2 - 180, screenHeight / 2 + 70, 15, GREEN);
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
    DrawText(TextFormat("Final Score: %d", score), screenWidth / 2 - 90, screenHeight / 2 + 20, 25, WHITE);
    DrawText("R to return", screenWidth / 2 - 60, screenHeight / 2 + 70, 20, LIGHTGRAY);
}

void Game::Init() {
    LoadConfig(configPath);
    
    InitWindow(screenWidth, screenHeight, "Breakout - Multithreading Demo");
    
    ball = new Ball(Vector2{(float)screenWidth / 2.0f, (float)screenHeight - 100.0f}, 
                    Vector2{2, -2}, 10.0f);
    paddle1 = new Paddle((float)screenWidth / 2.0f - 50.0f, 550.0f, 100.0f, 20.0f);
    paddle1->SetScreenWidth(screenWidth);
    
    originalPaddleWidth = paddle1->GetWidth();
    
    InitBricks();
    SetTargetFPS(60);
}

void Game::Update() {
    asyncLoader.Update();
    if (asyncLoader.IsDone()) {
        LoadResult result = asyncLoader.GetResult();
        if (!loadCancelled && result.success) {
            std::cout << "加载成功！应用新纹理到砖块..." << std::endl;
            useNewTextures = true;
            InitBricks();
        }
        loadCancelled = false;
        if (currentState == GameState::LOADING) {
            currentState = GameState::PLAYING;
        }
    }
    perfTest.BeginFrame(); 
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
        case GameState::LOADING:
            UpdateLoading();
            break;
    }
    // perfTest.EndFrame() is moved to Draw() so the full frame time is measured.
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
        case GameState::LOADING:
            DrawLoading();
            break;
    }
    
    EndDrawing();
    perfTest.EndFrame();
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
    bricks.clear();
    powerups.clear();
    perfTest.PrintFinalReport();
}
