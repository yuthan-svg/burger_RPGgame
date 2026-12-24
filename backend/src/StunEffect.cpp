#include "StunEffect.h"

StunEffect::StunEffect(int power, int duration)
    : Effect(power, duration)
{
    dependenceOnPower();
}

void StunEffect::dependenceOnPower() {
    // Якщо рівень ефекту вищий за 1, оглушення триває довше
    if (power > 1 && remaining < power) {
        remaining = power;
    }
}

void StunEffect::onTurnStart(Character& /*target*/) {
    remaining -= 1;
}

EffectType StunEffect::getType() const {
    return EffectType::Stun;
}
