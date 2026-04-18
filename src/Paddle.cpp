#include "Paddle.h"

Paddle::Paddle(float x, float y, float w, float h) {
    rect = { x, y, w, h };
    screenWidth = 800;
}

void Paddle::Draw() {
    DrawRectangleRec(rect, BLUE);
}

void Paddle::MoveLeft(float speed) {
    rect.x -= speed;
    if (rect.x < 0) rect.x = 0;
}

void Paddle::MoveRight(float speed) {
    rect.x += speed;
    if (rect.x + rect.width > screenWidth)
        rect.x = screenWidth - rect.width;
}

void Paddle::SetWidth(float w) {
    float centerX = rect.x + rect.width / 2;
    rect.width = w;
    rect.x = centerX - w / 2;
    if (rect.x < 0) rect.x = 0;
    if (rect.x + rect.width > screenWidth)
        rect.x = screenWidth - rect.width;
}

void Paddle::SetX(float x) {
    rect.x = x;
    if (rect.x < 0) rect.x = 0;
    if (rect.x + rect.width > screenWidth)
        rect.x = screenWidth - rect.width;
}
