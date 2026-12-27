#include "Ability.h"
#include "Character.h"
#include "EffectFactory.h"
#include <random>
#include <stdexcept>

Ability::Ability(int id,
                 std::string name,
                 std::string word,
                 int power,
                 int staminaCost,
                 WordDifficulty wordLevel,
                 std::vector<EffectInfo> appliedEffect,
                 bool upgradesEnemyWords,
                 bool swapsEnemyWords)
    : id(id),
      name(std::move(name)),
      word(std::move(word)),
      power(power),
      staminaCost(staminaCost),
      cooldown(wordLevel == WordDifficulty::Level3 ? ULTIMATE_COOLDOWN : 0),
      timeLimit(TIME_LIMIT),
      wordLevel(wordLevel),
      upgradesEnemyWords(upgradesEnemyWords),
      swapsEnemyWords(swapsEnemyWords),
      appliedEffect(std::move(appliedEffect))
{
    if (staminaCost < 0) {
        throw std::invalid_argument("Ability: staminaCost must be >= 0");
    }
    if (timeLimit <= 0.0f) {
        throw std::invalid_argument("Ability: timeLimit must be > 0");
    }
}

void Ability::applyEffectsTo(Character& target) const {
    static thread_local std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(1, 100);

    for (const EffectInfo& info : appliedEffect) {
        if (info.chancePercent <= 0) {
            continue;
        }
        if (info.chancePercent >= 100 || dist(rng) <= info.chancePercent) {
            target.addEffect(EffectFactory::create(info));
        }
    }
}

std::vector<EffectInfo> Ability::makeWeakenedEffects() const {
    std::vector<EffectInfo> weakened = appliedEffect;
    for (EffectInfo& eff : weakened) {
        if (eff.duration > 1) {
            eff.duration -= 1; // скорочуємо тривалість ефекту на 1 хід (мінімум 1)
        }
    }
    return weakened;
}

const std::string& Ability::getName() const { return name; }
const std::string& Ability::getWord() const { return word; }
int Ability::getStaminaCost() const { return staminaCost; }
int Ability::getPower() const { return power; }
int Ability::getCooldown() const { return cooldown; }
float Ability::getTimeLimit() const { return timeLimit; }
WordDifficulty Ability::getWordLevel() const { return wordLevel; }
bool Ability::doesUpgradeEnemyWords() const { return upgradesEnemyWords; }
bool Ability::doesSwapEnemyWords() const { return swapsEnemyWords; }
const std::vector<EffectInfo>& Ability::getEffects() const { return appliedEffect; }
int Ability::getId() const { return id; }
