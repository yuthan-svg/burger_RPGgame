#include "HealthAbility.h"
#include "Character.h"

HealthAbility::HealthAbility(int id, std::string name, std::string word, int power, int staminaCost,
    std::vector<EffectInfo> appliedEffect, bool dynamicWord)
    : Ability(id, std::move(name), std::move(word), power, staminaCost, std::move(appliedEffect), dynamicWord) {}

void HealthAbility::use(Character& user, Character& /*target*/, float /*damageReduction*/) const {
    user.heal(getPower());
    applyEffectsTo(user);
}