#pragma once
#include "Effect.h"

class BurnEffect : public Effect {
private:
	int damage;

public:
	BurnEffect(int power, int duration);
	void onTurnStart(Character& target) override;
	void dependenceOnPower() override;
	EffectType getType() const override;

	int getDamage() const;
};