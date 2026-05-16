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
    bool alive;

    Particle();
    void Reset(float x, float y, float vx, float vy, Color c, float s, int l);
    bool Update();
    void Draw();
};

class ParticleSystem {
private:
    std::vector<Particle> pool; // object pool
    std::vector<int> freeIndices;
    size_t activeCount; // not strictly required, but helps reserve
public:
    ParticleSystem();
    void Emit(float x, float y, Color color, int count);
    void Update();
    void Draw();
};

#endif
