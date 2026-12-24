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
