#pragma once
#include "Ability.h"

class AttackAbility : public Ability {
public:
	AttackAbility(int id, std::string name, std::string word, int power, int staminaCost,
		std::vector<EffectInfo> appliedEffect, bool dynamicWord = false);
	void use(Character& user, Character& target, float damageReduction = 0.0f) const override;
};
