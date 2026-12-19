#pragma once
#include <iostream>
#include "Ability.h"

class AttackAbility : public Ability {
public:
	AttackAbility(int id, std::string name, std::string word, int power, int staminaCost,
		std::vector<EffectInfo> appliedEffect);
	void use(Character& user, Character& target) override;
};
