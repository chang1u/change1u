#ifndef PARTICLE_H
#define PARTICLE_H

#include "raylib.h"
#include <vector>

struct Particle {
    Vector2 position;
    Vector2 velocity;
    Color color;
    float size;
    int life;
    int maxLife;
    
    Particle(float x, float y, float vx, float vy, Color c, float s, int l);
    bool Update();
    void Draw();
};

class ParticleSystem {
private:
    std::vector<Particle> particles;
public:
    void Emit(float x, float y, Color color, int count);
    void Update();
    void Draw();
};

#endif
