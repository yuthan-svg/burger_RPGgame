#include "BurnEffect.h"
#include "Character.h"

BurnEffect::BurnEffect(int power, int duration)
	: Effect(power, duration),
	damage(0)
{
	dependenceOnPower();
}

void BurnEffect::dependenceOnPower() {
	damage = 4 + power * 3;
}

void BurnEffect::onTurnStart(Character& target) {
	remaining -= 1;
	target.takeDamage(damage);
}

EffectType BurnEffect::getType() const {
	return EffectType::Burn;
}

int BurnEffect::getDamage() const {
	return damage;
}