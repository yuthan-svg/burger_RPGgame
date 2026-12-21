#include "PoisonEffect.h"
#include "Character.h"
#include <algorithm>

PoisonEffect::PoisonEffect(int power, int duration):
	Effect(power, duration) {}

void PoisonEffect::onTurnStart(Character& target) {
	remaining -= 1;
		int maxSafe = target.getHp() - 1;
		if (maxSafe > 0) {
			target.takeDamage(std::min(maxSafe, power));
		}
}

EffectType PoisonEffect::getType() const{
	return EffectType::Poison;
}