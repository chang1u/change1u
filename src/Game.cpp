#include "Game.h"
#include <nlohmann/json.hpp>
#include <fstream>

using json = nlohmann::json;

Game::Game() {
    screenWidth = 800;
    screenHeight = 600;
    ball = nullptr;
    paddle = nullptr;
    currentState = GameState::MENU;
    lives = 3;
    score = 0;
    configPath = "config.json";
    powerUpSpawnChance = 0.3f;
    powerUpDuration = 600;
    originalPaddleWidth = 100;
}

Game::~Game() {
    delete ball;
    delete paddle;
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
    
    Color rowColors[] = {RED, YELLOW, GREEN};
    
    for (int row = 0; row < brickRows && row < 3; row++) {
        for (int col = 0; col < brickCols; col++) {
            float x = startX + col * (brickWidth + brickSpacing);
            float y = brickStartY + row * (brickHeight + brickSpacing);
            bricks.emplace_back(x, y, brickWidth, brickHeight, rowColors[row % 3]);
        }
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
        if (paddle->GetWidth() < originalPaddleWidth * 1.8f) {
            paddle->SetWidth(paddle->GetWidth() * 1.3f);
            activeEffects["ExpandPaddle"] = true;
            effectTimers["ExpandPaddle"] = powerUpDuration;
        }
    }
    else if (type == "ShrinkPaddle") {
        if (paddle->GetWidth() > originalPaddleWidth * 0.5f) {
            paddle->SetWidth(paddle->GetWidth() * 0.7f);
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
                paddle->SetWidth(originalPaddleWidth);
            }
            else if (it->first == "ShrinkPaddle") {
                paddle->SetWidth(originalPaddleWidth);
            }
            activeEffects.erase(it->first);
            it = effectTimers.erase(it);
        } else {
            ++it;
        }
    }
}

void Game::CheckCollisions() {
    if (!ball || !paddle) return;
    
    Rectangle paddleRect = { paddle->GetX(), paddle->GetY(), paddle->GetWidth(), paddle->GetHeight() };
    if (CheckCollisionCircleRec(ball->GetPosition(), ball->GetRadius(), paddleRect)) {
        Vector2 speed = ball->GetSpeed();
        speed.y *= -1;
        ball->SetSpeed(speed);
        
        Vector2 pos = ball->GetPosition();
        pos.y = paddleRect.y - ball->GetRadius();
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
    
    for (auto it = powerups.begin(); it != powerups.end();) {
        if (CheckCollisionRecs(paddleRect, it->rect)) {
            ApplyPowerUp(*it);
            it = powerups.erase(it);
        } else {
            ++it;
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
    originalPaddleWidth = 100;
    activeEffects.clear();
    effectTimers.clear();
    powerups.clear();
    InitBricks();
    if (ball) {
        ball->SetPosition({(float)screenWidth / 2.0f, (float)screenHeight - 100.0f});
        ball->SetSpeed({2, -2});
    }
    if (paddle) {
        paddle->SetWidth(originalPaddleWidth);
        paddle->SetX((float)screenWidth / 2.0f - originalPaddleWidth / 2.0f);
    }
}

void Game::UpdatePlaying() {
    if (!ball || !paddle) return;
    
    ball->Move();
    ball->BounceEdge(screenWidth, screenHeight);
    
    if (IsKeyDown(KEY_LEFT)) paddle->MoveLeft(5);
    if (IsKeyDown(KEY_RIGHT)) paddle->MoveRight(5);
    
    for (auto it = powerups.begin(); it != powerups.end();) {
        it->Update();
        if (!it->IsAlive()) {
            it = powerups.erase(it);
        } else {
            ++it;
        }
    }
    
    particles.Update();
    CheckCollisions();
    CheckGameOver();
    UpdateEffects();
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

void Game::DrawPlaying() {
    if (ball) ball->Draw();
    if (paddle) paddle->Draw();
    for (auto& brick : bricks) brick.Draw();
    for (auto& p : powerups) p.Draw();
    particles.Draw();
    
    DrawText(TextFormat("Score: %d", score), 10, 10, 20, BLACK);
    DrawText(TextFormat("Lives: %d", lives), 10, 35, 20, BLACK);
    DrawText("Press P to pause", screenWidth - 150, 10, 15, DARKGRAY);
}

void Game::DrawMenu() {
    DrawText("BREAKOUT", screenWidth / 2 - 100, screenHeight / 2 - 60, 40, BLUE);
    DrawText("Press ENTER to start", screenWidth / 2 - 130, screenHeight / 2, 25, DARKGRAY);
    DrawText("Press ESC to quit", screenWidth / 2 - 100, screenHeight / 2 + 40, 20, DARKGRAY);
}

void Game::DrawPaused() {
    DrawRectangle(0, 0, screenWidth, screenHeight, {0, 0, 0, 150});
    DrawText("PAUSED", screenWidth / 2 - 70, screenHeight / 2, 40, WHITE);
    DrawText("Press P to resume", screenWidth / 2 - 100, screenHeight / 2 + 50, 20, WHITE);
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
    DrawText("Press R to return to menu", screenWidth / 2 - 150, screenHeight / 2 + 70, 20, LIGHTGRAY);
}

void Game::Init() {
    InitWindow(screenWidth, screenHeight, "Breakout");
    LoadConfig(configPath);
    
    CloseWindow();
    InitWindow(screenWidth, screenHeight, "Breakout");
    
    ball = new Ball(Vector2{(float)screenWidth / 2.0f, (float)screenHeight - 100.0f}, Vector2{2, -2}, 10.0f);
    paddle = new Paddle((float)screenWidth / 2.0f - 50.0f, 550.0f, 100.0f, 20.0f);
    paddle->SetScreenWidth(screenWidth); 
    originalPaddleWidth = paddle->GetWidth();
    
    InitBricks();
    SetTargetFPS(60);
}

void Game::Update() {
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
    }
    
    EndDrawing();
}

void Game::Shutdown() {
    delete ball;
    delete paddle;
    bricks.clear();
    powerups.clear();
}
