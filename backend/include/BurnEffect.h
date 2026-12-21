#pragma once
#include "Effect.h"

class BurnEffect : public Effect {
public:
	BurnEffect(int power, int duration);
	void onTurnStart(Character& target) override;
	EffectType getType() const override;
};