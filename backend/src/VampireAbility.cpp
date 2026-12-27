#include "VampireAbility.h"
#include "Character.h"
#include <algorithm>

VampireAbility::VampireAbility(int id,
                               std::string name,
                               std::string word,
                               int power,
                               int staminaCost,
                               WordDifficulty wordLevel,
                               float lifestealRatio,
                               std::vector<EffectInfo> appliedEffect,
                               bool upgradesEnemyWords)
    : AttackAbility(id, std::move(name), std::move(word), power, staminaCost,
                    wordLevel, std::move(appliedEffect), upgradesEnemyWords, false),
      lifestealRatio(std::clamp(lifestealRatio, 0.0f, 1.0f)) {}

void VampireAbility::use(Character& user, Character& target, float damageReduction) const {
    int hpBefore = target.getHp();
    AttackAbility::use(user, target, damageReduction);
    int dealt = hpBefore - target.getHp();

    if (dealt > 0 && lifestealRatio > 0.0f) {
        int healAmount = std::max(1, static_cast<int>(dealt * lifestealRatio));
        user.heal(healAmount);
    }
}

std::unique_ptr<Ability> VampireAbility::cloneWeakened(int newId) const {
    int weakPower = std::max(1, static_cast<int>(power * 0.65f));
    float weakLifesteal = lifestealRatio * 0.7f;
    return std::make_unique<VampireAbility>(
        newId, name, word, weakPower, staminaCost, wordLevel,
        weakLifesteal, makeWeakenedEffects(), upgradesEnemyWords);
}
