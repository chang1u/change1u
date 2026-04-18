#include "IPowerUpEffect.h"

class ExpandEffect : public IPowerUpEffect {
public:
    void Apply(Paddle& paddle, int& lives) override {
        paddle.SetWidth(paddle.GetWidth() * 1.5f);
    }
    void Remove(Paddle& paddle) override {
        paddle.SetWidth(paddle.GetWidth() / 1.5f);
    }
};

class ShrinkEffect : public IPowerUpEffect {
public:
    void Apply(Paddle& paddle, int& lives) override {
        paddle.SetWidth(paddle.GetWidth() * 0.7f);
    }
    void Remove(Paddle& paddle) override {
        paddle.SetWidth(paddle.GetWidth() / 0.7f);
    }
};

class LifeEffect : public IPowerUpEffect {
public:
    void Apply(Paddle& paddle, int& lives) override {
        lives++;
    }
    void Remove(Paddle& paddle) override {
    }
};
