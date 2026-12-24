#pragma once
#include <map>
#include <random>
#include <string>
#include <vector>

enum class WordDifficulty {
    Level1, // Легкі (базова атака)
    Level2, // Середні (2-га атака, хіл, захист)
    Level3, // Важкі (ультимативна)
    Level4  // Екстремальні (під ефектом кровотечі Хот-дога)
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

    // Повертає випадкове слово рівня difficulty, уникаючи слів зі списку usedWords
    std::string getRandomWord(WordDifficulty difficulty,
                              const std::vector<std::string>& usedWords = {});

    // Підвищує складність слова на +1 рівень (Level1 -> Level2 -> Level3 -> Level4)
    static WordDifficulty nextDifficulty(WordDifficulty difficulty);

    static float calculateDefenseRatio(const std::string& targetWord, const std::string& typedWord);
};
