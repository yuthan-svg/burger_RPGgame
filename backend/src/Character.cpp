#include "Character.h"
#include <stdexcept>
#include <algorithm>
#include "AbilityDatabase.h"
#include "PoisonEffect.h"

Character::Character(std::string name, int maxHp, int baseDamage, int maxStamina, int staminaRegen)
	: name(std::move(name)),
	hp(maxHp),
	maxHp(maxHp),
	baseDamage(baseDamage),
	stamina(maxStamina),
	maxStamina(maxStamina),
	staminaRegen(staminaRegen)
	{}

// Стан та ресурси
bool Character::isAlive() const {
	return hp > 0;
}
bool Character::canUse(const Ability& ability) const {
	return stamina >= ability.getStaminaCost();
}

void Character::spendStamina(int amount) {
	if (amount < 0) {
		throw std::invalid_argument("spendStamina: amount must be >= 0");
	}
	stamina = std::max(0, stamina - amount);
}

// Бойові дії
void Character::takeDamage(int amount) {
	if (amount < 0) {
		throw std::invalid_argument("takeDamage: amount must be >= 0");
	}
	hp = std::max(0, hp - amount);
}

void Character::heal(int amount) {
	if (amount < 0) {
		throw std::invalid_argument("heal: amount must be >= 0");
	}
	hp = std::min(maxHp, hp + amount);
}

float Character::getDamageMultiplier() const {
	float multiplier = 1.0f;
	for (const auto& effect : activeEffects) {
		if (const auto* poison = dynamic_cast<const PoisonEffect*>(effect.get())) {
			multiplier -= poison->getWeakness();
		}
	}
	return std::max(0.2f, multiplier);
}

// Ефекти та хід
void Character::addEffect(std::unique_ptr<Effect> effect) {
	if (!effect) {
		return;
	}

	for (auto& existing : activeEffects) {
		if (existing->getType() == effect->getType()) {
			existing->refresh(effect->getRemaining());
			if (effect->getPower() > existing->getPower()) {
				existing->setPower(effect->getPower());
			}
			return;
		}
	}

	activeEffects.push_back(std::move(effect));
}

void Character::startTurn() {
	if (!isAlive()) {
		return;
	}

	stamina = std::min(maxStamina, stamina + staminaRegen);

	for (auto& effect : activeEffects) {
		effect->onTurnStart(*this);
		if (!isAlive()) {
			break;
		}
	}
	
	activeEffects.erase(
		std::remove_if(activeEffects.begin(), activeEffects.end(),
			[](const std::unique_ptr<Effect>& e) { return e->isExpired(); }),
		activeEffects.end()	
	);
}

bool Character::isStunned() const {
	return false; // покашо поки нема ефекту stun
}

const std::vector<std::unique_ptr<Effect>>& Character::getActiveEffects() const {
	return activeEffects;
}

//Здібності
bool Character::learnAbility(int abilityId) {
	if (abilityIds.size() >= MAX_ABILITIES || !AbilityDatabase::exists(abilityId)) {
		return false;
	}
	if (hasAbility(abilityId)) {
		return false;
	}
	abilityIds.push_back(abilityId);
	return true;
}

bool Character::hasAbility(int abilityId) const {
	return std::find(abilityIds.begin(), abilityIds.end(), abilityId) != abilityIds.end();
}

//гетери
const std::vector<int>& Character::getAbilityIds() const {
	return abilityIds;
}

const std::string& Character::getName() const {
	return name;
}

int Character::getHp() const {
	return hp;
}

int Character::getMaxHp() const {
	return maxHp;
}

int Character::getBaseDamage() const {
	return baseDamage;
}

int Character::getStamina() const {
	return stamina;
}

int Character::getMaxStamina() const {
	return maxStamina;
}
