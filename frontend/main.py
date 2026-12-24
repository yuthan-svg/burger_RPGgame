import math
import os
import sys
from dataclasses import dataclass

import pygame

FRONTEND_DIR = os.path.dirname(os.path.abspath(__file__))
if FRONTEND_DIR not in sys.path:
    sys.path.insert(0, FRONTEND_DIR)

import rpg_core
import ui_draw as ui

WINDOW_W = 1120
WINDOW_H = 680
FPS = 60

# Гравці, за яких можна грати (3 боси + головний герой)
PLAYABLE_FIGHTERS = [
    {
        "key": "sandwich",
        "name": "Hero Sandwich",
        "sub": "Balanced | Burn + Heal + Stun",
        "cfg": ("Hero Sandwich", 135, 10, 100, 22, [1, 10, 4, 12]),
    },
    {
        "key": "burger",
        "name": "Burger",
        "sub": "Tanky | Burn + Regen 3x10 + Stun",
        "cfg": ("Burger", 135, 9, 100, 22, [1, 10, 11, 12]),
    },
    {
        "key": "hotdog",
        "name": "Hot-Dog",
        "sub": "Aggressive | Burn + Vampire/Bleed",
        "cfg": ("Hot-Dog", 145, 10, 100, 24, [1, 20, 21, 22]),
    },
    {
        "key": "sushi",
        "name": "Sushi Duo",
        "sub": "Tactical | Poison + Cleanse + Swap",
        "cfg": ("Sushi Duo", 150, 9, 110, 25, [1, 30, 31, 32]),
    },
]

# Суперники (моб + 3 боси)
ENEMY_FIGHTERS = [
    {
        "key": "fries",
        "name": "Minion Fries",
        "sub": "SimpleAI | Freeburn (50% Burn)",
        "cfg": ("Minion Fries", 85, 6, 60, 15, [1, 2]),
        "boss_ai": False,
    },
    {
        "key": "burger",
        "name": "Burger Boss",
        "sub": "BossAI | Burn + Regen + Stun",
        "cfg": ("Burger Boss", 135, 9, 100, 22, [1, 10, 11, 12]),
        "boss_ai": True,
    },
    {
        "key": "hotdog",
        "name": "Hot-Dog Boss",
        "sub": "BossAI | Burn + Vampire/Bleed",
        "cfg": ("Hot-Dog Boss", 145, 10, 100, 24, [1, 20, 21, 22]),
        "boss_ai": True,
    },
    {
        "key": "sushi",
        "name": "Sushi Duo",
        "sub": "BossAI | Poison + Cleanse + Swap",
        "cfg": ("Sushi Duo", 150, 9, 110, 25, [1, 30, 31, 32]),
        "boss_ai": True,
    },
]


@dataclass
class FloatingText:
    text: str
    x: float
    y: float
    color: tuple[int, int, int]
    life: float = 1.1


