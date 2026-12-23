#include <algorithm>
#include <cctype>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <string>

#include "AbilityDatabase.h"
#include "Battle.h"
#include "BossAI.h"
#include "SimpleAI.h"

namespace {

std::string toLowerTrim(const std::string& input) {
    size_t start = 0;
    while (start < input.size() && std::isspace(static_cast<unsigned char>(input[start]))) {
        ++start;
    }
    size_t end = input.size();
    while (end > start && std::isspace(static_cast<unsigned char>(input[end - 1]))) {
        --end;
    }
    std::string out = input.substr(start, end - start);
    for (char& ch : out) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return out;
}

std::string effectTypeToString(EffectType type) {
    switch (type) {
    case EffectType::Poison: return "Poison";
    case EffectType::Burn:   return "Burn";
    default:                 return "Unknown";
    }
}

void printCharacterStatus(const Character& ch) {
    std::cout << ch.getName()
              << " | HP: " << ch.getHp() << "/" << ch.getMaxHp()
              << " | Stamina: " << ch.getStamina() << "/" << ch.getMaxStamina();

    const auto& effects = ch.getActiveEffects();
    if (!effects.empty()) {
        std::cout << " | Effects: ";
        for (size_t i = 0; i < effects.size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << effectTypeToString(effects[i]->getType())
                      << "(lvl " << effects[i]->getPower()
                      << ", " << effects[i]->getRemaining() << "t)";
        }
    }
    std::cout << "\n";
}

void printBattleHud(const Battle& battle) {
    std::cout << "\n========================================\n";
    std::cout << "TURN " << battle.getTurnNumber() << "\n";
    printCharacterStatus(battle.getPlayer());
    printCharacterStatus(battle.getEnemy());
    std::cout << "========================================\n";
}

} // namespace

