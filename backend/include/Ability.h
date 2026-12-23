#pragma once
#include <string>
#include <vector>
#include <memory>
#include "Effect.h"

class Character;

struct EffectInfo {
    EffectType type;
    int power;
    int duration;
};

class Ability {
protected:
    static constexpr float TIME_LIMIT = 5.0f;
    int id;
    std::string name;
    std::string word;
    int power;
    int staminaCost;
    float timeLimit;
    bool dynamicWord;
    std::vector<EffectInfo> appliedEffect;
    
    void applyEffectsTo(Character& target) const;

public:
    Ability(int id, std::string name, std::string word, int power, int staminaCost,
        std::vector<EffectInfo> appliedEffect, bool dynamicWord = false);

    // Метод виконує дію здібності (перевірку і зняття стаміни робить Battle)
    virtual void use(Character& user, Character& target, float damageReduction = 0.0f) const = 0;

    int getId() const;
    const std::string& getName() const;
    const std::string& getWord() const;
    int getStaminaCost() const;
    int getPower() const;
    float getTimeLimit() const;
    bool hasDynamicWord() const;
    const std::vector<EffectInfo>& getEffects() const;
    virtual ~Ability() = default;
};



