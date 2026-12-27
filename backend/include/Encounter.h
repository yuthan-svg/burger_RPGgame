#pragma once
#include <string>
#include <vector>
#include "Character.h"
#include "Ingredient.h"

// Описує одну точку (бій) на карті проходження
struct Encounter {
    int stageIndex = 0;
    std::string enemyName;
    std::string spriteKey;
    bool isBoss = false;

    int maxHp = 80;
    int baseDamage = 6;
    int maxStamina = 60;
    int staminaRegen = 15;
    std::vector<int> enemyAbilityIds;

    // Нагорода за перемогу (прокачка за моба АБО інгредієнт зі здібністю за боса)
    int bonusHp = 0;
    int bonusDamage = 0;
    Ingredient droppedIngredient;
    std::string rewardText;

    Character createEnemy() const;
};
