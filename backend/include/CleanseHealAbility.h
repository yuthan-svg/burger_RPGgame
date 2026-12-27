#pragma once
#include "HealthAbility.h"

// Здібність другого Суші-помічника: лікує + зменшує негативні ефекти на 1 хід + дає захист на наступний удар
class CleanseHealAbility : public HealthAbility {
public:
    CleanseHealAbility(int id,
                       std::string name,
                       std::string word,
                       int power,
                       int staminaCost,
                       WordDifficulty wordLevel);

    void use(Character& user, Character& target, float damageReduction = 0.0f) const override;
    std::unique_ptr<Ability> cloneWeakened(int newId) const override;
};
