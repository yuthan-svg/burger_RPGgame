#include "AttackAbility.h"
#include "Character.h"
#include <algorithm>

AttackAbility::AttackAbility(int id, std::string name, std::string word, int power, int staminaCost,
    float timeLimit, std::vector<EffectInfo> appliedEffect)
    : Ability(id, std::move(name), std::move(word), power, staminaCost, timeLimit, std::move(appliedEffect)) {}

void AttackAbility::use(Character& user, Character& target) const {
    int totalDamage = std::max(0, static_cast<int>((user.getBaseDamage() + getPower()) * user.getDamageMultiplier()));
    target.takeDamage(totalDamage);
    applyEffectsTo(target);
}