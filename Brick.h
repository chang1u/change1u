#ifndef BRICK_H
#define BRICK_H

#include "raylib.h"

class Brick {
private:
    Rectangle rect;
    bool active;
    Color color;      // 添加颜色成员变量
public:
    // 修改构造函数，增加颜色参数
    Brick(float x, float y, float w, float h, Color c);
    void Draw();
    bool IsActive() { return active; }
    void SetActive(bool a) { active = a; }
    Rectangle GetRect() { return rect; }
};

#endif