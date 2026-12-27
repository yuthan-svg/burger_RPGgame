#include "Character.h"
#include <stdexcept>
#include <algorithm>
#include "AbilityDatabase.h"
#include "PoisonEffect.h"
#include "BleedEffect.h"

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
	return stamina >= ability.getStaminaCost() && !isAbilityOnCooldown(ability.getId());
}

void Character::triggerCooldown(const Ability& ability) {
	if (ability.getCooldown() > 0) {
		abilityCooldowns[ability.getId()] = ability.getCooldown();
	}
}

int Character::getAbilityCooldown(int abilityId) const {
	auto it = abilityCooldowns.find(abilityId);
	return (it != abilityCooldowns.end()) ? it->second : 0;
}

bool Character::isAbilityOnCooldown(int abilityId) const {
	return getAbilityCooldown(abilityId) > 0;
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
		} else if (const auto* bleed = dynamic_cast<const BleedEffect*>(effect.get())) {
			multiplier -= bleed->getWeakness();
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
	stunnedThisTurn = false;
	if (!isAlive()) {
		return;
	}

	// Перевіряємо, чи був персонаж під ефектом Stun на початок ходу
	for (const auto& effect : activeEffects) {
		if (effect && effect->getType() == EffectType::Stun && !effect->isExpired()) {
			stunnedThisTurn = true;
			break;
		}
	}

	stamina = std::min(maxStamina, stamina + staminaRegen);

	// Зменшуємо кулдауни всіх здібностей на 1 хід
	for (auto it = abilityCooldowns.begin(); it != abilityCooldowns.end(); ) {
		it->second -= 1;
		if (it->second <= 0) {
			it = abilityCooldowns.erase(it);
		} else {
			++it;
		}
	}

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
	return stunnedThisTurn || hasEffect(EffectType::Stun);
}

bool Character::hasEffect(EffectType type) const {
	for (const auto& effect : activeEffects) {
		if (effect && effect->getType() == type && !effect->isExpired()) {
			return true;
		}
	}
	return false;
}

void Character::reduceHarmfulEffects(int turns) {
	for (auto& effect : activeEffects) {
		if (effect && effect->isHarmful()) {
			effect->reduceRemaining(turns);
		}
	}
	activeEffects.erase(
		std::remove_if(activeEffects.begin(), activeEffects.end(),
			[](const std::unique_ptr<Effect>& e) { return e->isExpired(); }),
		activeEffects.end()
	);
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

	// Ультимативна здібність (Level3) завжди ставиться останньою в списку
	std::stable_partition(abilityIds.begin(), abilityIds.end(), [](int id) {
		return AbilityDatabase::getById(id).getWordLevel() != WordDifficulty::Level3;
	});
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
