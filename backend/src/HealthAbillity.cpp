#include "HealthAbillity.h"
#include "Character.h"

HealthAbillity::HealthAbillity(int id, std::string name, std::string word, int power, int staminaCost,
    std::vector<EffectInfo> appliedEffect)
    : Abillity(id, std::move(name), std::move(word), power, staminaCost, std::move(appliedEffect)) {}

void HealthAbillity::use(Character& user, Character& target) {
    user.heal(getPower());
}