#include "Battle.h"
#include "AttackAbility.h"
#include "HealthAbility.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

Battle::Battle(Character player,
               Character enemy,
               std::unique_ptr<AIStrategy> enemyAI,
               WordDifficulty defenseDifficulty,
               const std::string& wordsFilePath)
    : player(std::move(player)),
      enemy(std::move(enemy)),
      enemyAI(std::move(enemyAI)),
      defenseDifficulty(defenseDifficulty),
      state(BattleState::PlayerTurn),
      turnNumber(0)
{
    if (!this->enemyAI) {
        throw std::invalid_argument("Battle: enemyAI cannot be null");
    }

    // Пробуємо завантажити слова з переданого шляху
    if (!wordBank.loadFromFile(wordsFilePath)) {
        if (!wordBank.loadFromFile("../../data/defense_words.txt")) {
            wordBank.loadFromFile("../../../data/defense_words.txt");
        }
    }
}

TurnResult Battle::startPlayerTurn() {
    TurnResult result;
    result.state = state;

    if (isFinished()) {
        result.message = "Battle is already finished.";
        return result;
    }

    ++turnNumber;
    int hpBefore = player.getHp();
    player.startTurn();
    int effectDamage = hpBefore - player.getHp();

    result.success = true;
    result.damageDealt = effectDamage;

    if (!player.isAlive()) {
        state = BattleState::Defeat;
        result.state = state;
        result.message = player.getName() + " took " + std::to_string(effectDamage) +
                         " effect damage and fell!";
        return result;
    }

    state = BattleState::PlayerTurn;
    result.state = state;
    refreshPlayerTurnWords();

    if (effectDamage > 0) {
        result.message = player.getName() + " took " + std::to_string(effectDamage) +
                         " damage from active effects.";
    } else {
        result.message = "Turn " + std::to_string(turnNumber) + " started.";
    }
    return result;
}

TurnResult Battle::executePlayerAbility(int abilityId, bool typingSucceeded) {
    TurnResult result;
    result.state = state;

    if (isFinished()) {
        result.message = "Battle is already finished.";
        return result;
    }

    if (!player.hasAbility(abilityId) || !AbilityDatabase::exists(abilityId)) {
        result.message = "Unknown or unlearned ability.";
        return result;
    }

    const Ability& ability = AbilityDatabase::getById(abilityId);
    if (!player.canUse(ability)) {
        result.message = "Not enough stamina for " + ability.getName() + ".";
        return result;
    }

    // Бінарний результат друку: не встиг -> зрив здібності + штраф половини стаміни
    if (!typingSucceeded) {
        player.spendStamina(ability.getStaminaCost() / 2);
        state = BattleState::EnemyTurn;
        result.success = false;
        result.state = state;
        result.message = player.getName() + " failed to type '" + getAbilityWordForTurn(abilityId) + "' in time!";
        return result;
    }

    player.spendStamina(ability.getStaminaCost());

    int enemyHpBefore = enemy.getHp();
    int playerHpBefore = player.getHp();

    float botBlock = 0.0f;
    bool isAttack = dynamic_cast<const AttackAbility*>(&ability) != nullptr;
    if (isAttack) {
        botBlock = enemyAI->rollDefenseReduction();
    }

    ability.use(player, enemy, botBlock);

    result.success = true;
    result.damageDealt = enemyHpBefore - enemy.getHp();
    result.healedAmount = player.getHp() - playerHpBefore;
    result.blockedPercent = botBlock;

    if (!enemy.isAlive()) {
        state = BattleState::Victory;
    } else {
        state = BattleState::EnemyTurn;
    }
    result.state = state;

    if (isAttack) {
        result.message = player.getName() + " used '" + ability.getName() + "' and dealt " +
                         std::to_string(result.damageDealt) + " damage";
        if (botBlock > 0.0f) {
            result.message += " (" + enemy.getName() + " blocked " +
                              std::to_string(static_cast<int>(std::round(botBlock * 100.0f))) + "%)";
        }
        result.message += ".";
    } else if (result.healedAmount > 0) {
        result.message = player.getName() + " used '" + ability.getName() + "' and healed " +
                         std::to_string(result.healedAmount) + " HP.";
    } else {
        result.message = player.getName() + " used '" + ability.getName() + "'.";
    }

    return result;
}

TurnResult Battle::skipFailedPlayerTurn() {
    TurnResult result;
    if (isFinished()) {
        result.state = state;
        result.message = "Battle is already finished.";
        return result;
    }

    state = BattleState::EnemyTurn;
    result.success = false;
    result.state = state;
    result.message = player.getName() + " ran out of time and missed the turn!";
    return result;
}

