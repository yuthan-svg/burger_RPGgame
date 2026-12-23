#include "AttackAbility.h"
#include "Character.h"
#include <algorithm>

AttackAbility::AttackAbility(int id, std::string name, std::string word, int power, int staminaCost,
    std::vector<EffectInfo> appliedEffect, bool dynamicWord)
    : Ability(id, std::move(name), std::move(word), power, staminaCost, std::move(appliedEffect), dynamicWord) {}

void AttackAbility::use(Character& user, Character& target, float damageReduction) const {
    float clampedReduction = std::clamp(damageReduction, 0.0f, 1.0f);
    float rawDamage = (user.getBaseDamage() + getPower()) * user.getDamageMultiplier();
    int totalDamage = std::max(0, static_cast<int>(rawDamage * (1.0f - clampedReduction)));
    target.takeDamage(totalDamage);
    applyEffectsTo(target);
}