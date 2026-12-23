import os
import sys

# Ensure frontend/ is on sys.path even if run from project root
FRONTEND_DIR = os.path.dirname(os.path.abspath(__file__))
if FRONTEND_DIR not in sys.path:
    sys.path.insert(0, FRONTEND_DIR)

import rpg_core


def main() -> None:
    rpg_core.AbilityDatabase.init()

    player_cfg = rpg_core.CharacterConfig("Hero Burger", 120, 10, 100, 20, [1, 2, 3, 4, 5])
    enemy_cfg = rpg_core.CharacterConfig("Hot-Dog Boss", 140, 10, 100, 25, [1, 2, 3, 4])

    words_path = os.path.join(os.path.dirname(FRONTEND_DIR), "data", "defense_words.txt")
    battle = rpg_core.create_battle(
        player_cfg,
        enemy_cfg,
        use_boss_ai=True,
        difficulty=rpg_core.WordDifficulty.Medium,
        words_file_path=words_path,
    )

    start_res = battle.start_player_turn()
    print("[Start]", start_res.message)
    print("Round time:", battle.get_round_time(), "s")
    print("Turn words:", battle.get_current_turn_words())

    player_res = battle.execute_player_ability(2, True)  # hot sauce (Burn)
    print("[Player]", player_res.message)
    print("Enemy HP:", battle.get_enemy().get_hp(), "/", battle.get_enemy().get_max_hp())
    print("Enemy effects:", [(e.type, e.power, e.remaining) for e in battle.get_enemy().get_active_effects()])

    prompt = battle.prepare_enemy_turn()
    if prompt.needs_defense:
        print(f"[Defense Prompt] word='{prompt.word}', time={prompt.time_limit}s")
        enemy_res = battle.resolve_enemy_turn_with_word(prompt.word)  # 100% accuracy test
    else:
        enemy_res = battle.resolve_enemy_turn(0.0)
    print("[Enemy]", enemy_res.message)
    print("Player HP:", battle.get_player().get_hp(), "/", battle.get_player().get_max_hp())

    print("\nSUCCESS: C++ <-> Python (rpg_core) bridge works!")


if __name__ == "__main__":
    main()
