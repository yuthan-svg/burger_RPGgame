#pragma once
#include "Effect.h"

class BleedEffect : public Effect {
private:
    int damage;
    float weakness; // зниження урону цілі (як слабкість від кровотечі)

public:
    BleedEffect(int power, int duration);
    void onTurnStart(Character& target) override;
    void dependenceOnPower() override;
    EffectType getType() const override;

    int getDamage() const;
    float getWeakness() const;
};
