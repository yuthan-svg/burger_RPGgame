#pragma once
#include "Abillity.h"

class HealthAbillity : public Abillity {
public:
	HealthAbillity(int id, std::string name, std::string word, int power, int staminaCost,
		std::vector<EffectInfo> appliedEffect);
	void use(Character& user, Character& target) override;
};