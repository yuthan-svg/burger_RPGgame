#include "AbilityDatabase.h"
#include "VampireAbility.h"
#include "CleanseHealAbility.h"

std::map<int, std::unique_ptr<Ability>> AbilityDatabase::allAbility;

void AbilityDatabase::init()
{
    if (!allAbility.empty()) {
        return;
    }

    // --- Загальні та моб (Картопля Фрі) ---
    add(std::make_unique<AttackAbility>(
        1, "Basic Attack", "strike", 10, 0, WordDifficulty::Level1,
        std::vector<EffectInfo>{}));

    add(std::make_unique<AttackAbility>(
        2, "Freeburn", "freeburn", 15, 20, WordDifficulty::Level2,
        std::vector<EffectInfo>{ { EffectType::Burn, 1, 1, 50 } })); // 50% шанс підпалити на 1 хід

    add(std::make_unique<HealthAbility>(
        4, "Quick Bite", "snack", 24, 20, WordDifficulty::Level2,
        std::vector<EffectInfo>{}));

    // --- Бос 1: Бургер (Burger Boss) ---
    add(std::make_unique<AttackAbility>(
        10, "Grease Spit", "grease", 10, 25, WordDifficulty::Level2,
        std::vector<EffectInfo>{ { EffectType::Burn, 1, 2, 100 } })); // підпалює на 2 ходи

    add(std::make_unique<HealthAbility>(
        11, "Juicy Regen", "juicy", 0, 25, WordDifficulty::Level2,
        std::vector<EffectInfo>{ { EffectType::Regen, 1, 3, 100 } })); // 3 раунди по 10 HP

    add(std::make_unique<AttackAbility>(
        12, "Patty Smash", "patty", 20, 45, WordDifficulty::Level3,
        std::vector<EffectInfo>{ { EffectType::Stun, 1, 1, 100 } })); // стан на 1 хід

    // --- Бос 2: Хот-дог (Hot-Dog Boss) ---
    add(std::make_unique<AttackAbility>(
        20, "Grill Flame", "sizzle", 12, 25, WordDifficulty::Level2,
        std::vector<EffectInfo>{ { EffectType::Burn, 1, 2, 100 } })); // burn на 2 раунди

    add(std::make_unique<HealthAbility>(
        21, "Ketchup Heal", "ketchup", 26, 25, WordDifficulty::Level2,
        std::vector<EffectInfo>{}));

    add(std::make_unique<VampireAbility>(
        22, "Sausage Skewer", "skewer", 22, 45, WordDifficulty::Level3, 0.50f,
        std::vector<EffectInfo>{ { EffectType::Bleed, 1, 2, 100 } },
        true)); // вампіризм 50% + кровотеча 2 раунди + слова на +1 рівень важчі на 1 раунд

    // --- Бос 3: Суші-Дует (Sushi Duo) ---
    add(std::make_unique<AttackAbility>(
        30, "Wasabi Strike", "wasabi", 11, 25, WordDifficulty::Level2,
        std::vector<EffectInfo>{ { EffectType::Poison, 1, 3, 100 } })); // отрута на 3 раунди

    add(std::make_unique<CleanseHealAbility>(
        31, "Helper Roll", "helper", 22, 25, WordDifficulty::Level2)); // лікує + знімає 1 тік ефектів + підставляється під удар

    add(std::make_unique<AttackAbility>(
        32, "Twin Tempest", "tempest", 18, 50, WordDifficulty::Level3,
        std::vector<EffectInfo>{
            { EffectType::Stun, 1, 1, 100 },
            { EffectType::Poison, 1, 2, 100 }
        },
        false, true)); // стан 1 хід + отрута + перемішує слова місцями на хід після стану
}

const Ability& AbilityDatabase::getById(int id)
{
    auto it = allAbility.find(id);
    if (it == allAbility.end() || it->second == nullptr) {
        throw std::out_of_range("No ability on this id");
    }

    return *(it->second);
}

bool AbilityDatabase::exists(int id) {
    auto it = allAbility.find(id);
    return it != allAbility.end() && it->second != nullptr;
}

int AbilityDatabase::getWeakenedAbilityId(int originalId) {
    static constexpr int WEAKENED_OFFSET = 100;
    int baseId = (originalId >= WEAKENED_OFFSET) ? (originalId - WEAKENED_OFFSET) : originalId;
    int weakId = baseId + WEAKENED_OFFSET;

    if (!exists(weakId)) {
        const Ability& bossAbility = getById(baseId);
        add(bossAbility.cloneWeakened(weakId));
    }
    return weakId;
}

void AbilityDatabase::add(std::unique_ptr<Ability> ability)
{
    if (!ability) {
        throw std::invalid_argument("No ability");
    }
    int id = ability->getId();

    if (allAbility.find(id) != allAbility.end()) {
        throw std::invalid_argument("Ability with this id already exists");
    }
    allAbility.emplace(id, std::move(ability));
}
