#pragma once
#include "Ability.h"

class HealthAbility : public Ability {
public:
	HealthAbility(int id, std::string name, std::string word, int power, int staminaCost,
		float timeLimit, std::vector<EffectInfo> appliedEffect);
	void use(Character& user, Character& target, float damageReduction = 0.0f) const override;
};