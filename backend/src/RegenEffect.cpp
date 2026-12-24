#include "RegenEffect.h"
#include "Character.h"

RegenEffect::RegenEffect(int power, int duration)
    : Effect(power, duration),
      healAmount(0)
{
    dependenceOnPower();
}

void RegenEffect::dependenceOnPower() {
    // На рівні 1 лікує по 10 HP за раунд (як у боса Бургера)
    healAmount = power * 10;
}

void RegenEffect::onTurnStart(Character& target) {
    remaining -= 1;
    target.heal(healAmount);
}

EffectType RegenEffect::getType() const {
    return EffectType::Regen;
}

bool RegenEffect::isHarmful() const {
    return false;
}

int RegenEffect::getHealAmount() const {
    return healAmount;
}
