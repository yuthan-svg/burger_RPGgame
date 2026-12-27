#include "SaveManager.h"
#include <fstream>
#include <limits>

bool SaveManager::exists(const std::string& filePath) {
    std::ifstream file(filePath);
    return file.good();
}

bool SaveManager::save(const CampaignSaveData& data, const std::string& filePath) {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    file << data.currentStage << "\n";
    file << data.heroLevel << "\n";
    file << data.heroMaxHp << "\n";
    file << data.heroBaseDamage << "\n";
    file << data.learnedAbilityIds.size();
    for (int id : data.learnedAbilityIds) {
        file << " " << id;
    }
    file << "\n";

    file << data.collectedIngredients.size() << "\n";
    for (const std::string& ingName : data.collectedIngredients) {
        file << ingName << "\n";
    }
    return true;
}

bool SaveManager::load(CampaignSaveData& outData, const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    CampaignSaveData temp;
    size_t count = 0;
    if (!(file >> temp.currentStage >> temp.heroLevel >> temp.heroMaxHp >> temp.heroBaseDamage >> count)) {
        return false;
    }

    temp.learnedAbilityIds.clear();
    for (size_t i = 0; i < count; ++i) {
        int id = 0;
        if (!(file >> id)) {
            return false;
        }
        temp.learnedAbilityIds.push_back(id);
    }

    // Зчитуємо список зібраних інгредієнтів (якщо він є у файлі збереження)
    temp.collectedIngredients.clear();
    size_t ingCount = 0;
    if (file >> ingCount) {
        file.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        for (size_t i = 0; i < ingCount; ++i) {
            std::string line;
            if (std::getline(file, line) && !line.empty()) {
                if (!line.empty() && line.back() == '\r') {
                    line.pop_back();
                }
                temp.collectedIngredients.push_back(line);
            }
        }
    }

    if (temp.currentStage < 0 || temp.heroLevel < 1 || temp.heroMaxHp <= 0 || temp.learnedAbilityIds.empty()) {
        return false;
    }

    outData = std::move(temp);
    return true;
}
