#include "Ability.h"

Ability::Ability(int id, std::string name,
	std::string word, int power,
	int staminaCost,
	std::vector<EffectInfo> appliedEffect) :
	id(id),
	name(std::move(name)),
	word(std::move(word)),
	power(power),
	staminaCost(staminaCost),
	appliedEffect(std::move(appliedEffect)) {}

std::string Ability::getName() const { return name; }
std::string Ability::getWord() const { return word; }
int Ability::getStaminaCost() const { return staminaCost; }
int Ability::getPower() const { return power; }
const std::vector<EffectInfo>& Ability::getEffects() const { return appliedEffect; }
int Ability::getId() const { return id; }






