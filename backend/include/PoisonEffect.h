#pragma once
#include "Effect.h"

class PoisonEffect : public Effect {
public:
	PoisonEffect(int power, float duration, float tickInterval);
	void update(float dt, Character& target) override;

};