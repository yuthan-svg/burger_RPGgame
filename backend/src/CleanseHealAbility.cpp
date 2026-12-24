#include "CleanseHealAbility.h"
#include "Character.h"

CleanseHealAbility::CleanseHealAbility(int id,
                                       std::string name,
                                       std::string word,
                                       int power,
                                       int staminaCost,
                                       WordDifficulty wordLevel)
    : HealthAbility(id, std::move(name), std::move(word), power, staminaCost, wordLevel, {}) {}

void CleanseHealAbility::use(Character& user, Character& target, float damageReduction) const {
    HealthAbility::use(user, target, damageReduction);
    user.reduceHarmfulEffects(1);
}
