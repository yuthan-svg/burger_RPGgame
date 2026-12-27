#pragma once
#include <map>
#include <memory>
#include <stdexcept>
#include "Ability.h"
#include "AttackAbility.h"
#include "HealthAbility.h"

class AbilityDatabase {
private:
	static std::map<int, std::unique_ptr<Ability>> allAbility;
public:
	static void add(std::unique_ptr<Ability> ability);
	static void init();
	static const Ability& getById(int id);
	static bool exists(int id);
	static int getWeakenedAbilityId(int originalId);
};
