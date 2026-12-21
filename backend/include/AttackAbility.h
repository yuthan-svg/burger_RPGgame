#pragma once
#include "Ability.h"

class AttackAbility : public Ability {
public:
	AttackAbility(int id, std::string name, std::string word, int power, int staminaCost,
		float timeLimit, std::vector<EffectInfo> appliedEffect);
	void use(Character& user, Character& target) const override;
};
