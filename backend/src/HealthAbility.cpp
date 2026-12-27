#include "HealthAbility.h"
#include "Character.h"

HealthAbility::HealthAbility(int id,
                             std::string name,
                             std::string word,
                             int power,
                             int staminaCost,
                             WordDifficulty wordLevel,
                             std::vector<EffectInfo> appliedEffect)
    : Ability(id, std::move(name), std::move(word), power, staminaCost,
              wordLevel, std::move(appliedEffect)) {}

void HealthAbility::use(Character& user, Character& /*target*/, float /*damageReduction*/) const {
    if (getPower() > 0) {
        user.heal(getPower());
    }
    applyEffectsTo(user);
}

std::unique_ptr<Ability> HealthAbility::cloneWeakened(int newId) const {
    int weakPower = (power > 0) ? std::max(1, static_cast<int>(power * 0.65f)) : 0;
    return std::make_unique<HealthAbility>(
        newId, name, word, weakPower, staminaCost, wordLevel, makeWeakenedEffects());
}
