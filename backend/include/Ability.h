#pragma once
#include <string>
#include <vector>
#include <memory>
#include "Effect.h"
#include "WordBank.h"

class Character;

struct EffectInfo {
    EffectType type;
    int power;
    int duration;
    int chancePercent = 100; // шанс накладання ефекту у % (за замовчуванням 100%)
};

class Ability {
protected:
    static constexpr float TIME_LIMIT = 5.0f;
    static constexpr int ULTIMATE_COOLDOWN = 2; // раз на 2 ходи
    int id;
    std::string name;
    std::string word;
    int power;
    int staminaCost;
    int cooldown;
    float timeLimit;
    WordDifficulty wordLevel;
    bool upgradesEnemyWords; // ульта Хот-дога: робить слова ворога на +1 рівень важчими на 1 хід
    bool swapsEnemyWords;    // ульта Суші: міняє місцями слова здібностей ворога на 1 хід
    std::vector<EffectInfo> appliedEffect;

    void applyEffectsTo(Character& target) const;
    std::vector<EffectInfo> makeWeakenedEffects() const;

public:
    Ability(int id,
            std::string name,
            std::string word,
            int power,
            int staminaCost,
            WordDifficulty wordLevel,
            std::vector<EffectInfo> appliedEffect,
            bool upgradesEnemyWords = false,
            bool swapsEnemyWords = false);

    virtual void use(Character& user, Character& target, float damageReduction = 0.0f) const = 0;

    // Створює ослаблену копію здібності, коли герой краде її у боса
    virtual std::unique_ptr<Ability> cloneWeakened(int newId) const = 0;

    int getId() const;
    const std::string& getName() const;
    const std::string& getWord() const;
    int getStaminaCost() const;
    int getPower() const;
    int getCooldown() const;
    float getTimeLimit() const;
    WordDifficulty getWordLevel() const;
    bool doesUpgradeEnemyWords() const;
    bool doesSwapEnemyWords() const;
    const std::vector<EffectInfo>& getEffects() const;
    virtual ~Ability() = default;
};
