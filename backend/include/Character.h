#pragma once
#include <map>
#include <string>
#include <vector>
#include <memory>
#include "Effect.h"
#include "Ability.h"

static constexpr int MAX_ABILITIES = 5;

class Character {
private:
    std::string name;
    int hp;
    int maxHp;
    int baseDamage;
    int stamina;
    int maxStamina;
    int staminaRegen;

    std::vector<int> abilityIds;
    std::map<int, int> abilityCooldowns;
    std::vector<std::unique_ptr<Effect>> activeEffects;
    bool stunnedThisTurn = false;

public:
    Character(std::string name, int maxHp, int baseDamage, int maxStamina, int staminaRegen);
    virtual ~Character() = default;
    Character(Character&&) noexcept = default;
    Character& operator=(Character&&) noexcept = default;

    // Стан та ресурси
    bool isAlive() const;
    bool canUse(const Ability& ability) const;
    void spendStamina(int amount);
    void triggerCooldown(const Ability& ability);
    int getAbilityCooldown(int abilityId) const;
    bool isAbilityOnCooldown(int abilityId) const;

    // Бойові дії
    void takeDamage(int amount);
    void heal(int amount);
    float getDamageMultiplier() const;

    // Ефекти та хід
    void addEffect(std::unique_ptr<Effect> effect);
    void startTurn();
    bool isStunned() const;
    bool hasEffect(EffectType type) const;
    void reduceHarmfulEffects(int turns = 1);
    const std::vector<std::unique_ptr<Effect>>& getActiveEffects() const;

    // Здібності
    bool learnAbility(int abilityId);
    const std::vector<int>& getAbilityIds() const;
    bool hasAbility(int abilityId) const;

    // Геттери для інтерфейсу та бою
   const std::string& getName() const;
    int getHp() const;
    int getMaxHp() const;
    int getBaseDamage() const;
    int getStamina() const;
    int getMaxStamina() const;
};