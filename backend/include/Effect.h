#pragma once
#include <algorithm>
#include "Character.h"
#include <stdexcept>

class Character;

enum class EffectType {
    Poison,
    Burn
};

class Effect {
protected:
    int power;
    int remaining;     // скільки секунд ще лишилось жити

public:
    Effect(int power, int duration);
    virtual ~Effect() = default;

    // Кожен нащадок реалізує по-своєму
    virtual void onTurnStart(Character& target) = 0;
    virtual void dependenceOnPower() = 0;
    virtual EffectType getType() const = 0;
    int getRemaining() const;
    int getPower() const;
    void refresh(int newDuration);
    bool isExpired() const;
     // шо змінюється коли змінюєть power
};