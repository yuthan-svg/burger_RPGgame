#include "AIStrategy.h"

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
