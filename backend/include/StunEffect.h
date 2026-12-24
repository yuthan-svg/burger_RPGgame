#pragma once
#include "Effect.h"

class StunEffect : public Effect {
public:
    StunEffect(int power, int duration);
    void onTurnStart(Character& target) override;
    void dependenceOnPower() override;
    EffectType getType() const override;
};
