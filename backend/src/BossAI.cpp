#include "BossAI.h"
#include "Character.h"
#include "AbilityDatabase.h"
#include "AttackAbility.h"
#include "HealthAbility.h"
#include <vector>

bool BossAI::opponentHasEffect(const Character& opponent, EffectType type) const {
    for (const auto& effect : opponent.getActiveEffects()) {
        if (effect && effect->getType() == type) {
            return true;
        }
    }
    return false;
}

AIDecision BossAI::chooseAction(const Character& self, const Character& opponent) const {
    std::vector<int> usableIds;
    for (int id : self.getAbilityIds()) {
        if (!AbilityDatabase::exists(id)) {
            continue;
        }
        const Ability& ability = AbilityDatabase::getById(id);
        if (self.canUse(ability)) {
            usableIds.push_back(id);
        }
    }

    // Якщо стаміни не вистачає ні на одну здібність — пропускаємо хід для регену
    if (usableIds.empty()) {
        return { -1, false };
    }

    // 1. Якщо HP <= 40%, пріоритетно шукаємо найсильніше лікування
    if (self.getHp() <= static_cast<int>(self.getMaxHp() * 0.40f)) {
        int bestHealId = -1;
        int bestHealPower = -1;
        for (int id : usableIds) {
            const Ability& ability = AbilityDatabase::getById(id);
            if (dynamic_cast<const HealthAbility*>(&ability) && ability.getPower() > bestHealPower) {
                bestHealPower = ability.getPower();
                bestHealId = id;
            }
        }
        if (bestHealId != -1) {
            return { bestHealId, false };
        }
    }

    // Знаходимо безкоштовну базову атаку (staminaCost == 0), якщо вона є у персонажа
    int basicAttackId = -1;
    for (int id : usableIds) {
        const Ability& ability = AbilityDatabase::getById(id);
        if (dynamic_cast<const AttackAbility*>(&ability) && ability.getStaminaCost() == 0) {
            basicAttackId = id;
            break;
        }
    }

    // 20% шанс зробити звичайну безкоштовну атаку (щоб накопичити стаміну і не бути занадто передбачуваним)
    if (basicAttackId != -1 && rollChance(20)) {
        return { basicAttackId, false };
    }

    // 2. Пріоритетно накладаємо ефект (Burn/Poison), якого ще немає на гравці
    int bestEffectAttackId = -1;
    int bestEffectAttackPower = -1;
    for (int id : usableIds) {
        const Ability& ability = AbilityDatabase::getById(id);
        if (!dynamic_cast<const AttackAbility*>(&ability)) {
            continue;
        }
        bool appliesNewEffect = false;
        for (const EffectInfo& eff : ability.getEffects()) {
            if (!opponentHasEffect(opponent, eff.type)) {
                appliesNewEffect = true;
                break;
            }
        }
        if (appliesNewEffect && ability.getPower() > bestEffectAttackPower) {
            bestEffectAttackPower = ability.getPower();
            bestEffectAttackId = id;
        }
    }
    if (bestEffectAttackId != -1) {
        return { bestEffectAttackId, false };
    }

    // 3. Інакше б'ємо найсильнішою доступною атакою (якщо нема стаміни на спец-атаки — автоматично обере базову атаку з cost = 0)
    int bestAttackId = -1;
    int bestAttackPower = -1;
    for (int id : usableIds) {
        const Ability& ability = AbilityDatabase::getById(id);
        if (dynamic_cast<const AttackAbility*>(&ability) && ability.getPower() > bestAttackPower) {
            bestAttackPower = ability.getPower();
            bestAttackId = id;
        }
    }
    if (bestAttackId != -1) {
        return { bestAttackId, false };
    }

    // 4. Запасний варіант: якщо лишився тільки хіл і HP не повне — лікуємось, інакше економимо стаміну
    if (self.getHp() < self.getMaxHp()) {
        return { usableIds.front(), false };
    }
    return { -1, false };
}

float BossAI::rollDefenseReduction() const {
    // Бос захищається краще за моба: 35% шанс заблокувати 25% урону
    if (rollChance(35)) {
        return 0.25f;
    }
    return 0.0f;
}
