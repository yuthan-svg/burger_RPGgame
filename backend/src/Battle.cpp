#include "Battle.h"
#include "AttackAbility.h"
#include "HealthAbility.h"
#include "CleanseHealAbility.h"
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

    if (!wordBank.loadFromFile(wordsFilePath)) {
        if (!wordBank.loadFromFile("../../data/defense_words.txt")) {
            wordBank.loadFromFile("../../../data/defense_words.txt");
        }
    }

    initBaseAbilityWords();
}

void Battle::initBaseAbilityWords() {
    baseAbilityWords.clear();
    std::vector<std::string> usedWords;

    for (int id : player.getAbilityIds()) {
        if (!AbilityDatabase::exists(id)) {
            continue;
        }
        const Ability& ability = AbilityDatabase::getById(id);
        std::string word = wordBank.getRandomWord(ability.getWordLevel(), usedWords);
        baseAbilityWords[id] = word;
        usedWords.push_back(word);
    }

    currentTurnWords = baseAbilityWords;
}

void Battle::refreshPlayerTurnWords() {
    currentTurnWords = baseAbilityWords;
    wordsHarderActive = false;
    wordsSwappedActive = false;

    // 1. Дебаф Хот-дога: на 1 раунд усі слова стають на +1 рівень важчими (Level3 -> Level4)
    if (harderWordsNextTurn) {
        std::vector<std::string> usedWords;
        for (int id : player.getAbilityIds()) {
            if (!AbilityDatabase::exists(id)) {
                continue;
            }
            const Ability& ability = AbilityDatabase::getById(id);
            WordDifficulty harder = WordBank::nextDifficulty(ability.getWordLevel());
            std::string word = wordBank.getRandomWord(harder, usedWords);
            currentTurnWords[id] = word;
            usedWords.push_back(word);
        }
        harderWordsNextTurn = false;
        wordsHarderActive = true;
    }

    // 2. Дебаф Суші: на 1 активний раунд (після стану) слова міняються місцями між здібностями
    if (swapWordsNextTurn) {
        const auto& ids = player.getAbilityIds();
        if (ids.size() >= 2) {
            std::vector<std::string> ordered;
            for (int id : ids) {
                ordered.push_back(currentTurnWords[id]);
            }
            for (size_t i = 0; i < ids.size(); ++i) {
                currentTurnWords[ids[(i + 1) % ids.size()]] = ordered[i];
            }
        }
        swapWordsNextTurn = false;
        wordsSwappedActive = true;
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
    int hpDelta = player.getHp() - hpBefore;

    result.success = true;
    if (hpDelta < 0) {
        result.damageDealt = -hpDelta;
    } else if (hpDelta > 0) {
        result.healedAmount = hpDelta;
    }

    if (!player.isAlive()) {
        state = BattleState::Defeat;
        result.state = state;
        result.message = player.getName() + " fell to active effects!";
        return result;
    }

    // Якщо гравець під ефектом Stun — пропускає хід (дебаф на зміну слів збережеться на наступний хід!)
    if (player.isStunned()) {
        state = BattleState::EnemyTurn;
        result.state = state;
        result.skippedByStun = true;
        result.message = player.getName() + " is STUNNED and skips this turn!";
        return result;
    }

    state = BattleState::PlayerTurn;
    result.state = state;
    refreshPlayerTurnWords();

    if (result.damageDealt > 0) {
        result.message = player.getName() + " took " + std::to_string(result.damageDealt) + " effect damage.";
    } else if (result.healedAmount > 0) {
        result.message = player.getName() + " regenerated " + std::to_string(result.healedAmount) + " HP.";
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
    if (player.isAbilityOnCooldown(abilityId)) {
        result.message = ability.getName() + " is on cooldown!";
        return result;
    }
    if (!player.canUse(ability)) {
        result.message = "Not enough stamina for " + ability.getName() + ".";
        return result;
    }

    if (!typingSucceeded) {
        player.spendStamina(ability.getStaminaCost() / 2);
        state = BattleState::EnemyTurn;
        result.success = false;
        result.state = state;
        result.message = player.getName() + " failed to type '" + getAbilityWordForTurn(abilityId) + "' in time!";
        return result;
    }

    player.spendStamina(ability.getStaminaCost());
    player.triggerCooldown(ability);

    int enemyHpBefore = enemy.getHp();
    int playerHpBefore = player.getHp();

    float botBlock = 0.0f;
    bool isAttack = dynamic_cast<const AttackAbility*>(&ability) != nullptr;
    if (isAttack) {
        botBlock = std::min(0.85f, enemyAI->rollDefenseReduction() + enemyHelperShield);
        enemyHelperShield = 0.0f;
    }

    ability.use(player, enemy, botBlock);

    if (dynamic_cast<const CleanseHealAbility*>(&ability) != nullptr) {
        playerHelperShield = HELPER_SHIELD_BONUS;
    }
    if (ability.doesUpgradeEnemyWords() || ability.doesSwapEnemyWords()) {
        enemyWordCurseNextTurn = true;
    }

    result.success = true;
    result.damageDealt = std::max(0, enemyHpBefore - enemy.getHp());
    result.healedAmount = std::max(0, player.getHp() - playerHpBefore);
    result.blockedPercent = botBlock;

    if (!enemy.isAlive()) {
        state = BattleState::Victory;
    } else {
        state = BattleState::EnemyTurn;
    }
    result.state = state;

    if (isAttack) {
        result.message = player.getName() + " used '" + ability.getName() + "' for " +
                         std::to_string(result.damageDealt) + " dmg";
        if (result.healedAmount > 0) {
            result.message += " (+" + std::to_string(result.healedAmount) + " HP lifesteal)";
        }
        if (botBlock > 0.0f) {
            result.message += " [blocked " + std::to_string(static_cast<int>(std::round(botBlock * 100.0f))) + "%]";
        }
        result.message += ".";
    } else if (result.healedAmount > 0) {
        result.message = player.getName() + " used '" + ability.getName() + "' (+" +
                         std::to_string(result.healedAmount) + " HP).";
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
    enemyStunnedThisTurn = false;

    if (isFinished()) {
        return prompt;
    }

    enemy.startTurn();
    if (!enemy.isAlive()) {
        state = BattleState::Victory;
        return prompt;
    }

    if (enemy.isStunned()) {
        enemyStunnedThisTurn = true;
        prompt.enemyStunned = true;
        state = BattleState::EnemyTurn;
        return prompt;
    }

    pendingEnemyDecision = enemyAI->chooseAction(enemy, player);
    // Якщо гравець ускладнив або перемішав слова боту своєю ультою — 35% шанс, що бот зіб'ється при друці
    if (enemyWordCurseNextTurn) {
        enemyWordCurseNextTurn = false;
        if (pendingEnemyDecision.abilityId != -1 && (turnNumber * 37 + enemy.getHp() * 13) % 100 < 35) {
            pendingEnemyDecision = { -1, true };
        }
    }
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

    if (enemyStunnedThisTurn) {
        enemyStunnedThisTurn = false;
        state = BattleState::PlayerTurn;
        result.state = state;
        result.skippedByStun = true;
        result.message = enemy.getName() + " is STUNNED and skips their turn!";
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
    enemy.triggerCooldown(ability);

    int playerHpBefore = player.getHp();
    int enemyHpBefore = enemy.getHp();

    bool isAttack = dynamic_cast<const AttackAbility*>(&ability) != nullptr;
    float clampedRatio = std::clamp(defenseRatio, 0.0f, 1.0f);
    float blockAmount = 0.0f;
    if (isAttack) {
        blockAmount = std::min(0.85f, MAX_PLAYER_BLOCK * clampedRatio + playerHelperShield);
        playerHelperShield = 0.0f;
    }

    ability.use(enemy, player, blockAmount);

    if (dynamic_cast<const CleanseHealAbility*>(&ability) != nullptr) {
        enemyHelperShield = HELPER_SHIELD_BONUS;
    }

    // Якщо ульта боса змінює складність або порядок слів гравця
    if (ability.doesUpgradeEnemyWords()) {
        harderWordsNextTurn = true;
    }
    if (ability.doesSwapEnemyWords()) {
        swapWordsNextTurn = true;
    }

    result.success = true;
    result.damageDealt = std::max(0, playerHpBefore - player.getHp());
    result.healedAmount = std::max(0, enemy.getHp() - enemyHpBefore);
    result.blockedPercent = blockAmount;

    if (!player.isAlive()) {
        state = BattleState::Defeat;
    } else {
        state = BattleState::PlayerTurn;
    }
    result.state = state;

    if (isAttack) {
        result.message = enemy.getName() + " used '" + ability.getName() + "' for " +
                         std::to_string(result.damageDealt) + " dmg";
        if (result.healedAmount > 0) {
            result.message += " (+" + std::to_string(result.healedAmount) + " HP lifesteal)";
        }
        if (blockAmount > 0.0f) {
            result.message += " [blocked " + std::to_string(static_cast<int>(std::round(blockAmount * 100.0f))) + "%]";
        }
        result.message += ".";
    } else if (result.healedAmount > 0) {
        result.message = enemy.getName() + " used '" + ability.getName() + "' (+" +
                         std::to_string(result.healedAmount) + " HP).";
    } else {
        result.message = enemy.getName() + " used '" + ability.getName() + "'.";
    }

    return result;
}

TurnResult Battle::resolveEnemyTurnWithWord(const std::string& typedWord) {
    float ratio = WordBank::calculateDefenseRatio(pendingDefenseWord, typedWord);
    return resolveEnemyTurn(ratio);
}

const Character& Battle::getPlayer() const { return player; }
const Character& Battle::getEnemy() const { return enemy; }
BattleState Battle::getState() const { return state; }
int Battle::getTurnNumber() const { return turnNumber; }
float Battle::getRoundTime() const { return ROUND_TIME; }
bool Battle::areWordsHarderThisTurn() const { return wordsHarderActive; }
bool Battle::areWordsSwappedThisTurn() const { return wordsSwappedActive; }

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
