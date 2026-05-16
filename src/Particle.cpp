#include "Particle.h"
#include <cmath>

Particle::Particle() {
    position = {0,0};
    velocity = {0,0};
    color = WHITE;
    size = 1.0f;
    life = 0;
    maxLife = 0;
    alive = false;
}

void Particle::Reset(float x, float y, float vx, float vy, Color c, float s, int l) {
    position = { x, y };
    velocity = { vx, vy };
    color = c;
    size = s;
    life = l;
    maxLife = l;
    alive = true;
}

bool Particle::Update() {
    if (!alive) return false;
    position.x += velocity.x;
    position.y += velocity.y;
    velocity.y += 0.2f;
    life--;

    float alpha = (float)life / (float)maxLife;
    if (alpha < 0) alpha = 0;
    color.a = (unsigned char)(alpha * 255);

    if (life <= 0) {
        alive = false;
        return false;
    }
    return true;
}

void Particle::Draw() {
    if (!alive) return;
    DrawCircleV(position, size, color);
}

ParticleSystem::ParticleSystem() {
    pool.reserve(512);
    activeCount = 0;
}

void ParticleSystem::Emit(float x, float y, Color color, int count) {
    for (int i = 0; i < count; i++) {
        float angle = (float)(rand() % 360) * 3.14159f / 180.0f;
        float speed = (float)(rand() % 5 + 2);
        float vx = cos(angle) * speed;
        float vy = sin(angle) * speed;
        float sz = (float)(rand() % 3 + 2);
        int life = rand() % 30 + 20;

        if (!freeIndices.empty()) {
            int idx = freeIndices.back();
            freeIndices.pop_back();
            pool[idx].Reset(x, y, vx, vy, color, sz, life);
        } else {
            Particle p;
            p.Reset(x, y, vx, vy, color, sz, life);
            pool.push_back(p);
        }
    }
}

void ParticleSystem::Update() {
    for (size_t i = 0; i < pool.size(); ++i) {
        if (pool[i].alive) {
            if (!pool[i].Update()) {
                // became dead
                freeIndices.push_back((int)i);
            }
        }
    }
}

void ParticleSystem::Draw() {
    for (auto &p : pool) p.Draw();
}
