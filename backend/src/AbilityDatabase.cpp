#include "AbilityDatabase.h"


std::map<int, std::unique_ptr<Ability>> AbilityDatabase::allAbility;

void AbilityDatabase::init()
{
	add(std::make_unique<AttackAbility>(1, "attack", "attack", 10, 25, std::vector<EffectInfo>{}));
}

const Ability& AbilityDatabase::getById(int id) 
{
	auto it = allAbility.find(id);
	if (it == allAbility.end() || it->second == nullptr) {
		throw std::out_of_range("No ability on this id");
	}
	
	return *(it->second);
}

bool AbilityDatabase::exists(int id) {
	auto it = allAbility.find(id);
	return it != allAbility.end() && it->second != nullptr;
}

void AbilityDatabase::add(std::unique_ptr<Ability> ability)
{
	if (!ability) {
		throw std::invalid_argument("No ability");
	}
	int id = ability->getId();

	if (allAbility.find(id) != allAbility.end()) {
		throw std::invalid_argument("Ability with this id already exists");
	}
	allAbility.emplace(id, std::move(ability));
}


