#pragma once
#include <map>
#include <random>
#include <string>
#include <vector>

enum class WordDifficulty {
    Easy,
    Medium,
    Hard
};

class WordBank {
private:
    std::map<WordDifficulty, std::vector<std::string>> words;
    std::mt19937 rng;
    std::string lastWord;

    void loadDefaults();
    static std::string trim(const std::string& str);
    static std::string toLower(const std::string& str);

public:
    WordBank();

    bool loadFromFile(const std::string& filePath);
    std::string getRandomWord(WordDifficulty difficulty);

    /*static float getTimeLimitForWord(const std::string& word, WordDifficulty difficulty);*/
    static float calculateDefenseRatio(const std::string& targetWord, const std::string& typedWord);
};
