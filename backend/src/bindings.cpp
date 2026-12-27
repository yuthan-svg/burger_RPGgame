#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <memory>
#include <string>
#include <vector>

#include "Ability.h"
#include "AbilityDatabase.h"
#include "AIStrategy.h"
#include "Battle.h"
#include "BossAI.h"
#include "Campaign.h"
#include "Character.h"
#include "Effect.h"
#include "Encounter.h"
#include "Ingredient.h"
#include "SimpleAI.h"
#include "WordBank.h"

namespace py = pybind11;

namespace {

struct ActiveEffectInfo {
    EffectType type;
    int power;
    int remaining;
};

struct CharacterConfig {
    std::string name;
    int maxHp;
    int baseDamage;
    int maxStamina;
    int staminaRegen;
    std::vector<int> abilityIds;
};

std::unique_ptr<Battle> createBattleFromConfig(
    const CharacterConfig& playerCfg,
    const CharacterConfig& enemyCfg,
    bool useBossAI,
    WordDifficulty difficulty,
    const std::string& wordsFilePath)
{
    Character player(playerCfg.name, playerCfg.maxHp, playerCfg.baseDamage,
                     playerCfg.maxStamina, playerCfg.staminaRegen);
    for (int id : playerCfg.abilityIds) {
        player.learnAbility(id);
    }

    Character enemy(enemyCfg.name, enemyCfg.maxHp, enemyCfg.baseDamage,
                    enemyCfg.maxStamina, enemyCfg.staminaRegen);
    for (int id : enemyCfg.abilityIds) {
        enemy.learnAbility(id);
    }

    std::unique_ptr<AIStrategy> ai = useBossAI
        ? std::unique_ptr<AIStrategy>(std::make_unique<BossAI>())
        : std::unique_ptr<AIStrategy>(std::make_unique<SimpleAI>());

    return std::make_unique<Battle>(std::move(player), std::move(enemy),
                                    std::move(ai), difficulty, wordsFilePath);
}

} // namespace

