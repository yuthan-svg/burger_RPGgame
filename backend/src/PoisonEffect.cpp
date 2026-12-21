#include "PoisonEffect.h"
#include "Character.h"

PoisonEffect::PoisonEffect(int power, int duration)
	: Effect(power, duration),
	damage(0),
	weakness(0.0f)
{
	dependenceOnPower();
}

void PoisonEffect::dependenceOnPower() {
	damage = 3 + power * 2;
	weakness = std::min(0.5f, 0.1f * power);
}

void PoisonEffect::onTurnStart(Character& target) {
	remaining -= 1;
	int maxSafe = target.getHp() - 1;
	if (maxSafe > 0) {
		target.takeDamage(std::min(maxSafe, damage));
	}
}

EffectType PoisonEffect::getType() const {
	return EffectType::Poison;
}

int PoisonEffect::getDamage() const {
	return damage;
}

float PoisonEffect::getWeakness() const {
	return weakness;
}