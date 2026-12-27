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

std::unique_ptr<Ability> CleanseHealAbility::cloneWeakened(int newId) const {
    int weakPower = std::max(1, static_cast<int>(power * 0.65f));
    return std::make_unique<CleanseHealAbility>(newId, name, word, weakPower, staminaCost, wordLevel);
}
