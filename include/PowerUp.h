#ifndef POWERUP_H
#define POWERUP_H

#include "raylib.h"
#include <string>

class PowerUp {
public:
    Rectangle rect;
    Color color;
    std::string type;
    bool active;
    int duration;
    int lifeTime;
    
    PowerUp(float x, float y, std::string t, Color c, int dur);
    void Update();
    void Draw();
    bool IsAlive() { return active; }
    std::string GetType() { return type; }
};

#endif
