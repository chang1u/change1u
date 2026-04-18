#include "PowerUp.h"

PowerUp::PowerUp(float x, float y, std::string t, Color c, int dur) {
    rect = { x, y, 20, 20 };
    color = c;
    type = t;
    active = true;
    duration = dur;
    lifeTime = 0;
}

void PowerUp::Update() {
    rect.y += 2;
    lifeTime++;
    if (lifeTime > duration || rect.y > 600) {
        active = false;
    }
}

void PowerUp::Draw() {
    if (active) {
        DrawRectangleRec(rect, color);
        DrawRectangleLinesEx(rect, 1, WHITE);
    }
}
