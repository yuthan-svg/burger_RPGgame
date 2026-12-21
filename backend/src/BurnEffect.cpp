#include "BurnEffect.h"


BurnEffect::BurnEffect(int power, int duration) :
	Effect(power, duration) {}

void BurnEffect::onTurnStart(Character& target) {
	remaining -= 1;
	int maxSafe = target.getHp() - 1;
	if (maxSafe > 0) {
		target.takeDamage(std::min(maxSafe, power));
	}
}

EffectType BurnEffect::getType() const {
	return EffectType::Burn;
}