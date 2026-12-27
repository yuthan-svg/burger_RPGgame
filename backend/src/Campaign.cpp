#include "Campaign.h"
#include "AbilityDatabase.h"
#include "BossAI.h"
#include "SimpleAI.h"
#include <algorithm>
#include <stdexcept>

Campaign::Campaign(std::string saveFilePath)
    : saveFilePath(std::move(saveFilePath))
{
    AbilityDatabase::init();
    initStages();
    if (!loadProgress()) {
        progress = CampaignSaveData{};
    }
}

void Campaign::initStages() {
    stages.clear();

    // 1. Моб 1 — Картопля Фрі I
    stages.push_back({
        0, "Fries I", "fries", false,
        80, 6, 60, 8, { 1, 2 },
        15, 2, Ingredient{},
        "LEVEL UP! +15 Max HP, +2 Base DMG"
    });

    // 2. Бос 1 — Бургер -> Інгредієнт: Котлета (Beef Patty) -> дає ослаблений Patty Smash
    stages.push_back({
        1, "Burger Boss", "burger", true,
        165, 12, 110, 11, { 1, 10, 11, 12 },
        0, 0, Ingredient("Beef Patty", 12, 10, 1),
        "INGREDIENT: Beef Patty (+10 HP, +1 DMG, +Patty Smash!)"
    });

    // 3. Моб 2 — Картопля Фрі II
    stages.push_back({
        2, "Fries II", "fries", false,
        105, 8, 70, 9, { 1, 2 },
        15, 2, Ingredient{},
        "LEVEL UP! +15 Max HP, +2 Base DMG"
    });

    // 4. Бос 2 — Хот-дог -> Інгредієнт: Гостра Сосиска (Spicy Sausage) -> дає ослаблений Grill Flame
    stages.push_back({
        3, "Hot-Dog Boss", "hotdog", true,
        190, 14, 120, 12, { 1, 20, 21, 22 },
        0, 0, Ingredient("Spicy Sausage", 20, 10, 2),
        "INGREDIENT: Spicy Sausage (+10 HP, +2 DMG, +Grill Flame!)"
    });

    // 5. Моб 3 — Картопля Фрі III
    stages.push_back({
        4, "Fries III", "fries", false,
        125, 10, 80, 10, { 1, 2 },
        20, 2, Ingredient{},
        "LEVEL UP! +20 Max HP, +2 Base DMG"
    });

    // 6. Фінальний Бос 3 — Суші-Дует -> Інгредієнт: Васабі-Рол (Wasabi Roll) -> дає ослаблений Wasabi Strike
    stages.push_back({
        5, "Sushi Duo", "sushi", true,
        220, 15, 130, 13, { 1, 30, 31, 32 },
        0, 0, Ingredient("Wasabi Roll", 30, 15, 2),
        "INGREDIENT: Wasabi Roll (+Wasabi Strike) — CAMPAIGN WON!"
    });
}

void Campaign::equipIngredient(const Ingredient& ingredient) {
    if (!ingredient.isValid()) {
        return;
    }

    bool alreadyCollected = std::find(progress.collectedIngredients.begin(),
                                      progress.collectedIngredients.end(),
                                      ingredient.getName()) != progress.collectedIngredients.end();
    if (!alreadyCollected) {
        progress.collectedIngredients.push_back(ingredient.getName());
        progress.heroMaxHp += ingredient.getBonusHp();
        progress.heroBaseDamage += ingredient.getBonusDamage();
    }

    transferWeakenedBossAbility(ingredient.getGrantedAbilityId());
}

void Campaign::transferWeakenedBossAbility(int bossAbilityId) {
    if (bossAbilityId == -1) {
        return;
    }

    int weakenedId = AbilityDatabase::getWeakenedAbilityId(bossAbilityId);
    bool alreadyHas = std::find(progress.learnedAbilityIds.begin(),
                                progress.learnedAbilityIds.end(),
                                weakenedId) != progress.learnedAbilityIds.end();

    if (!alreadyHas && progress.learnedAbilityIds.size() < MAX_ABILITIES) {
        progress.learnedAbilityIds.push_back(weakenedId);
    }
    sortHeroAbilitiesUltimateLast();
}

