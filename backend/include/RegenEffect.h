#pragma once
#include "Effect.h"

class RegenEffect : public Effect {
private:
    int healAmount;

public:
    RegenEffect(int power, int duration);
    void onTurnStart(Character& target) override;
    void dependenceOnPower() override;
    EffectType getType() const override;
    bool isHarmful() const override;

    int getHealAmount() const;
};
