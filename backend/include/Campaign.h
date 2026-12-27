#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Battle.h"
#include "Encounter.h"
#include "Ingredient.h"
#include "SaveManager.h"

class Campaign {
private:
    std::vector<Encounter> stages;
    CampaignSaveData progress;
    std::string saveFilePath;

    void initStages();
    void equipIngredient(const Ingredient& ingredient);
    void transferWeakenedBossAbility(int bossAbilityId);
    void sortHeroAbilitiesUltimateLast();

public:
    explicit Campaign(std::string saveFilePath = "data/save.txt");

    void resetNewCampaign();
    bool loadProgress();
    bool saveProgress() const;
    bool hasSaveFile() const;

    std::unique_ptr<Battle> createStageBattle(int stageIndex,
                                              const std::string& wordsFilePath = "data/defense_words.txt") const;

    std::string completeStage(int stageIndex);

    int getCurrentStage() const;
    int getTotalStages() const;
    bool isCompleted() const;

    int getHeroLevel() const;
    int getHeroMaxHp() const;
    int getHeroBaseDamage() const;
    const std::vector<int>& getHeroAbilityIds() const;
    const std::vector<std::string>& getCollectedIngredients() const;

    // Повертає ключ спрайту героя залежно від кількості зібраних інгредієнтів:
    // "sandwich" (0), "sandwich_1" (1), "sandwich_2" (2), "sandwich_3" (3)
    std::string getHeroSpriteKey() const;

    const std::vector<Encounter>& getStages() const;
    const Encounter& getStage(int index) const;
};
