import os
import sys

FRONTEND_DIR = os.path.dirname(os.path.abspath(__file__))
if FRONTEND_DIR not in sys.path:
    sys.path.insert(0, FRONTEND_DIR)

import rpg_core


def main() -> None:
    rpg_core.AbilityDatabase.init()

    player_cfg = rpg_core.CharacterConfig("Hero Sandwich", 130, 10, 100, 22, [1, 10, 4, 12])
    enemy_cfg = rpg_core.CharacterConfig("Hot-Dog Boss", 145, 10, 100, 24, [1, 20, 21, 22])

    words_path = os.path.join(os.path.dirname(FRONTEND_DIR), "data", "defense_words.txt")
    battle = rpg_core.create_battle(
        player_cfg,
        enemy_cfg,
        use_boss_ai=True,
        difficulty=rpg_core.WordDifficulty.Level2,
        words_file_path=words_path,
    )

    start_res = battle.start_player_turn()
    print("[Start]", start_res.message)
    print("Assigned battle words:", battle.get_current_turn_words())

    player_res = battle.execute_player_ability(12, True)  # Patty Smash (Stun!)
    print("[Player]", player_res.message)
    print("Enemy effects:", [(e.type, e.power, e.remaining) for e in battle.get_enemy().get_active_effects()])

    prompt = battle.prepare_enemy_turn()
    enemy_res = battle.resolve_enemy_turn(0.0)
    print("[Enemy]", enemy_res.message)

    print("\nSUCCESS: Updated C++ <-> Python bridge works!")


if __name__ == "__main__":
    main()
