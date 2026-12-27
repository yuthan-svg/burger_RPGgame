#include "AttackAbility.h"
#include "Character.h"
#include <algorithm>

AttackAbility::AttackAbility(int id,
                             std::string name,
                             std::string word,
                             int power,
                             int staminaCost,
                             WordDifficulty wordLevel,
                             std::vector<EffectInfo> appliedEffect,
                             bool upgradesEnemyWords,
                             bool swapsEnemyWords)
    : Ability(id, std::move(name), std::move(word), power, staminaCost,
              wordLevel, std::move(appliedEffect), upgradesEnemyWords, swapsEnemyWords) {}

void AttackAbility::use(Character& user, Character& target, float damageReduction) const {
    float clampedReduction = std::clamp(damageReduction, 0.0f, 1.0f);
    float rawDamage = (user.getBaseDamage() + getPower()) * user.getDamageMultiplier();
    int totalDamage = std::max(0, static_cast<int>(rawDamage * (1.0f - clampedReduction)));
    target.takeDamage(totalDamage);
    applyEffectsTo(target);
}

std::unique_ptr<Ability> AttackAbility::cloneWeakened(int newId) const {
    int weakPower = std::max(1, static_cast<int>(power * 0.65f));
    return std::make_unique<AttackAbility>(
        newId, name, word, weakPower, staminaCost, wordLevel,
        makeWeakenedEffects(), upgradesEnemyWords, swapsEnemyWords);
}
