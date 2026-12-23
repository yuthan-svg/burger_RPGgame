#include "AIStrategy.h"
#include "Character.h"
#include "AbilityDatabase.h"

AIStrategy::AIStrategy()
    : rng(std::random_device{}()) {}

int AIStrategy::randomInt(int minVal, int maxVal) const {
    std::uniform_int_distribution<int> dist(minVal, maxVal);
    return dist(rng);
}

bool AIStrategy::rollChance(int percent) const {
    if (percent <= 0) {
        return false;
    }
    if (percent >= 100) {
        return true;
    }
    return randomInt(1, 100) <= percent;
}

std::vector<int> AIStrategy::getUsableAbilityIds(const Character& self) const {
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
    return usableIds;
}

int AIStrategy::findBasicAttackId(const std::vector<int>& usableIds) const {
    for (int id : usableIds) {
        if (id == BASIC_ATTACK_ID) {
            return id;
        }
    }
    return -1;
}
