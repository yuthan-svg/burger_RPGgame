#include "BleedEffect.h"
#include "Character.h"

BleedEffect::BleedEffect(int power, int duration)
    : Effect(power, duration),
      damage(0),
      weakness(0.0f)
{
    dependenceOnPower();
}

void BleedEffect::dependenceOnPower() {
    damage = 4 + power * 2;
    weakness = std::min(0.5f, 0.15f * power);
}

void BleedEffect::onTurnStart(Character& target) {
    remaining -= 1;
    target.takeDamage(damage);
}

EffectType BleedEffect::getType() const {
    return EffectType::Bleed;
}

int BleedEffect::getDamage() const {
    return damage;
}

float BleedEffect::getWeakness() const {
    return weakness;
}
