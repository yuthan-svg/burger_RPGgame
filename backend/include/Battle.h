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
    bool enemyStunned = false;
};

struct TurnResult {
    bool success = false;
    bool skippedByStun = false;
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
    static constexpr float HELPER_SHIELD_BONUS = 0.35f;

    Character player;
    Character enemy;
    std::unique_ptr<AIStrategy> enemyAI;
    WordBank wordBank;
    WordDifficulty defenseDifficulty;

    BattleState state;
    int turnNumber;
    AIDecision pendingEnemyDecision;
    std::string pendingDefenseWord;
    bool enemyStunnedThisTurn = false;

    // Постійні слова здібностей на цей бій + однораундові модифікатори від босів
    std::map<int, std::string> baseAbilityWords;
    std::map<int, std::string> currentTurnWords;
    bool harderWordsNextTurn = false;
    bool swapWordsNextTurn = false;
    bool wordsHarderActive = false;
    bool wordsSwappedActive = false;

    // Додатковий захист на наступний удар після Helper Roll (другий Суші приймає удар)
    float playerHelperShield = 0.0f;
    float enemyHelperShield = 0.0f;
    bool enemyWordCurseNextTurn = false;

    void initBaseAbilityWords();
    void refreshPlayerTurnWords();

public:
    Battle(Character player,
           Character enemy,
           std::unique_ptr<AIStrategy> enemyAI,
           WordDifficulty defenseDifficulty = WordDifficulty::Level2,
           const std::string& wordsFilePath = "data/defense_words.txt");

    TurnResult startPlayerTurn();
    TurnResult executePlayerAbility(int abilityId, bool typingSucceeded);
    TurnResult skipFailedPlayerTurn();

    DefensePrompt prepareEnemyTurn();
    TurnResult resolveEnemyTurn(float defenseRatio = 0.0f);
    TurnResult resolveEnemyTurnWithWord(const std::string& typedWord);

    const Character& getPlayer() const;
    const Character& getEnemy() const;
    BattleState getState() const;
    int getTurnNumber() const;
    float getRoundTime() const;
    const std::map<int, std::string>& getCurrentTurnWords() const;
    std::string getAbilityWordForTurn(int abilityId) const;
    bool areWordsHarderThisTurn() const;
    bool areWordsSwappedThisTurn() const;
    bool isFinished() const;
};
