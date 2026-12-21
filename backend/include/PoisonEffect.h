#pragma once
#include "Effect.h"

class PoisonEffect : public Effect {
private:

public:
	PoisonEffect(int power, int duration);
	void onTurnStart(Character& target) override;
	EffectType getType() const override;
};