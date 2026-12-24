#include "Effect.h"

Effect::Effect(int power, int duration)
    : power(power),
    remaining(duration)
{
    if (duration <= 0) {
        throw std::invalid_argument("Effect: duration must be > 0");
    }
    if (power <= 0) {
        throw std::invalid_argument("Effect: power must be > 0");
    }
}

void Effect::setPower(int newPower) {
    if (newPower <= 0) {
        throw std::invalid_argument("Effect: power must be > 0");
    }
    power = newPower;
    dependenceOnPower();
}

bool Effect::isHarmful() const {
    return true;
}

void Effect::refresh(int newDuration) {
    remaining = std::max(newDuration, remaining);
}

void Effect::reduceRemaining(int turns) {
    if (turns > 0) {
        remaining = std::max(0, remaining - turns);
    }
}

int Effect::getRemaining() const {
    return remaining;
}

int Effect::getPower() const {
    return power;
}

bool Effect::isExpired() const {
    return remaining <= 0;
}