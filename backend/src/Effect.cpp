#include "Effect.h"

Effect::Effect(int power, int duration)
    : power(power),
    remaining(duration)
{
    if (duration <= 0) {
        throw std::invalid_argument("Effect: duration must be > 0");
    }
    if (power < 0) {
        throw std::invalid_argument("Effect: power must be > 0 or 0");
    }
}
void Effect::refresh(int newDuration) {
    remaining = std::max(newDuration, remaining);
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