#pragma once
#include "AIStrategy.h"
#include "Effect.h"

class BossAI : public AIStrategy {
private:
    bool opponentHasEffect(const Character& opponent, EffectType type) const;

public:
    AIDecision chooseAction(const Character& self, const Character& opponent) const override;
    float rollDefenseReduction() const override;
};
