#include "WordBank.h"
#include <algorithm>
#include <cctype>
#include <fstream>

WordBank::WordBank()
    : rng(std::random_device{}())
{
    if (words.empty()) {
        loadDefaults();
    }
}

void WordBank::loadDefaults() {
    words[WordDifficulty::Easy] = {
        "mustard", "pickles", "crunchy", "kitchen", "spatula"
    };
    words[WordDifficulty::Medium] = {
        "pepperoni", "mozzarella", "guacamole", "seasoning", "marinated"
    };
    words[WordDifficulty::Hard] = {
        "caramelization", "counterattack", "deconstruction", "gastronomy", "fermentation"
    };
}

std::string WordBank::trim(const std::string& str) {
    size_t start = 0;
    while (start < str.size() && std::isspace(static_cast<unsigned char>(str[start]))) {
        ++start;
    }
    size_t end = str.size();
    while (end > start && std::isspace(static_cast<unsigned char>(str[end - 1]))) {
        --end;
    }
    return str.substr(start, end - start);
}

std::string WordBank::toLower(const std::string& str) {
    std::string result = str;
    for (char& ch : result) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return result;
}

bool WordBank::loadFromFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    std::map<WordDifficulty, std::vector<std::string>> loaded;
    WordDifficulty currentDifficulty = WordDifficulty::Easy;
    bool hasSection = false;
    bool loadedAny = false;

    std::string line;
    while (std::getline(file, line)) {
        std::string cleaned = toLower(trim(line));
        if (cleaned.empty() || cleaned[0] == '#') {
            continue;
        }

        if (cleaned == "[easy]") {
            currentDifficulty = WordDifficulty::Easy;
            hasSection = true;
            continue;
        }
        if (cleaned == "[medium]") {
            currentDifficulty = WordDifficulty::Medium;
            hasSection = true;
            continue;
        }
        if (cleaned == "[hard]") {
            currentDifficulty = WordDifficulty::Hard;
            hasSection = true;
            continue;
        }

        if (hasSection) {
            loaded[currentDifficulty].push_back(cleaned);
            loadedAny = true;
        }
    }

    for (auto& [difficulty, list] : loaded) {
        if (!list.empty()) {
            words[difficulty] = std::move(list);
        }
    }

    return loadedAny;
}

std::string WordBank::getRandomWord(WordDifficulty difficulty) {
    auto it = words.find(difficulty);
    if (it == words.end() || it->second.empty()) {
        return "shield";
    }

    const std::vector<std::string>& list = it->second;
    if (list.size() == 1) {
        lastWord = list.front();
        return lastWord;
    }

    std::uniform_int_distribution<size_t> dist(0, list.size() - 1);
    size_t index = dist(rng);
    if (list[index] == lastWord) {
        index = (index + 1) % list.size();
    }

    lastWord = list[index];
    return lastWord;
}

/* float WordBank::getTimeLimitForWord(const std::string& word, WordDifficulty difficulty) {
    float baseTime = 2.5f;
    float perChar = 0.35f;

    switch (difficulty) {
    case WordDifficulty::Easy:
        baseTime = 2.5f;
        perChar = 0.35f;
        break;
    case WordDifficulty::Medium:
        baseTime = 2.2f;
        perChar = 0.30f;
        break;
    case WordDifficulty::Hard:
        baseTime = 2.0f;
        perChar = 0.25f;
        break;
    }

    return baseTime + static_cast<float>(word.size()) * perChar;
}
*/
float WordBank::calculateDefenseRatio(const std::string& targetWord, const std::string& typedWord) {
    std::string target = toLower(trim(targetWord));
    std::string typed = toLower(trim(typedWord));

    if (target.empty() || typed.empty()) {
        return 0.0f;
    }

    size_t minLen = std::min(target.size(), typed.size());
    int matched = 0;
    for (size_t i = 0; i < minLen; ++i) {
        if (target[i] == typed[i]) {
            ++matched;
        }
    }

    int extraChars = typed.size() > target.size()
        ? static_cast<int>(typed.size() - target.size())
        : 0;

    float effectiveScore = static_cast<float>(matched) - 0.5f * static_cast<float>(extraChars);
    return std::clamp(effectiveScore / static_cast<float>(target.size()), 0.0f, 1.0f);
}
