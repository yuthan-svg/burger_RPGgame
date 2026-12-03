#include "PoisonEffect.h"
#include "Character.h"
#include <algorithm>

PoisonEffect::PoisonEffect(int power, float duration, float tickInterval) :
	Effect(power, duration, tickInterval) {}

void PoisonEffect::update(float dt, Character& target) {
	remaining -= dt;
	accumulated += dt;
	int maxSafe;
	while (accumulated >= tickInterval) {
		int maxSafe = target.getHp() - 1;
		if (maxSafe > 0) {
			target.takeDamage(std::min(maxSafe, power));
		}
		accumulated -= tickInterval;
	}
}
