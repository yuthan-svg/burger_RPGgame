#include "SimpleAI.h"
#include "Character.h"
#include "AbilityDatabase.h"
#include <vector>

AIDecision SimpleAI::chooseAction(const Character& self, const Character& opponent) const {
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

    // Не вистачає стаміни ні на що
    if (usableIds.empty()) {
        return { -1, false };
    }

    // 15% шанс, що слабкий ворог "не встиг надрукувати" здібність
    if (rollChance(15)) {
        return { -1, true };
    }

    // Знаходимо звичайну атаку (ID == 1 або перша доступна) і спец-здібність
    int basicAttackId = -1;
    std::vector<int> specialIds;

    for (int id : usableIds) {
        if (id == 1 && basicAttackId == -1) {
            basicAttackId = id;
        } else {
            specialIds.push_back(id);
        }
    }

    if (basicAttackId == -1) {
        basicAttackId = usableIds.front();
        specialIds.assign(usableIds.begin() + 1, usableIds.end());
    }

    // Якщо є і базова атака, і спец-здібність: 70% базова, 30% спец-здібність
    if (!specialIds.empty()) {
        if (rollChance(70)) {
            return { basicAttackId, false };
        }
        int idx = randomInt(0, static_cast<int>(specialIds.size()) - 1);
        return { specialIds[idx], false };
    }

    return { basicAttackId, false };
}

float SimpleAI::rollDefenseReduction() const {
    // 20% шанс поставити щит, який поглинає 10% урону
    if (rollChance(20)) {
        return 0.10f;
    }
    return 0.0f;
}
