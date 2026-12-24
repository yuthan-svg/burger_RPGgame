#pragma once
#include <algorithm>
#include <stdexcept>

class Character;

enum class EffectType {
    Poison,
    Burn,
    Regen,
    Stun,
    Bleed
};

class Effect {
protected:
    int power;         // рівень/сила ефекту (>= 1)
    int remaining;     // скільки ходів ще лишилось діяти

public:
    Effect(int power, int duration);
    virtual ~Effect() = default;

    // Кожен нащадок реалізує по-своєму
    virtual void onTurnStart(Character& target) = 0;
    virtual void dependenceOnPower() = 0; // перераховує параметри ефекту залежно від power
    virtual EffectType getType() const = 0;
    virtual bool isHarmful() const;       // true для негативних ефектів, false для Regen

    int getRemaining() const;
    int getPower() const;
    void setPower(int newPower);
    void refresh(int newDuration);
    void reduceRemaining(int turns = 1);
    bool isExpired() const;
};