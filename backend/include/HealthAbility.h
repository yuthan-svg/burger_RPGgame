#pragma once
#include "Ability.h"

class HealthAbility : public Ability {
public:
    HealthAbility(int id,
                  std::string name,
                  std::string word,
                  int power,
                  int staminaCost,
                  WordDifficulty wordLevel,
                  std::vector<EffectInfo> appliedEffect);

    void use(Character& user, Character& target, float damageReduction = 0.0f) const override;
    std::unique_ptr<Ability> cloneWeakened(int newId) const override;
};
