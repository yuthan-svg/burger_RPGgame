#pragma once
#include "AIStrategy.h"

class SimpleAI : public AIStrategy {
public:
    AIDecision chooseAction(const Character& self, const Character& opponent) const override;
    float rollDefenseReduction() const override;
};
