#include "WordBank.h"
#include <algorithm>
#include <cctype>
#include <fstream>

WordBank::WordBank()
    : rng(std::random_device{}())
{
    loadDefaults();
}

void WordBank::loadDefaults() {
    words[WordDifficulty::Level1] = {
        "bite", "chop", "slice", "grill", "toast", "sauce", "crust", "roll"
    };
    words[WordDifficulty::Level2] = {
        "mustard", "pickles", "crunchy", "kitchen", "spatula", "ketchup", "sausage", "wasabi"
    };
    words[WordDifficulty::Level3] = {
        "pepperoni", "mozzarella", "guacamole", "seasoning", "marinated", "croissant"
    };
    words[WordDifficulty::Level4] = {
        "caramelization", "deconstruction", "counterattack", "pasteurization", "fermentation"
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
    WordDifficulty currentDifficulty = WordDifficulty::Level1;
    bool hasSection = false;
    bool loadedAny = false;

    std::string line;
    while (std::getline(file, line)) {
        std::string cleaned = toLower(trim(line));
        if (cleaned.empty() || cleaned[0] == '#') {
            continue;
        }

        if (cleaned == "[level1]" || cleaned == "[easy]") {
            currentDifficulty = WordDifficulty::Level1;
            hasSection = true;
            continue;
        }
        if (cleaned == "[level2]" || cleaned == "[medium]") {
            currentDifficulty = WordDifficulty::Level2;
            hasSection = true;
            continue;
        }
        if (cleaned == "[level3]" || cleaned == "[hard]") {
            currentDifficulty = WordDifficulty::Level3;
            hasSection = true;
            continue;
        }
        if (cleaned == "[level4]") {
            currentDifficulty = WordDifficulty::Level4;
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

std::string WordBank::getRandomWord(WordDifficulty difficulty,
                                    const std::vector<std::string>& usedWords)
{
    auto it = words.find(difficulty);
    if (it == words.end() || it->second.empty()) {
        return "shield";
    }

    const std::vector<std::string>& fullList = it->second;

    // Відфільтровуємо вже зайняті слова (щоб дві здібності не мали однакове слово або спільний префікс)
    std::vector<std::string> candidates;
    for (const std::string& w : fullList) {
        bool conflict = false;
        for (const std::string& used : usedWords) {
            if (w == used || w.rfind(used, 0) == 0 || used.rfind(w, 0) == 0) {
                conflict = true;
                break;
            }
        }
        if (!conflict) {
            candidates.push_back(w);
        }
    }

    const std::vector<std::string>& pool = candidates.empty() ? fullList : candidates;
    if (pool.size() == 1) {
        lastWord = pool.front();
        return lastWord;
    }

    std::uniform_int_distribution<size_t> dist(0, pool.size() - 1);
    size_t index = dist(rng);
    if (pool[index] == lastWord) {
        index = (index + 1) % pool.size();
    }

    lastWord = pool[index];
    return lastWord;
}

WordDifficulty WordBank::nextDifficulty(WordDifficulty difficulty) {
    switch (difficulty) {
    case WordDifficulty::Level1: return WordDifficulty::Level2;
    case WordDifficulty::Level2: return WordDifficulty::Level3;
    case WordDifficulty::Level3: return WordDifficulty::Level4;
    case WordDifficulty::Level4: return WordDifficulty::Level4;
    default:                     return WordDifficulty::Level2;
    }
}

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
