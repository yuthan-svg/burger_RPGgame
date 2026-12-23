#pragma once
#include <map>
#include <memory>
#include <string>
#include "Character.h"
#include "AbilityDatabase.h"
#include "AIStrategy.h"
#include "WordBank.h"

enum class BattleState {
    PlayerTurn,
    WaitingDefense,
    EnemyTurn,
    Victory,
    Defeat
};

struct DefensePrompt {
    bool needsDefense = false;
    std::string word;
    float timeLimit = 0.0f;
    int enemyAbilityId = -1;
    std::string enemyAbilityName;
    bool enemyTypingFailed = false;
};

struct TurnResult {
    bool success = false;
    int damageDealt = 0;
    int healedAmount = 0;
    float blockedPercent = 0.0f;
    std::string message;
    BattleState state = BattleState::PlayerTurn;
};

class Battle {
private:
    static constexpr float MAX_PLAYER_BLOCK = 0.75f;
    static constexpr float ROUND_TIME = 5.0f;

    Character player;
    Character enemy;
    std::unique_ptr<AIStrategy> enemyAI;
    WordBank wordBank;
    WordDifficulty defenseDifficulty;

    BattleState state;
    int turnNumber;
    AIDecision pendingEnemyDecision;
    std::string pendingDefenseWord;
    std::map<int, std::string> currentTurnWords;

    void refreshPlayerTurnWords();

public:
    Battle(Character player,
           Character enemy,
           std::unique_ptr<AIStrategy> enemyAI,
           WordDifficulty defenseDifficulty = WordDifficulty::Easy,
           const std::string& wordsFilePath = "data/defense_words.txt");

    // 1. Початок ходу гравця (реген стаміни + тіки ефектів гравця)
    TurnResult startPlayerTurn();

    // 2. Виконання обраної здібності гравця
    TurnResult executePlayerAbility(int abilityId, bool typingSucceeded);
    TurnResult skipFailedPlayerTurn();

    // 3. Підготовка ходу ворога (тіки ефектів ворога + вибір дії ШІ + слово для захисту)
    DefensePrompt prepareEnemyTurn();

    // 4. Завершення ходу ворога з урахуванням захисту гравця (0.0 .. 1.0)
    TurnResult resolveEnemyTurn(float defenseRatio = 0.0f);
    TurnResult resolveEnemyTurnWithWord(const std::string& typedWord);

    // Геттери для консолі та майбутнього Python UI
    const Character& getPlayer() const;
    const Character& getEnemy() const;
    BattleState getState() const;
    int getTurnNumber() const;
    float getRoundTime() const;
    const std::map<int, std::string>& getCurrentTurnWords() const;
    std::string getAbilityWordForTurn(int abilityId) const;
    bool isFinished() const;
};
