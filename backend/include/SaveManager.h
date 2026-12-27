#pragma once
#include <string>
#include <vector>

struct CampaignSaveData {
    int currentStage = 0;
    int heroLevel = 1;
    int heroMaxHp = 125;
    int heroBaseDamage = 9;
    std::vector<int> learnedAbilityIds = { 1, 4 };
    std::vector<std::string> collectedIngredients;
};

class SaveManager {
public:
    static bool save(const CampaignSaveData& data, const std::string& filePath = "data/save.txt");
    static bool load(CampaignSaveData& outData, const std::string& filePath = "data/save.txt");
    static bool exists(const std::string& filePath = "data/save.txt");
};
