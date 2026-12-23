#pragma once
#include <random>
#include <vector>

class Character;

struct AIDecision {
    int abilityId = -1;
    bool typingFailed = false;
};

class AIStrategy {
protected:
    static const int BASIC_ATTACK_ID = 1;
    mutable std::mt19937 rng;

    int randomInt(int minVal, int maxVal) const;
    bool rollChance(int percent) const;
    std::vector<int> getUsableAbilityIds(const Character& self) const;
    int findBasicAttackId(const std::vector<int>& usableIds) const;

public:
    AIStrategy();
    virtual ~AIStrategy() = default;

    // Вибір дії бота на його ході
    virtual AIDecision chooseAction(const Character& self, const Character& opponent) const = 0;
    // щит
    virtual float rollDefenseReduction() const = 0;
};
