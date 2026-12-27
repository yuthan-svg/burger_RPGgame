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
    case EffectType::Regen:  return "Regen";
    case EffectType::Stun:   return "Stun";
    case EffectType::Bleed:  return "Bleed";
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
    std::cout << "  1. Minion Fries (SimpleAI)\n";
    std::cout << "  2. Burger Boss\n";
    std::cout << "  3. Hot-Dog Boss\n";
    std::cout << "  4. Sushi Duo\n";
    std::cout << "Your choice (1-4): ";

    int mode = 1;
    if (!(std::cin >> mode)) {
        mode = 1;
        std::cin.clear();
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    Character player("Hero Sandwich", 130, 10, 100, 11);
    player.learnAbility(1);  // Basic Attack (Level 1)
    player.learnAbility(10); // Grease Spit (Level 2)
    player.learnAbility(4);  // Quick Bite (Level 2)
    player.learnAbility(12); // Patty Smash (Level 3)

    Character enemy("Minion Fries", 85, 6, 60, 8);
    if (mode == 2) {
        enemy = Character("Burger Boss", 165, 12, 110, 11);
        for (int id : { 1, 10, 11, 12 }) enemy.learnAbility(id);
    } else if (mode == 3) {
        enemy = Character("Hot-Dog Boss", 190, 14, 120, 12);
        for (int id : { 1, 20, 21, 22 }) enemy.learnAbility(id);
    } else if (mode == 4) {
        enemy = Character("Sushi Duo", 220, 15, 130, 13);
        for (int id : { 1, 30, 31, 32 }) enemy.learnAbility(id);
    } else {
        for (int id : { 1, 2 }) enemy.learnAbility(id);
    }

    std::unique_ptr<AIStrategy> ai = (mode >= 2)
        ? std::unique_ptr<AIStrategy>(std::make_unique<BossAI>())
        : std::unique_ptr<AIStrategy>(std::make_unique<SimpleAI>());

    Battle battle(std::move(player), std::move(enemy), std::move(ai), WordDifficulty::Level2);

    while (!battle.isFinished()) {
        TurnResult startRes = battle.startPlayerTurn();
        printBattleHud(battle);
        if (!startRes.message.empty()) {
            std::cout << "[Turn] " << startRes.message << "\n";
        }
        if (battle.isFinished()) {
            break;
        }

        if (!startRes.skippedByStun) {
            const auto& abilityIds = battle.getPlayer().getAbilityIds();
            int chosenAbilityId = -1;

            while (chosenAbilityId == -1) {
                std::cout << "\nChoose ability:\n";
                for (size_t i = 0; i < abilityIds.size(); ++i) {
                    const Ability& ab = AbilityDatabase::getById(abilityIds[i]);
                    int cd = battle.getPlayer().getAbilityCooldown(ab.getId());
                    std::cout << "  " << (i + 1) << ". " << ab.getName()
                              << " -> word: '" << battle.getAbilityWordForTurn(ab.getId()) << "'"
                              << " [cost: " << ab.getStaminaCost() << "]"
                              << (cd > 0 ? " [CD: " + std::to_string(cd) + "t]" : "") << "\n";
                }
                std::cout << "Enter number (1-" << abilityIds.size() << "): ";

                int choice = 0;
                if (!(std::cin >> choice)) {
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    continue;
                }
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

                if (choice < 1 || choice > static_cast<int>(abilityIds.size())) {
                    continue;
                }
                int candidateId = abilityIds[choice - 1];
                if (!battle.getPlayer().canUse(AbilityDatabase::getById(candidateId))) {
                    std::cout << "Not enough stamina!\n";
                    continue;
                }
                chosenAbilityId = candidateId;
            }

            std::string targetWord = battle.getAbilityWordForTurn(chosenAbilityId);
            std::cout << "\n>>> TYPE (" << std::fixed << std::setprecision(1)
                      << battle.getRoundTime() << "s): " << targetWord << "\n> ";

            auto tStart = std::chrono::steady_clock::now();
            std::string typed;
            std::getline(std::cin, typed);
            float elapsed = std::chrono::duration<float>(std::chrono::steady_clock::now() - tStart).count();

            bool ok = (toLowerTrim(typed) == toLowerTrim(targetWord)) && (elapsed <= battle.getRoundTime());
            TurnResult playerRes = battle.executePlayerAbility(chosenAbilityId, ok);
            std::cout << "[Player] " << playerRes.message << "\n";

            if (battle.isFinished()) {
                break;
            }
        }

        DefensePrompt prompt = battle.prepareEnemyTurn();
        if (battle.isFinished()) {
            std::cout << "[Enemy] " << battle.getEnemy().getName() << " fell to active effects!\n";
            break;
        }

        TurnResult enemyRes;
        if (prompt.needsDefense) {
            std::cout << "\n!!! " << battle.getEnemy().getName() << " uses '" << prompt.enemyAbilityName << "'!\n";
            std::cout << ">>> DEFEND (" << std::fixed << std::setprecision(1)
                      << prompt.timeLimit << "s): " << prompt.word << "\n> ";

            auto dStart = std::chrono::steady_clock::now();
            std::string defenseTyped;
            std::getline(std::cin, defenseTyped);
            float dElapsed = std::chrono::duration<float>(std::chrono::steady_clock::now() - dStart).count();

            float ratio = (dElapsed <= prompt.timeLimit)
                ? WordBank::calculateDefenseRatio(prompt.word, defenseTyped)
                : 0.0f;
            enemyRes = battle.resolveEnemyTurn(ratio);
        } else {
            enemyRes = battle.resolveEnemyTurn(0.0f);
        }

        std::cout << "[Enemy] " << enemyRes.message << "\n";
    }

    std::cout << "\n========================================\n";
    std::cout << (battle.getState() == BattleState::Victory ? "VICTORY!\n" : "DEFEAT!\n");
    std::cout << "========================================\n";
    return 0;
}
