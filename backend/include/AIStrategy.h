#pragma once
#include <random>

class Character;

struct AIDecision {
    int abilityId = -1;
    bool typingFailed = false;
};

class AIStrategy {
protected:
    mutable std::mt19937 rng;

    int randomInt(int minVal, int maxVal) const;
    bool rollChance(int percent) const;

public:
    AIStrategy();
    virtual ~AIStrategy() = default;

    // Вибір дії бота на його ході
    virtual AIDecision chooseAction(const Character& self, const Character& opponent) const = 0;
    // щит
    virtual float rollDefenseReduction() const = 0;
};
