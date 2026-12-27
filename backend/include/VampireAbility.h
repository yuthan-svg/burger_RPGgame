#pragma once
#include "AttackAbility.h"

// Атака з вампіризмом (ульта Хот-дога): б'є ворога і відновлює частину нанесеного урону
class VampireAbility : public AttackAbility {
private:
    float lifestealRatio;

public:
    VampireAbility(int id,
                   std::string name,
                   std::string word,
                   int power,
                   int staminaCost,
                   WordDifficulty wordLevel,
                   float lifestealRatio,
                   std::vector<EffectInfo> appliedEffect,
                   bool upgradesEnemyWords = false);

    void use(Character& user, Character& target, float damageReduction = 0.0f) const override;
    std::unique_ptr<Ability> cloneWeakened(int newId) const override;
};
