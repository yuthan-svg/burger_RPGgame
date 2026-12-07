#include "Character.h"
#include <stdexcept>
#include <algorithm>
#include "AbillityDatabase.h"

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
bool Character::canUse(const Abillity& ability) const {
	return stamina >= ability.getStaminaCost();
}

void Character::spendStamina(int amount) {
	if (amount < 0) {
		throw std::out_of_range("spendStamina: amount must be > 0");
	}
	stamina = std::max(0, stamina - amount);
}

// Бойові дії
void Character::takeDamage(int amount) {
	if (amount < 0) {
		throw std::out_of_range("takeDamage: amount must be > 0");
	}
	hp = std::max(0, hp - amount);
}

void Character::heal(int amount) {
	if (amount < 0) {
		throw std::out_of_range("heal: amount must be > 0");
	}
	hp = std::min(maxHp, hp + amount);
}

// Ефекти та хід
void Character::addEffect(std::unique_ptr<Effect> effect) {
	activeEffects.push_back(std::move(effect));
	//Перевірити, чи вже є ефект того ж виду (Poison, Burn).
	//Якщо є, оновити таймер : remaining скинути до нової тривалості.
	//Якщо нема, push_back(std::move(effect)).
	//дописати class effect тоді дописувати цей блок, додати id в векотр персонажа
}
void Character::startTurn() {
	if (!isAlive()) {
		return;
	}

	stamina = std::min(maxStamina, stamina + staminaRegen);

	// Тут пізніше можна оновлювати ефекти та прибирати ті, у яких isExpired() == true
}

bool Character::isStunned() const {
	return false; // покашо поки нема ефекту stun
}

//Здібності
bool Character::learnAbility(int abilityId) {
	if (abillityIds.size() >= MAX_ABILITIES || !AbillityDatabase::exists(abilityId)) {
		return false;
	}
	if (hasAbility(abilityId)) {
		return false;
	}
	abillityIds.push_back(abilityId);
	return true;
}

bool Character::hasAbility(int abilityId) const {
	return std::find(abillityIds.begin(), abillityIds.end(), abilityId) != abillityIds.end();
}

//гетери
const std::vector<int>& Character::getAbilityIds() const {
	return abillityIds;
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
