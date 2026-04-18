#ifndef PADDLE_H
#define PADDLE_H

#include "raylib.h"

class Paddle {
private:
    Rectangle rect;
    int screenWidth;
public:
    Paddle(float x, float y, float w, float h);
    void Draw();
    void MoveLeft(float speed);
    void MoveRight(float speed);
    float GetX() { return rect.x; }
    float GetY() { return rect.y; }
    float GetWidth() { return rect.width; }
    float GetHeight() { return rect.height; }
    void SetWidth(float w);
    void SetX(float x);
    void SetScreenWidth(int width) { screenWidth = width; }
};

#endif
