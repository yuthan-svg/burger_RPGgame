#include "Effect.h"
#include <stdexcept>

Effect::Effect(int power, float duration, float tickInterval)
    : power(power),
    tickInterval(tickInterval),
    remaining(duration),
    accumulated(0.0f)
{
    if (tickInterval <= 0.0f) {
        throw std::invalid_argument("Effect: tickInterval must be > 0");
    }
    if (power <= 0) {
        throw std::invalid_argument("Effect: power must be > 0");
    }
}

bool Effect::isExpired() const {
    return remaining <= 0.0f;
}