class BurgerRPGApp:
    def __init__(self) -> None:
        pygame.init()
        pygame.display.set_caption("Burger Typing Combat RPG — Beta")
        self.screen = pygame.display.set_mode((WINDOW_W, WINDOW_H))
        self.clock = pygame.time.Clock()

        self.font_title = pygame.font.SysFont("segoeui", 32, bold=True)
        self.font_big = pygame.font.SysFont("consolas", 32, bold=True)
        self.font_med = pygame.font.SysFont("segoeui", 20, bold=True)
        self.font_word = pygame.font.SysFont("consolas", 19, bold=True)
        self.font_small = pygame.font.SysFont("segoeui", 15)
        self.font_badge = pygame.font.SysFont("segoeui", 13, bold=True)

        rpg_core.AbilityDatabase.init()

        self.phase = "SELECT_PLAYER"
        self.player_idx = 0
        self.enemy_idx = 1
        self.player_sprite_key = "sandwich"
        self.enemy_sprite_key = "burger"
        self.battle: rpg_core.Battle | None = None

        self.typed_text = ""
        self.timer_left = 0.0
        self.timer_max = 5.0
        self.pause_left = 0.0

        self.defense_prompt: rpg_core.DefensePrompt | None = None
        self.battle_log: list[str] = []
        self.floating_texts: list[FloatingText] = []

        self.player_shake = 0.0
        self.enemy_shake = 0.0
        self.anim_time = 0.0

        self.select_cards = [pygame.Rect(55 + i * 258, 220, 238, 245) for i in range(4)]

    def add_log(self, msg: str) -> None:
        if not msg:
            return
        self.battle_log.append(msg)
        if len(self.battle_log) > 4:
            self.battle_log = self.battle_log[-4:]

    def spawn_float(self, text: str, x: float, y: float, color: tuple[int, int, int]) -> None:
        self.floating_texts.append(FloatingText(text=text, x=x, y=y, color=color))

    def start_battle(self, player_idx: int, enemy_idx: int) -> None:
        self.player_idx = player_idx
        self.enemy_idx = enemy_idx

        p_spec = PLAYABLE_FIGHTERS[player_idx]
        e_spec = ENEMY_FIGHTERS[enemy_idx]

        self.player_sprite_key = p_spec["key"]
        self.enemy_sprite_key = e_spec["key"]

        p_name, p_hp, p_dmg, p_stam, p_reg, p_abs = p_spec["cfg"]
        e_name, e_hp, e_dmg, e_stam, e_reg, e_abs = e_spec["cfg"]
        if p_name == e_name:
            e_name = f"Evil {e_name}"

        player_cfg = rpg_core.CharacterConfig(p_name, p_hp, p_dmg, p_stam, p_reg, p_abs)
        enemy_cfg = rpg_core.CharacterConfig(e_name, e_hp, e_dmg, e_stam, e_reg, e_abs)

        words_path = os.path.join(os.path.dirname(FRONTEND_DIR), "data", "defense_words.txt")
        self.battle = rpg_core.create_battle(
            player_cfg,
            enemy_cfg,
            use_boss_ai=e_spec["boss_ai"],
            difficulty=rpg_core.WordDifficulty.Level2,
            words_file_path=words_path,
        )
        self.battle_log.clear()
        self.floating_texts.clear()
        self.begin_player_turn()

    def begin_player_turn(self) -> None:
        assert self.battle is not None
        res = self.battle.start_player_turn()
        if res.damage_dealt > 0:
            self.player_shake = 0.25
            self.spawn_float(f"-{res.damage_dealt}", 270, 190, ui.TEXT_RED)
        if res.healed_amount > 0:
            self.spawn_float(f"+{res.healed_amount}", 270, 190, ui.TEXT_GREEN)
        self.add_log(res.message)

        if self.battle.is_finished():
            self.phase = "GAME_OVER"
            return

        if res.skipped_by_stun:
            self.spawn_float("STUNNED!", 270, 155, ui.TEXT_AMBER)
            self.typed_text = ""
            self.phase = "PAUSE_TO_ENEMY"
            self.pause_left = 1.1
            return

        self.typed_text = ""
        self.timer_max = self.battle.get_round_time()
        self.timer_left = self.timer_max
        self.phase = "PLAYER_TURN"

    def try_cast_from_typed(self) -> None:
        assert self.battle is not None
        typed_clean = self.typed_text.strip().lower()
        if not typed_clean:
            return

        player = self.battle.get_player()
        turn_words = self.battle.get_current_turn_words()
        for ab_id in player.get_ability_ids():
            ab = rpg_core.AbilityDatabase.get_by_id(ab_id)
            if not player.can_use(ab):
                continue
            word = turn_words.get(ab_id, ab.get_word()).lower()
            if typed_clean == word:
                res = self.battle.execute_player_ability(ab_id, True)
                self.add_log(res.message)
                if res.damage_dealt > 0:
                    self.enemy_shake = 0.3
                    self.spawn_float(f"-{res.damage_dealt}", 840, 190, ui.TEXT_AMBER)
                if res.healed_amount > 0:
                    self.spawn_float(f"+{res.healed_amount}", 270, 190, ui.TEXT_GREEN)

                self.typed_text = ""
                if self.battle.is_finished():
                    self.phase = "GAME_OVER"
                else:
                    self.phase = "PAUSE_TO_ENEMY"
                    self.pause_left = 0.85
                return

    def begin_enemy_turn(self) -> None:
        assert self.battle is not None
        enemy_hp_before = self.battle.get_enemy().get_hp()
        prompt = self.battle.prepare_enemy_turn()
        hp_delta = self.battle.get_enemy().get_hp() - enemy_hp_before
        if hp_delta < 0:
            self.enemy_shake = 0.25
            self.spawn_float(f"{hp_delta}", 840, 190, ui.TEXT_RED)
            self.add_log(f"{self.battle.get_enemy().get_name()} took {-hp_delta} effect damage.")
        elif hp_delta > 0:
            self.spawn_float(f"+{hp_delta}", 840, 190, ui.TEXT_GREEN)

        if self.battle.is_finished():
            self.phase = "GAME_OVER"
            return

        if prompt.needs_defense:
            self.defense_prompt = prompt
            self.typed_text = ""
            self.timer_max = prompt.time_limit
            self.timer_left = prompt.time_limit
            self.phase = "DEFENSE_TURN"
        else:
            res = self.battle.resolve_enemy_turn(0.0)
            self.add_log(res.message)
            if res.skipped_by_stun:
                self.spawn_float("STUNNED!", 840, 155, ui.TEXT_AMBER)
            if res.healed_amount > 0:
                self.spawn_float(f"+{res.healed_amount}", 840, 190, ui.TEXT_GREEN)
            if self.battle.is_finished():
                self.phase = "GAME_OVER"
            else:
                self.phase = "PAUSE_TO_PLAYER"
                self.pause_left = 0.95

    def finish_defense_turn(self) -> None:
        assert self.battle is not None
        res = self.battle.resolve_enemy_turn_with_word(self.typed_text)
        self.add_log(res.message)
        if res.damage_dealt > 0:
            self.player_shake = 0.3
            self.spawn_float(f"-{res.damage_dealt}", 270, 190, ui.TEXT_RED)
        if res.healed_amount > 0:
            self.spawn_float(f"+{res.healed_amount}", 840, 190, ui.TEXT_GREEN)
        if res.blocked_percent > 0:
            self.spawn_float(f"BLOCK {int(round(res.blocked_percent * 100))}%", 270, 155, ui.TEXT_BLUE)

        self.typed_text = ""
        self.defense_prompt = None
        if self.battle.is_finished():
            self.phase = "GAME_OVER"
        else:
            self.phase = "PAUSE_TO_PLAYER"
            self.pause_left = 0.95

    def handle_event(self, event: pygame.event.Event) -> bool:
        if event.type == pygame.QUIT:
            return False

        if self.phase == "SELECT_PLAYER":
            if event.type == pygame.KEYDOWN:
                for i, key in enumerate((pygame.K_1, pygame.K_2, pygame.K_3, pygame.K_4)):
                    if event.key == key:
                        self.player_idx = i
                        self.phase = "SELECT_ENEMY"
            elif event.type == pygame.MOUSEBUTTONDOWN and event.button == 1:
                for i, rect in enumerate(self.select_cards):
                    if rect.collidepoint(event.pos):
                        self.player_idx = i
                        self.phase = "SELECT_ENEMY"
            return True

        if self.phase == "SELECT_ENEMY":
            if event.type == pygame.KEYDOWN:
                if event.key == pygame.K_ESCAPE:
                    self.phase = "SELECT_PLAYER"
                for i, key in enumerate((pygame.K_1, pygame.K_2, pygame.K_3, pygame.K_4)):
                    if event.key == key:
                        self.start_battle(self.player_idx, i)
            elif event.type == pygame.MOUSEBUTTONDOWN and event.button == 1:
                for i, rect in enumerate(self.select_cards):
                    if rect.collidepoint(event.pos):
                        self.start_battle(self.player_idx, i)
            return True

        if self.phase == "GAME_OVER":
            if event.type == pygame.KEYDOWN:
                if event.key in (pygame.K_RETURN, pygame.K_r):
                    self.start_battle(self.player_idx, self.enemy_idx)
                elif event.key == pygame.K_ESCAPE:
                    self.phase = "SELECT_PLAYER"
            return True

        if event.type == pygame.KEYDOWN and self.phase in ("PLAYER_TURN", "DEFENSE_TURN"):
            if event.key == pygame.K_BACKSPACE:
                self.typed_text = self.typed_text[:-1]
            elif event.key == pygame.K_ESCAPE:
                self.typed_text = ""
            elif event.key == pygame.K_RETURN and self.phase == "DEFENSE_TURN":
                self.finish_defense_turn()
            elif event.unicode and (event.unicode.isalpha() or event.unicode == " "):
                if len(self.typed_text) < 28:
                    self.typed_text += event.unicode.lower()
                    if self.phase == "PLAYER_TURN":
                        self.try_cast_from_typed()
                    elif self.phase == "DEFENSE_TURN" and self.defense_prompt is not None:
                        if self.typed_text.strip().lower() == self.defense_prompt.word.lower():
                            self.finish_defense_turn()
        return True

    def update(self, dt: float) -> None:
        self.anim_time += dt
        self.player_shake = max(0.0, self.player_shake - dt)
        self.enemy_shake = max(0.0, self.enemy_shake - dt)

        for ft in self.floating_texts:
            ft.y -= 42.0 * dt
            ft.life -= dt
        self.floating_texts = [ft for ft in self.floating_texts if ft.life > 0]

        if self.phase == "PLAYER_TURN" and self.battle is not None:
            self.timer_left -= dt
            if self.timer_left <= 0.0:
                res = self.battle.skip_failed_player_turn()
                self.add_log(res.message)
                self.spawn_float("TIME'S UP!", 270, 175, ui.TEXT_RED)
                self.typed_text = ""
                self.phase = "PAUSE_TO_ENEMY"
                self.pause_left = 0.75

        elif self.phase == "PAUSE_TO_ENEMY":
            self.pause_left -= dt
            if self.pause_left <= 0.0:
                self.begin_enemy_turn()

        elif self.phase == "DEFENSE_TURN":
            self.timer_left -= dt
            if self.timer_left <= 0.0:
                self.finish_defense_turn()

        elif self.phase == "PAUSE_TO_PLAYER":
            self.pause_left -= dt
            if self.pause_left <= 0.0:
                self.begin_player_turn()

    def draw_fighter_select_screen(self, picking_enemy: bool) -> None:
        self.screen.fill(ui.BG_COLOR)
        if not picking_enemy:
            title_str = "STEP 1: CHOOSE YOUR FIGHTER"
            title_col = ui.TEXT_GREEN
            sub_str = "Click a card or press 1 / 2 / 3 / 4"
            roster = PLAYABLE_FIGHTERS
        else:
            chosen = PLAYABLE_FIGHTERS[self.player_idx]["name"]
            title_str = f"STEP 2: CHOOSE OPPONENT  (Playing as: {chosen})"
            title_col = ui.TEXT_AMBER
            sub_str = "Click an opponent or press 1 / 2 / 3 / 4   |   ESC to go back"
            roster = ENEMY_FIGHTERS

        title = self.font_title.render(title_str, True, title_col)
        sub = self.font_small.render(sub_str, True, ui.TEXT_MUTED)
        self.screen.blit(title, (WINDOW_W // 2 - title.get_width() // 2, 68))
        self.screen.blit(sub, (WINDOW_W // 2 - sub.get_width() // 2, 118))

        mouse = pygame.mouse.get_pos()
        for i, spec in enumerate(roster):
            rect = self.select_cards[i]
            hovered = rect.collidepoint(mouse)
            hover_col = ui.CARD_ULT_BORDER if picking_enemy else ui.CARD_MATCH_BORDER
            border = hover_col if hovered else ui.PANEL_BORDER
            pygame.draw.rect(self.screen, ui.PANEL_BG, rect, border_radius=14)
            pygame.draw.rect(self.screen, border, rect, width=3 if hovered else 2, border_radius=14)

            ui.draw_character_sprite(
                self.screen,
                spec["key"],
                rect.centerx,
                rect.y + 92,
                math.sin(self.anim_time * 3 + i) * 3,
            )
            t_surf = self.font_med.render(f"[{i + 1}] {spec['name']}", True, ui.TEXT_PRIMARY)
            s_surf = self.font_badge.render(spec["sub"], True, ui.TEXT_MUTED)
            hp_val = spec["cfg"][1]
            dmg_val = spec["cfg"][2]
            stat_surf = self.font_badge.render(f"HP: {hp_val}  |  Base DMG: {dmg_val}", True, ui.TEXT_BLUE)

            self.screen.blit(t_surf, (rect.centerx - t_surf.get_width() // 2, rect.y + 158))
            self.screen.blit(s_surf, (rect.centerx - s_surf.get_width() // 2, rect.y + 188))
            self.screen.blit(stat_surf, (rect.centerx - stat_surf.get_width() // 2, rect.y + 214))

    def draw_battle_screen(self) -> None:
        assert self.battle is not None
        self.screen.fill(ui.BG_COLOR)

        player = self.battle.get_player()
        enemy = self.battle.get_enemy()

        turn_txt = self.font_med.render(f"TURN {self.battle.get_turn_number()}", True, ui.TEXT_AMBER)
        self.screen.blit(turn_txt, (WINDOW_W // 2 - turn_txt.get_width() // 2, 16))

        # Player Stats
        p_name = self.font_med.render(player.get_name(), True, ui.TEXT_PRIMARY)
        self.screen.blit(p_name, (50, 20))
        p_hp_color = ui.HP_LOW_COLOR if player.get_hp() <= player.get_max_hp() * 0.3 else ui.HP_COLOR
        ui.draw_bar(
            self.screen,
            pygame.Rect(50, 54, 340, 26),
            player.get_hp(),
            player.get_max_hp(),
            p_hp_color,
            f"HP {player.get_hp()} / {player.get_max_hp()}",
            self.font_badge,
        )
        ui.draw_bar(
            self.screen,
            pygame.Rect(50, 88, 340, 22),
            player.get_stamina(),
            player.get_max_stamina(),
            ui.STAMINA_COLOR,
            f"STAMINA {player.get_stamina()} / {player.get_max_stamina()}",
            self.font_badge,
        )
        ui.draw_effect_badges(self.screen, 50, 118, player.get_active_effects(), self.font_badge)

        # Enemy Stats
        e_name = self.font_med.render(enemy.get_name(), True, ui.TEXT_PRIMARY)
        self.screen.blit(e_name, (WINDOW_W - 50 - e_name.get_width(), 20))
        e_hp_color = ui.HP_LOW_COLOR if enemy.get_hp() <= enemy.get_max_hp() * 0.3 else ui.HP_COLOR
        ui.draw_bar(
            self.screen,
            pygame.Rect(WINDOW_W - 390, 54, 340, 26),
            enemy.get_hp(),
            enemy.get_max_hp(),
            e_hp_color,
            f"HP {enemy.get_hp()} / {enemy.get_max_hp()}",
            self.font_badge,
        )
        ui.draw_bar(
            self.screen,
            pygame.Rect(WINDOW_W - 390, 88, 340, 22),
            enemy.get_stamina(),
            enemy.get_max_stamina(),
            ui.STAMINA_COLOR,
            f"STAMINA {enemy.get_stamina()} / {enemy.get_max_stamina()}",
            self.font_badge,
        )
        ui.draw_effect_badges(self.screen, WINDOW_W - 390, 118, enemy.get_active_effects(), self.font_badge)

        # Sprites
        p_shake_x = int(math.sin(self.anim_time * 60) * 9) if self.player_shake > 0 else 0
        e_shake_x = int(math.sin(self.anim_time * 60) * 9) if self.enemy_shake > 0 else 0
        bob = math.sin(self.anim_time * 3.0) * 4.0

        ui.draw_character_sprite(self.screen, self.player_sprite_key, 265 + p_shake_x, 260, bob)
        ui.draw_character_sprite(self.screen, self.enemy_sprite_key, 855 + e_shake_x, 260, -bob)

        # Battle Log
        log_rect = pygame.Rect(380, 165, 360, 135)
        pygame.draw.rect(self.screen, ui.PANEL_BG, log_rect, border_radius=10)
        pygame.draw.rect(self.screen, ui.PANEL_BORDER, log_rect, width=2, border_radius=10)
        for i, line in enumerate(self.battle_log):
            color = ui.TEXT_PRIMARY if i == len(self.battle_log) - 1 else ui.TEXT_MUTED
            clipped = line if len(line) <= 46 else line[:43] + "..."
            surf = self.font_badge.render(clipped, True, color)
            self.screen.blit(surf, (log_rect.x + 12, log_rect.y + 12 + i * 28))

        # Word Curse Warning Banner
        if self.phase == "PLAYER_TURN":
            if self.battle.are_words_harder_this_turn():
                warn = self.font_badge.render("BLEED CURSE: ALL ABILITY WORDS ARE +1 LEVEL HARDER THIS ROUND!", True, ui.TEXT_RED)
                self.screen.blit(warn, (WINDOW_W // 2 - warn.get_width() // 2, 336))
            elif self.battle.are_words_swapped_this_turn():
                warn = self.font_badge.render("SUSHI TEMPEST: ABILITY WORDS SWAPPED PLACES THIS ROUND!", True, ui.TEXT_AMBER)
                self.screen.blit(warn, (WINDOW_W // 2 - warn.get_width() // 2, 336))

        # Timer Bar + Input Buffer
        if self.phase in ("PLAYER_TURN", "DEFENSE_TURN"):
            t_color = ui.TIMER_DANGER if self.timer_left <= 1.5 else ui.TIMER_COLOR
            ui.draw_bar(
                self.screen,
                pygame.Rect(210, 362, 700, 26),
                self.timer_left,
                self.timer_max,
                t_color,
                f"TIME LEFT: {max(0.0, self.timer_left):.1f}s",
                self.font_badge,
            )

            input_rect = pygame.Rect(310, 402, 500, 44)
            pygame.draw.rect(self.screen, ui.BAR_BG, input_rect, border_radius=10)
            border_c = ui.TEXT_RED if self.phase == "DEFENSE_TURN" else ui.TEXT_BLUE
            pygame.draw.rect(self.screen, border_c, input_rect, width=2, border_radius=10)
            display_str = self.typed_text + ("_" if int(self.anim_time * 2) % 2 == 0 else "")
            in_surf = self.font_word.render(
                display_str or "Start typing...",
                True,
                ui.TEXT_PRIMARY if self.typed_text else ui.TEXT_MUTED,
            )
            self.screen.blit(in_surf, (input_rect.centerx - in_surf.get_width() // 2, input_rect.centery - in_surf.get_height() // 2))

        # Bottom Section
        if self.phase == "DEFENSE_TURN" and self.defense_prompt is not None:
            def_panel = pygame.Rect(140, 468, 840, 178)
            pygame.draw.rect(self.screen, (52, 24, 30), def_panel, border_radius=14)
            pygame.draw.rect(self.screen, ui.TEXT_RED, def_panel, width=3, border_radius=14)

            header = self.font_med.render(
                f"INCOMING: {self.defense_prompt.enemy_ability_name.upper()}! TYPE TO BLOCK (ENTER TO SUBMIT)",
                True,
                ui.TEXT_AMBER,
            )
            self.screen.blit(header, (def_panel.centerx - header.get_width() // 2, def_panel.y + 18))

            ui.draw_highlighted_word(
                self.screen,
                self.font_big,
                self.defense_prompt.word,
                self.typed_text,
                def_panel.centerx,
                def_panel.y + 72,
            )

            live_ratio = rpg_core.WordBank.calculate_defense_ratio(self.defense_prompt.word, self.typed_text)
            live_block = int(round(live_ratio * 75.0))
            acc_surf = self.font_small.render(
                f"Current block: {live_block}%  (accuracy {int(round(live_ratio * 100))}%)",
                True,
                ui.TEXT_BLUE,
            )
            self.screen.blit(acc_surf, (def_panel.centerx - acc_surf.get_width() // 2, def_panel.y + 134))
        else:
            ability_ids = player.get_ability_ids()
            turn_words = self.battle.get_current_turn_words()
            count = len(ability_ids)
            if count > 0:
                gap = 16
                card_w = min(225, (WINDOW_W - 60 - gap * (count - 1)) // count)
                total_w = card_w * count + gap * (count - 1)
                start_x = (WINDOW_W - total_w) // 2

                for idx, ab_id in enumerate(ability_ids):
                    ab = rpg_core.AbilityDatabase.get_by_id(ab_id)
                    cd = player.get_ability_cooldown(ab_id)
                    can_cast = player.can_use(ab) and self.phase == "PLAYER_TURN"
                    word = turn_words.get(ab_id, ab.get_word())
                    is_ult = ab.get_word_level() == rpg_core.WordDifficulty.Level3

                    typed_l = self.typed_text.lower()
                    matches_prefix = bool(typed_l) and word.lower().startswith(typed_l) and can_cast

                    rect = pygame.Rect(start_x + idx * (card_w + gap), 476, card_w, 168)
                    bg = ui.CARD_BG if can_cast else ui.CARD_DISABLED_BG
                    if matches_prefix:
                        border = ui.CARD_MATCH_BORDER
                    elif is_ult and can_cast:
                        border = ui.CARD_ULT_BORDER
                    else:
                        border = ui.PANEL_BORDER

                    pygame.draw.rect(self.screen, bg, rect, border_radius=12)
                    pygame.draw.rect(self.screen, border, rect, width=3 if matches_prefix else 2, border_radius=12)

                    word_font = self.font_word if len(word) <= 13 else self.font_badge
                    if matches_prefix:
                        ui.draw_highlighted_word(self.screen, word_font, word, self.typed_text, rect.centerx, rect.y + 18)
                    else:
                        w_surf = word_font.render(word, True, ui.TEXT_PRIMARY if can_cast else ui.TEXT_MUTED)
                        self.screen.blit(w_surf, (rect.centerx - w_surf.get_width() // 2, rect.y + 18))

                    pygame.draw.line(self.screen, ui.PANEL_BORDER, (rect.x + 12, rect.y + 52), (rect.right - 12, rect.y + 52), 1)

                    name_surf = self.font_small.render(ab.get_name(), True, ui.TEXT_AMBER if is_ult else ui.TEXT_PRIMARY)
                    self.screen.blit(name_surf, (rect.centerx - name_surf.get_width() // 2, rect.y + 64))

                    if cd > 0:
                        cost_txt = f"COOLDOWN: {cd}t"
                        cost_color = ui.TEXT_RED
                    else:
                        cost_color = ui.TEXT_BLUE if can_cast else ui.TEXT_RED
                        cost_txt = "FREE" if ab.get_stamina_cost() == 0 else f"Stamina: {ab.get_stamina_cost()}"
                    cost_surf = self.font_badge.render(cost_txt, True, cost_color)
                    self.screen.blit(cost_surf, (rect.centerx - cost_surf.get_width() // 2, rect.y + 98))

                    tag = "ULTIMATE (Lvl 3)" if is_ult else f"Power: {ab.get_power()}"
                    tag_surf = self.font_badge.render(tag, True, ui.TEXT_MUTED)
                    self.screen.blit(tag_surf, (rect.centerx - tag_surf.get_width() // 2, rect.y + 128))

        for ft in self.floating_texts:
            surf = self.font_med.render(ft.text, True, ft.color)
            self.screen.blit(surf, (int(ft.x - surf.get_width() // 2), int(ft.y)))

        if self.phase == "GAME_OVER":
            overlay = pygame.Surface((WINDOW_W, WINDOW_H), pygame.SRCALPHA)
            overlay.fill((10, 12, 20, 195))
            self.screen.blit(overlay, (0, 0))

            won = self.battle.get_state() == rpg_core.BattleState.Victory
            banner = self.font_title.render("VICTORY!" if won else "DEFEAT!", True, ui.TEXT_GREEN if won else ui.TEXT_RED)
            info = self.font_med.render("Press ENTER / R to Rematch  |  ESC to Character Select", True, ui.TEXT_PRIMARY)
            self.screen.blit(banner, (WINDOW_W // 2 - banner.get_width() // 2, WINDOW_H // 2 - 55))
            self.screen.blit(info, (WINDOW_W // 2 - info.get_width() // 2, WINDOW_H // 2 + 12))

    def run(self) -> None:
        running = True
        while running:
            dt = self.clock.tick(FPS) / 1000.0
            for event in pygame.event.get():
                if not self.handle_event(event):
                    running = False
                    break
            self.update(dt)

            if self.phase == "SELECT_PLAYER":
                self.draw_fighter_select_screen(picking_enemy=False)
            elif self.phase == "SELECT_ENEMY":
                self.draw_fighter_select_screen(picking_enemy=True)
            else:
                self.draw_battle_screen()

            pygame.display.flip()

        pygame.quit()


if __name__ == "__main__":
    BurgerRPGApp().run()
