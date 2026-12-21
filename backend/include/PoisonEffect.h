#pragma once
#include "Effect.h"

class PoisonEffect : public Effect {
private:
	int damage;
	float weakness; // зниження шкоди цілі (наприклад, 0.1 = -10%)

public:
	PoisonEffect(int power, int duration);
	void onTurnStart(Character& target) override;
	void dependenceOnPower() override;
	EffectType getType() const override;

	int getDamage() const;
	float getWeakness() const;
};