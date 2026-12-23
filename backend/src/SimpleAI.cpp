#include "SimpleAI.h"
#include "Character.h"
#include <vector>

AIDecision SimpleAI::chooseAction(const Character& self, const Character& /*opponent*/) const {
    std::vector<int> usableIds = getUsableAbilityIds(self);

    // Не вистачає стаміни ні на що
    if (usableIds.empty()) {
        return { -1, false };
    }

    // 15% шанс, що слабкий ворог "не встиг надрукувати" здібність
    if (rollChance(15)) {
        return { -1, true };
    }

    int basicAttackId = findBasicAttackId(usableIds);
    std::vector<int> specialIds;
    for (int id : usableIds) {
        if (id != basicAttackId) {
            specialIds.push_back(id);
        }
    }

    // Якщо є і базова атака (id == 1), і спец-здібність: 70% базова, 30% спец-здібність
    if (basicAttackId != -1 && !specialIds.empty()) {
        if (rollChance(70)) {
            return { basicAttackId, false };
        }
        int idx = randomInt(0, static_cast<int>(specialIds.size()) - 1);
        return { specialIds[idx], false };
    }

    if (basicAttackId != -1) {
        return { basicAttackId, false };
    }

    int idx = randomInt(0, static_cast<int>(specialIds.size()) - 1);
    return { specialIds[idx], false };
}

float SimpleAI::rollDefenseReduction() const {
    // 20% шанс поставити щит, який поглинає 10% урону
    if (rollChance(20)) {
        return 0.10f;
    }
    return 0.0f;
}