void Campaign::sortHeroAbilitiesUltimateLast() {
    std::stable_partition(progress.learnedAbilityIds.begin(), progress.learnedAbilityIds.end(),
        [](int id) {
            return AbilityDatabase::getById(id).getWordLevel() != WordDifficulty::Level3;
        });
}

void Campaign::resetNewCampaign() {
    progress = CampaignSaveData{};
    saveProgress();
}

bool Campaign::loadProgress() {
    if (!SaveManager::load(progress, saveFilePath)) {
        return false;
    }

    for (int& id : progress.learnedAbilityIds) {
        if (id >= 100 || id == 12 || id == 20 || id == 30) {
            id = AbilityDatabase::getWeakenedAbilityId(id);
        }
    }

    // Якщо старий сейв не мав списку інгредієнтів — відновлюємо їх за пройденими босами
    if (progress.collectedIngredients.empty()) {
        for (const Encounter& enc : stages) {
            if (enc.stageIndex < progress.currentStage && enc.droppedIngredient.isValid()) {
                progress.collectedIngredients.push_back(enc.droppedIngredient.getName());
            }
        }
    }

    sortHeroAbilitiesUltimateLast();
    return true;
}

bool Campaign::saveProgress() const {
    return SaveManager::save(progress, saveFilePath);
}

bool Campaign::hasSaveFile() const {
    return SaveManager::exists(saveFilePath);
}

std::unique_ptr<Battle> Campaign::createStageBattle(int stageIndex,
                                                    const std::string& wordsFilePath) const
{
    const Encounter& enc = getStage(stageIndex);

    Character hero("Hero Sandwich", progress.heroMaxHp, progress.heroBaseDamage, 100, 12);
    for (int id : progress.learnedAbilityIds) {
        hero.learnAbility(id);
    }

    Character enemy = enc.createEnemy();

    std::unique_ptr<AIStrategy> ai = enc.isBoss
        ? std::unique_ptr<AIStrategy>(std::make_unique<BossAI>())
        : std::unique_ptr<AIStrategy>(std::make_unique<SimpleAI>());

    return std::make_unique<Battle>(std::move(hero), std::move(enemy),
                                    std::move(ai), WordDifficulty::Level2, wordsFilePath);
}

std::string Campaign::completeStage(int stageIndex) {
    const Encounter& enc = getStage(stageIndex);

    if (stageIndex != progress.currentStage) {
        return "Stage replayed! (Rewards already claimed)";
    }

    if (enc.bonusHp > 0 || enc.bonusDamage > 0) {
        progress.heroLevel += 1;
        progress.heroMaxHp += enc.bonusHp;
        progress.heroBaseDamage += enc.bonusDamage;
    }

    if (enc.droppedIngredient.isValid()) {
        equipIngredient(enc.droppedIngredient);
    }

    progress.currentStage = std::min(static_cast<int>(stages.size()), progress.currentStage + 1);
    saveProgress();
    return enc.rewardText;
}

int Campaign::getCurrentStage() const { return progress.currentStage; }
int Campaign::getTotalStages() const { return static_cast<int>(stages.size()); }
bool Campaign::isCompleted() const { return progress.currentStage >= static_cast<int>(stages.size()); }

int Campaign::getHeroLevel() const { return progress.heroLevel; }
int Campaign::getHeroMaxHp() const { return progress.heroMaxHp; }
int Campaign::getHeroBaseDamage() const { return progress.heroBaseDamage; }
const std::vector<int>& Campaign::getHeroAbilityIds() const { return progress.learnedAbilityIds; }
const std::vector<std::string>& Campaign::getCollectedIngredients() const { return progress.collectedIngredients; }

std::string Campaign::getHeroSpriteKey() const {
    size_t count = progress.collectedIngredients.size();
    if (count == 0) return "sandwich";
    if (count == 1) return "sandwich_1";
    if (count == 2) return "sandwich_2";
    return "sandwich_3";
}

const std::vector<Encounter>& Campaign::getStages() const { return stages; }

const Encounter& Campaign::getStage(int index) const {
    if (index < 0 || index >= static_cast<int>(stages.size())) {
        throw std::out_of_range("Campaign: stage index out of range");
    }
    return stages[index];
}