PYBIND11_MODULE(rpg_core, m) {
    m.doc() = "Burger Typing Combat RPG — C++ OOP backend module";

    py::enum_<EffectType>(m, "EffectType")
        .value("Poison", EffectType::Poison)
        .value("Burn", EffectType::Burn)
        .value("Regen", EffectType::Regen)
        .value("Stun", EffectType::Stun)
        .value("Bleed", EffectType::Bleed);

    py::enum_<WordDifficulty>(m, "WordDifficulty")
        .value("Level1", WordDifficulty::Level1)
        .value("Level2", WordDifficulty::Level2)
        .value("Level3", WordDifficulty::Level3)
        .value("Level4", WordDifficulty::Level4);

    py::enum_<BattleState>(m, "BattleState")
        .value("PlayerTurn", BattleState::PlayerTurn)
        .value("WaitingDefense", BattleState::WaitingDefense)
        .value("EnemyTurn", BattleState::EnemyTurn)
        .value("Victory", BattleState::Victory)
        .value("Defeat", BattleState::Defeat);

    py::class_<EffectInfo>(m, "EffectInfo")
        .def_readonly("type", &EffectInfo::type)
        .def_readonly("power", &EffectInfo::power)
        .def_readonly("duration", &EffectInfo::duration)
        .def_readonly("chance_percent", &EffectInfo::chancePercent);

    py::class_<ActiveEffectInfo>(m, "ActiveEffectInfo")
        .def_readonly("type", &ActiveEffectInfo::type)
        .def_readonly("power", &ActiveEffectInfo::power)
        .def_readonly("remaining", &ActiveEffectInfo::remaining);

    py::class_<CharacterConfig>(m, "CharacterConfig")
        .def(py::init<std::string, int, int, int, int, std::vector<int>>(),
             py::arg("name"),
             py::arg("max_hp"),
             py::arg("base_damage"),
             py::arg("max_stamina"),
             py::arg("stamina_regen"),
             py::arg("ability_ids"))
        .def_readwrite("name", &CharacterConfig::name)
        .def_readwrite("max_hp", &CharacterConfig::maxHp)
        .def_readwrite("base_damage", &CharacterConfig::baseDamage)
        .def_readwrite("max_stamina", &CharacterConfig::maxStamina)
        .def_readwrite("stamina_regen", &CharacterConfig::staminaRegen)
        .def_readwrite("ability_ids", &CharacterConfig::abilityIds);

    py::class_<DefensePrompt>(m, "DefensePrompt")
        .def_readonly("needs_defense", &DefensePrompt::needsDefense)
        .def_readonly("word", &DefensePrompt::word)
        .def_readonly("time_limit", &DefensePrompt::timeLimit)
        .def_readonly("enemy_ability_id", &DefensePrompt::enemyAbilityId)
        .def_readonly("enemy_ability_name", &DefensePrompt::enemyAbilityName)
        .def_readonly("enemy_typing_failed", &DefensePrompt::enemyTypingFailed)
        .def_readonly("enemy_stunned", &DefensePrompt::enemyStunned);

    py::class_<TurnResult>(m, "TurnResult")
        .def_readonly("success", &TurnResult::success)
        .def_readonly("skipped_by_stun", &TurnResult::skippedByStun)
        .def_readonly("damage_dealt", &TurnResult::damageDealt)
        .def_readonly("healed_amount", &TurnResult::healedAmount)
        .def_readonly("blocked_percent", &TurnResult::blockedPercent)
        .def_readonly("message", &TurnResult::message)
        .def_readonly("state", &TurnResult::state);

    py::class_<Ability>(m, "Ability")
        .def("get_id", &Ability::getId)
        .def("get_name", &Ability::getName, py::return_value_policy::copy)
        .def("get_word", &Ability::getWord, py::return_value_policy::copy)
        .def("get_stamina_cost", &Ability::getStaminaCost)
        .def("get_power", &Ability::getPower)
        .def("get_cooldown", &Ability::getCooldown)
        .def("get_time_limit", &Ability::getTimeLimit)
        .def("get_word_level", &Ability::getWordLevel)
        .def("does_upgrade_enemy_words", &Ability::doesUpgradeEnemyWords)
        .def("does_swap_enemy_words", &Ability::doesSwapEnemyWords)
        .def("get_effects", &Ability::getEffects, py::return_value_policy::copy);

    py::class_<AbilityDatabase>(m, "AbilityDatabase")
        .def_static("init", &AbilityDatabase::init)
        .def_static("get_by_id", &AbilityDatabase::getById, py::return_value_policy::reference)
        .def_static("exists", &AbilityDatabase::exists);

    py::class_<Character>(m, "Character")
        .def("is_alive", &Character::isAlive)
        .def("can_use", &Character::canUse)
        .def("get_ability_cooldown", &Character::getAbilityCooldown, py::arg("ability_id"))
        .def("is_ability_on_cooldown", &Character::isAbilityOnCooldown, py::arg("ability_id"))
        .def("has_ability", &Character::hasAbility)
        .def("get_ability_ids", &Character::getAbilityIds, py::return_value_policy::copy)
        .def("get_name", &Character::getName, py::return_value_policy::copy)
        .def("get_hp", &Character::getHp)
        .def("get_max_hp", &Character::getMaxHp)
        .def("get_base_damage", &Character::getBaseDamage)
        .def("get_stamina", &Character::getStamina)
        .def("get_max_stamina", &Character::getMaxStamina)
        .def("get_damage_multiplier", &Character::getDamageMultiplier)
        .def("is_stunned", &Character::isStunned)
        .def("get_active_effects", [](const Character& ch) {
            std::vector<ActiveEffectInfo> result;
            for (const auto& eff : ch.getActiveEffects()) {
                if (eff) {
                    result.push_back({ eff->getType(), eff->getPower(), eff->getRemaining() });
                }
            }
            return result;
        });

    py::class_<WordBank>(m, "WordBank")
        .def_static("calculate_defense_ratio", &WordBank::calculateDefenseRatio);

    py::class_<Battle>(m, "Battle")
        .def("start_player_turn", &Battle::startPlayerTurn)
        .def("execute_player_ability", &Battle::executePlayerAbility,
             py::arg("ability_id"), py::arg("typing_succeeded"))
        .def("skip_failed_player_turn", &Battle::skipFailedPlayerTurn)
        .def("prepare_enemy_turn", &Battle::prepareEnemyTurn)
        .def("resolve_enemy_turn", &Battle::resolveEnemyTurn, py::arg("defense_ratio") = 0.0f)
        .def("resolve_enemy_turn_with_word", &Battle::resolveEnemyTurnWithWord, py::arg("typed_word"))
        .def("get_player", &Battle::getPlayer, py::return_value_policy::reference_internal)
        .def("get_enemy", &Battle::getEnemy, py::return_value_policy::reference_internal)
        .def("get_state", &Battle::getState)
        .def("get_turn_number", &Battle::getTurnNumber)
        .def("get_round_time", &Battle::getRoundTime)
        .def("get_current_turn_words", &Battle::getCurrentTurnWords, py::return_value_policy::copy)
        .def("get_ability_word_for_turn", &Battle::getAbilityWordForTurn, py::arg("ability_id"))
        .def("are_words_harder_this_turn", &Battle::areWordsHarderThisTurn)
        .def("are_words_masked_this_turn", &Battle::areWordsMaskedThisTurn)
        .def("is_finished", &Battle::isFinished);

    m.def("create_battle", &createBattleFromConfig,
          py::arg("player_cfg"),
          py::arg("enemy_cfg"),
          py::arg("use_boss_ai") = false,
          py::arg("difficulty") = WordDifficulty::Level2,
          py::arg("words_file_path") = "data/defense_words.txt",
          "Create a Battle instance with CharacterConfig for player and enemy.");

    py::class_<Ingredient>(m, "Ingredient")
        .def("is_valid", &Ingredient::isValid)
        .def("get_name", &Ingredient::getName, py::return_value_policy::copy)
        .def("get_granted_ability_id", &Ingredient::getGrantedAbilityId)
        .def("get_bonus_hp", &Ingredient::getBonusHp)
        .def("get_bonus_damage", &Ingredient::getBonusDamage);

    py::class_<Encounter>(m, "Encounter")
        .def_readonly("stage_index", &Encounter::stageIndex)
        .def_readonly("enemy_name", &Encounter::enemyName)
        .def_readonly("sprite_key", &Encounter::spriteKey)
        .def_readonly("is_boss", &Encounter::isBoss)
        .def_readonly("max_hp", &Encounter::maxHp)
        .def_readonly("base_damage", &Encounter::baseDamage)
        .def_readonly("dropped_ingredient", &Encounter::droppedIngredient)
        .def_readonly("reward_text", &Encounter::rewardText);

    py::class_<Campaign>(m, "Campaign")
        .def(py::init<std::string>(), py::arg("save_file_path") = "data/save.txt")
        .def("reset_new_campaign", &Campaign::resetNewCampaign)
        .def("load_progress", &Campaign::loadProgress)
        .def("save_progress", &Campaign::saveProgress)
        .def("has_save_file", &Campaign::hasSaveFile)
        .def("create_stage_battle", &Campaign::createStageBattle,
             py::arg("stage_index"),
             py::arg("words_file_path") = "data/defense_words.txt")
        .def("complete_stage", &Campaign::completeStage, py::arg("stage_index"))
        .def("get_current_stage", &Campaign::getCurrentStage)
        .def("get_total_stages", &Campaign::getTotalStages)
        .def("is_completed", &Campaign::isCompleted)
        .def("get_hero_level", &Campaign::getHeroLevel)
        .def("get_hero_max_hp", &Campaign::getHeroMaxHp)
        .def("get_hero_base_damage", &Campaign::getHeroBaseDamage)
        .def("get_hero_ability_ids", &Campaign::getHeroAbilityIds, py::return_value_policy::copy)
        .def("get_collected_ingredients", &Campaign::getCollectedIngredients, py::return_value_policy::copy)
        .def("get_hero_sprite_key", &Campaign::getHeroSpriteKey)
        .def("get_stages", &Campaign::getStages, py::return_value_policy::copy)
        .def("get_stage", &Campaign::getStage, py::return_value_policy::reference_internal);
}
