#include "Ability.h"
#include "Character.h"
#include "EffectFactory.h"
#include <stdexcept>

Ability::Ability(int id, std::string name,
    std::string word, int power,
    int staminaCost, float timeLimit,
    std::vector<EffectInfo> appliedEffect) :
    id(id),
    name(std::move(name)),
    word(std::move(word)),
    power(power),
    staminaCost(staminaCost),
    timeLimit(timeLimit),
    appliedEffect(std::move(appliedEffect))
{
    if (staminaCost < 0) {
        throw std::invalid_argument("Ability: staminaCost must be >= 0");
    }
    if (timeLimit <= 0.0f) {
        throw std::invalid_argument("Ability: timeLimit must be > 0");
    }
}

void Ability::applyEffectsTo(Character& target) const {
    for (const EffectInfo& info : appliedEffect) {
        target.addEffect(EffectFactory::create(info));
    }
}

const std::string& Ability::getName() const { return name; }
const std::string& Ability::getWord() const { return word; }
int Ability::getStaminaCost() const { return staminaCost; }
int Ability::getPower() const { return power; }
float Ability::getTimeLimit() const { return timeLimit; }
const std::vector<EffectInfo>& Ability::getEffects() const { return appliedEffect; }
int Ability::getId() const { return id; }






