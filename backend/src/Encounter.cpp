#include "Encounter.h"

Character Encounter::createEnemy() const {
    Character enemy(enemyName, maxHp, baseDamage, maxStamina, staminaRegen);
    for (int id : enemyAbilityIds) {
        enemy.learnAbility(id);
    }
    return enemy;
}
