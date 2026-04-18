#ifndef IPOWERUPEFFECT_H
#define IPOWERUPEFFECT_H

#include "Paddle.h"

class IPowerUpEffect {
public:
    virtual ~IPowerUpEffect() {}
    virtual void Apply(Paddle& paddle, int& lives) = 0;
    virtual void Remove(Paddle& paddle) = 0;
};

#endif