int main() {
    AbilityDatabase::init();

    std::cout << "=== BURGER TYPING COMBAT RPG (Console Test) ===\n";
    std::cout << "Choose opponent:\n";
    std::cout << "  1. Minion Fries (SimpleAI, Easy defense words)\n";
    std::cout << "  2. Hot-Dog Boss (BossAI, Medium defense words)\n";
    std::cout << "Your choice (1 or 2): ";

    int mode = 1;
    if (!(std::cin >> mode)) {
        mode = 1;
        std::cin.clear();
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    Character player("Hero Burger", 120, 10, 100, 20);
    player.learnAbility(1); // attack (0 stamina)
    player.learnAbility(2); // hot sauce (Burn)
    player.learnAbility(3); // wasabi (Poison)
    player.learnAbility(4); // quick bite (Heal)
    player.learnAbility(5); // mega smash (Ultimate - dynamic word)

    Character enemy = (mode == 2)
        ? Character("Hot-Dog Boss", 140, 10, 100, 25)
        : Character("Minion Fries", 80, 6, 60, 15);

    if (mode == 2) {
        enemy.learnAbility(1);
        enemy.learnAbility(2);
        enemy.learnAbility(3);
        enemy.learnAbility(4);
    } else {
        enemy.learnAbility(1);
        enemy.learnAbility(2);
    }

    std::unique_ptr<AIStrategy> ai = (mode == 2)
        ? std::unique_ptr<AIStrategy>(std::make_unique<BossAI>())
        : std::unique_ptr<AIStrategy>(std::make_unique<SimpleAI>());

    WordDifficulty diff = (mode == 2) ? WordDifficulty::Medium : WordDifficulty::Easy;

    Battle battle(std::move(player), std::move(enemy), std::move(ai), diff);

    while (!battle.isFinished()) {
        // 1. Початок ходу гравця
        TurnResult startRes = battle.startPlayerTurn();
        printBattleHud(battle);
        if (!startRes.message.empty()) {
            std::cout << "[Turn] " << startRes.message << "\n";
        }
        if (battle.isFinished()) {
            break;
        }

        // 2. Вибір здібності гравцем
        const auto& abilityIds = battle.getPlayer().getAbilityIds();
        int chosenAbilityId = -1;

        while (chosenAbilityId == -1) {
            std::cout << "\nChoose ability (round time: " << std::fixed << std::setprecision(1)
                      << battle.getRoundTime() << "s):\n";
            for (size_t i = 0; i < abilityIds.size(); ++i) {
                const Ability& ab = AbilityDatabase::getById(abilityIds[i]);
                std::string turnWord = battle.getAbilityWordForTurn(ab.getId());
                std::cout << "  " << (i + 1) << ". " << ab.getName()
                          << " -> word: '" << turnWord << "'"
                          << " [cost: " << ab.getStaminaCost() << "]"
                          << (ab.hasDynamicWord() ? " [ULTIMATE]" : "") << "\n";
            }
            std::cout << "Enter number (1-" << abilityIds.size() << "): ";

            int choice = 0;
            if (!(std::cin >> choice)) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Invalid input.\n";
                continue;
            }
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

            if (choice < 1 || choice > static_cast<int>(abilityIds.size())) {
                std::cout << "Number out of range.\n";
                continue;
            }

            int candidateId = abilityIds[choice - 1];
            const Ability& ab = AbilityDatabase::getById(candidateId);
            if (!battle.getPlayer().canUse(ab)) {
                std::cout << "Not enough stamina! Choose another ability.\n";
                continue;
            }
            chosenAbilityId = candidateId;
        }

        // 3. Фаза друку здібності (бінарний успіх)
        const Ability& chosenAbility = AbilityDatabase::getById(chosenAbilityId);
        std::string targetWord = battle.getAbilityWordForTurn(chosenAbilityId);
        std::cout << "\n>>> TYPE TO CAST (" << std::fixed << std::setprecision(1)
                  << battle.getRoundTime() << "s): " << targetWord << "\n> ";

        auto tStart = std::chrono::steady_clock::now();
        std::string typed;
        std::getline(std::cin, typed);
        auto tEnd = std::chrono::steady_clock::now();
        float elapsed = std::chrono::duration<float>(tEnd - tStart).count();

        bool exactMatch = (toLowerTrim(typed) == toLowerTrim(targetWord));
        bool inTime = (elapsed <= battle.getRoundTime());
        bool typingSucceeded = exactMatch && inTime;

        std::cout << "Elapsed: " << std::fixed << std::setprecision(2) << elapsed << "s | "
                  << (typingSucceeded ? "SUCCESS!" : (inTime ? "WRONG WORD!" : "TIME'S UP!")) << "\n";

        TurnResult playerRes = battle.executePlayerAbility(chosenAbilityId, typingSucceeded);
        std::cout << "[Player] " << playerRes.message << "\n";

        if (battle.isFinished()) {
            break;
        }

        // 4. Хід ворога + захист гравця
        DefensePrompt prompt = battle.prepareEnemyTurn();
        if (battle.isFinished()) {
            std::cout << "[Enemy] " << battle.getEnemy().getName() << " fell to active effects!\n";
            break;
        }

        TurnResult enemyRes;
        if (prompt.needsDefense) {
            std::cout << "\n!!! " << battle.getEnemy().getName() << " uses '" << prompt.enemyAbilityName << "'!\n";
            std::cout << ">>> TYPE TO DEFEND (" << std::fixed << std::setprecision(1)
                      << prompt.timeLimit << "s): " << prompt.word << "\n> ";

            auto dStart = std::chrono::steady_clock::now();
            std::string defenseTyped;
            std::getline(std::cin, defenseTyped);
            auto dEnd = std::chrono::steady_clock::now();
            float dElapsed = std::chrono::duration<float>(dEnd - dStart).count();

            if (dElapsed <= prompt.timeLimit) {
                float ratio = WordBank::calculateDefenseRatio(prompt.word, defenseTyped);
                std::cout << "Defense time: " << std::fixed << std::setprecision(2) << dElapsed
                          << "s | Accuracy: " << static_cast<int>(ratio * 100.0f) << "%\n";
                enemyRes = battle.resolveEnemyTurn(ratio);
            } else {
                std::cout << "Defense time: " << std::fixed << std::setprecision(2) << dElapsed
                          << "s | TIME'S UP! (0% block)\n";
                enemyRes = battle.resolveEnemyTurn(0.0f);
            }
        } else {
            enemyRes = battle.resolveEnemyTurn(0.0f);
        }

        std::cout << "[Enemy] " << enemyRes.message << "\n";
    }

    std::cout << "\n========================================\n";
    if (battle.getState() == BattleState::Victory) {
        std::cout << "VICTORY! " << battle.getPlayer().getName() << " defeated "
                  << battle.getEnemy().getName() << "!\n";
    } else {
        std::cout << "DEFEAT! " << battle.getEnemy().getName() << " won.\n";
    }
    std::cout << "========================================\n";

    return 0;
}
