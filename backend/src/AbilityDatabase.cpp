#include "AbilityDatabase.h"


std::map<int, std::unique_ptr<Ability>> AbilityDatabase::allAbility;

void AbilityDatabase::init()
{
	if (!allAbility.empty()) {
		return;
	}

	add(std::make_unique<AttackAbility>(1, "attack", "attack", 10, 0,  std::vector<EffectInfo>{}));
	add(std::make_unique<AttackAbility>(2, "hot sauce", "hot sauce", 8, 25,
		std::vector<EffectInfo>{ { EffectType::Burn, 1, 3 } }));
	add(std::make_unique<AttackAbility>(3, "wasabi", "wasabi", 80, 25,
		std::vector<EffectInfo>{ { EffectType::Poison, 1, 3 } }));
	add(std::make_unique<HealthAbility>(4, "quick bite", "quick bite", 20, 20, std::vector<EffectInfo>{}));
	add(std::make_unique<AttackAbility>(5, "mega smash", "mega smash", 30, 45,
		std::vector<EffectInfo>{ { EffectType::Burn, 2, 2 } }, true));
}

const Ability& AbilityDatabase::getById(int id) 
{
	auto it = allAbility.find(id);
	if (it == allAbility.end() || it->second == nullptr) {
		throw std::out_of_range("No ability on this id");
	}
	
	return *(it->second);
}
// чи є здібність?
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


