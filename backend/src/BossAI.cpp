#include "BossAI.h"
#include "Character.h"
#include "AbilityDatabase.h"
#include "AttackAbility.h"
#include "HealthAbility.h"
#include "CleanseHealAbility.h"
#include <vector>

bool BossAI::opponentHasEffect(const Character& opponent, EffectType type) const {
    return opponent.hasEffect(type);
}

AIDecision BossAI::chooseAction(const Character& self, const Character& opponent) const {
    std::vector<int> usableIds = getUsableAbilityIds(self);

    if (usableIds.empty()) {
        return { -1, false };
    }

    // ==================== Лікування боса (35% шанс при HP <= 45%) ====================
    if (self.getHp() <= static_cast<int>(self.getMaxHp() * 0.45f) && rollChance(35)) {
        int bestHealId = -1;
        int bestHealScore = -1;
        for (int id : usableIds) {
            const Ability& ability = AbilityDatabase::getById(id);
            if (!dynamic_cast<const HealthAbility*>(&ability)) {
                continue;
            }
            // Не перенакладаємо Regen, якщо він вже висить на босі
            bool appliesRegen = false;
            for (const EffectInfo& eff : ability.getEffects()) {
                if (eff.type == EffectType::Regen) {
                    appliesRegen = true;
                }
            }
            if (appliesRegen && self.hasEffect(EffectType::Regen)) {
                continue;
            }

            int score = ability.getPower() + (appliesRegen ? 30 : 0);
            if (score > bestHealScore) {
                bestHealScore = score;
                bestHealId = id;
            }
        }
        if (bestHealId != -1) {
            return { bestHealId, false };
        }
    }
    // =================================================================================

    // Для Суші-помічника: якщо на босі є негативні ефекти і HP < 75%, 40% шанс застосувати Helper Roll
    bool hasHarmful = false;
    for (const auto& eff : self.getActiveEffects()) {
        if (eff && eff->isHarmful()) {
            hasHarmful = true;
            break;
        }
    }
    if (hasHarmful && self.getHp() <= static_cast<int>(self.getMaxHp() * 0.75f) && rollChance(40)) {
        for (int id : usableIds) {
            const Ability& ability = AbilityDatabase::getById(id);
            if (dynamic_cast<const CleanseHealAbility*>(&ability)) {
                return { id, false };
            }
        }
    }

    int basicAttackId = findBasicAttackId(usableIds);

    // 20% шанс зробити звичайну безкоштовну атаку
    if (basicAttackId != -1 && rollChance(20)) {
        return { basicAttackId, false };
    }

    // Якщо вистачає стаміни на Ультимативну здібність (Level3) — 60% шанс використати її одразу
    for (int id : usableIds) {
        const Ability& ability = AbilityDatabase::getById(id);
        if (ability.getWordLevel() == WordDifficulty::Level3 && rollChance(60)) {
            return { id, false };
        }
    }

    // Пріоритетно накладаємо ефект, якого ще немає на гравці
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

    // Інакше б'ємо найсильнішою доступною атакою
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

    if (self.getHp() < self.getMaxHp()) {
        return { usableIds.front(), false };
    }
    return { -1, false };
}

float BossAI::rollDefenseReduction() const {
    if (rollChance(35)) {
        return 0.25f;
    }
    return 0.0f;
}
