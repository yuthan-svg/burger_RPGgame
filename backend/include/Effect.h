#pragma once
#include "Character.h"
class Character;

class Effect {
protected:
    int power;           // шкода за один удар
    float tickInterval;  // раз на скільки секунд спрацьовує
    float remaining;     // скільки секунд ще лишилось жити
    float accumulated;   // скільки часу пройшло з останнього удару

public:
    Effect(int power, float duration, float tickInterval);
    virtual ~Effect() = default;

    // Кожен нащадок реалізує по-своєму
    virtual void update(float dt, Character& target) = 0;

    bool isExpired() const;
};