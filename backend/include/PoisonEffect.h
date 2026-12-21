#pragma once
#include "Effect.h"

class PoisonEffect : public Effect {
public:
	PoisonEffect(int power, int duration);
	void onTurnStart(Character& target) override;
	EffectType getType() const override;
};