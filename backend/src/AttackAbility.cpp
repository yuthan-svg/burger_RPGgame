#include "AttackAbility.h"
#include "Character.h"

AttackAbility::AttackAbility(int id, std::string name, std::string word, int power, int staminaCost,
    std::vector<EffectInfo> appliedEffect)
    : Ability(id, std::move(name), std::move(word), power, staminaCost, std::move(appliedEffect)) {}

void AttackAbility::use(Character& user, Character& target) { 
    target.takeDamage(getPower());
}