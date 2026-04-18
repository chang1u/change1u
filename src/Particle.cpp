#include "Particle.h"
#include <cmath>

Particle::Particle(float x, float y, float vx, float vy, Color c, float s, int l) {
    position = { x, y };
    velocity = { vx, vy };
    color = c;
    size = s;
    life = l;
    maxLife = l;
}

bool Particle::Update() {
    position.x += velocity.x;
    position.y += velocity.y;
    velocity.y += 0.2;
    life--;
    
    float alpha = (float)life / maxLife;
    color.a = (unsigned char)(alpha * 255);
    
    return life > 0;
}

void Particle::Draw() {
    DrawCircleV(position, size, color);
}

void ParticleSystem::Emit(float x, float y, Color color, int count) {
    for (int i = 0; i < count; i++) {
        float angle = (float)(rand() % 360) * 3.14159f / 180.0f;
        float speed = (float)(rand() % 5 + 2);
        float vx = cos(angle) * speed;
        float vy = sin(angle) * speed;
        float size = (float)(rand() % 3 + 2);
        int life = rand() % 30 + 20;
        particles.emplace_back(x, y, vx, vy, color, size, life);
    }
}

void ParticleSystem::Update() {
    for (auto it = particles.begin(); it != particles.end();) {
        if (!it->Update()) {
            it = particles.erase(it);
        } else {
            ++it;
        }
    }
}

void ParticleSystem::Draw() {
    for (auto& p : particles) {
        p.Draw();
    }
}