DefensePrompt Battle::prepareEnemyTurn() {
    DefensePrompt prompt;
    pendingEnemyDecision = { -1, false };
    pendingDefenseWord.clear();

    if (isFinished()) {
        return prompt;
    }

    enemy.startTurn();
    if (!enemy.isAlive()) {
        state = BattleState::Victory;
        return prompt;
    }

    pendingEnemyDecision = enemyAI->chooseAction(enemy, player);
    prompt.enemyAbilityId = pendingEnemyDecision.abilityId;
    prompt.enemyTypingFailed = pendingEnemyDecision.typingFailed;

    if (pendingEnemyDecision.abilityId == -1 || !AbilityDatabase::exists(pendingEnemyDecision.abilityId)) {
        state = BattleState::EnemyTurn;
        return prompt;
    }

    const Ability& ability = AbilityDatabase::getById(pendingEnemyDecision.abilityId);
    prompt.enemyAbilityName = ability.getName();

    if (dynamic_cast<const AttackAbility*>(&ability) != nullptr) {
        pendingDefenseWord = wordBank.getRandomWord(defenseDifficulty);
        prompt.needsDefense = true;
        prompt.word = pendingDefenseWord;
        prompt.timeLimit = ROUND_TIME;
        state = BattleState::WaitingDefense;
    } else {
        state = BattleState::EnemyTurn;
    }

    return prompt;
}

TurnResult Battle::resolveEnemyTurn(float defenseRatio) {
    TurnResult result;
    result.state = state;

    if (isFinished()) {
        result.message = "Battle is already finished.";
        return result;
    }

    AIDecision decision = pendingEnemyDecision;
    pendingEnemyDecision = { -1, false };
    pendingDefenseWord.clear();

    if (decision.abilityId == -1 || !AbilityDatabase::exists(decision.abilityId)) {
        state = BattleState::PlayerTurn;
        result.success = false;
        result.state = state;
        if (decision.typingFailed) {
            result.message = enemy.getName() + " failed to type their ability in time!";
        } else {
            result.message = enemy.getName() + " skips turn to recover stamina.";
        }
        return result;
    }

    const Ability& ability = AbilityDatabase::getById(decision.abilityId);
    enemy.spendStamina(ability.getStaminaCost());

    int playerHpBefore = player.getHp();
    int enemyHpBefore = enemy.getHp();

    bool isAttack = dynamic_cast<const AttackAbility*>(&ability) != nullptr;
    float clampedRatio = std::clamp(defenseRatio, 0.0f, 1.0f);
    float blockAmount = isAttack ? (MAX_PLAYER_BLOCK * clampedRatio) : 0.0f;

    ability.use(enemy, player, blockAmount);

    result.success = true;
    result.damageDealt = playerHpBefore - player.getHp();
    result.healedAmount = enemy.getHp() - enemyHpBefore;
    result.blockedPercent = blockAmount;

    if (!player.isAlive()) {
        state = BattleState::Defeat;
    } else {
        state = BattleState::PlayerTurn;
    }
    result.state = state;

    if (isAttack) {
        result.message = enemy.getName() + " used '" + ability.getName() + "' and dealt " +
                         std::to_string(result.damageDealt) + " damage";
        if (blockAmount > 0.0f) {
            result.message += " (you blocked " +
                              std::to_string(static_cast<int>(std::round(blockAmount * 100.0f))) + "%)";
        }
        result.message += ".";
    } else if (result.healedAmount > 0) {
        result.message = enemy.getName() + " used '" + ability.getName() + "' and healed " +
                         std::to_string(result.healedAmount) + " HP.";
    } else {
        result.message = enemy.getName() + " used '" + ability.getName() + "'.";
    }

    return result;
}

TurnResult Battle::resolveEnemyTurnWithWord(const std::string& typedWord) {
    float ratio = WordBank::calculateDefenseRatio(pendingDefenseWord, typedWord);
    return resolveEnemyTurn(ratio);
}

void Battle::refreshPlayerTurnWords() {
    currentTurnWords.clear();
    for (int id : player.getAbilityIds()) {
        if (!AbilityDatabase::exists(id)) {
            continue;
        }
        const Ability& ability = AbilityDatabase::getById(id);
        if (ability.hasDynamicWord()) {
            currentTurnWords[id] = wordBank.getRandomWord(WordDifficulty::Hard);
        } else {
            currentTurnWords[id] = ability.getWord();
        }
    }
}

const Character& Battle::getPlayer() const { return player; }
const Character& Battle::getEnemy() const { return enemy; }
BattleState Battle::getState() const { return state; }
int Battle::getTurnNumber() const { return turnNumber; }
float Battle::getRoundTime() const { return ROUND_TIME; }

const std::map<int, std::string>& Battle::getCurrentTurnWords() const {
    return currentTurnWords;
}

std::string Battle::getAbilityWordForTurn(int abilityId) const {
    auto it = currentTurnWords.find(abilityId);
    if (it != currentTurnWords.end()) {
        return it->second;
    }
    if (AbilityDatabase::exists(abilityId)) {
        return AbilityDatabase::getById(abilityId).getWord();
    }
    return "";
}

bool Battle::isFinished() const {
    return state == BattleState::Victory || state == BattleState::Defeat;
}
