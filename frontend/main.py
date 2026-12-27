import math
import os
import sys
from dataclasses import dataclass

import pygame

FRONTEND_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_ROOT = os.path.dirname(FRONTEND_DIR)
if FRONTEND_DIR not in sys.path:
    sys.path.insert(0, FRONTEND_DIR)

import rpg_core
import ui_draw as ui

WINDOW_W = 1120
WINDOW_H = 680
FPS = 60

PLAYABLE_FIGHTERS = [
    {
        "key": "sandwich",
        "name": "Hero Sandwich",
        "sub": "Burn + Heal + Stun",
        "cfg": ("Hero Sandwich", 135, 10, 100, 11, [1, 10, 4, 12]),
    },
    {
        "key": "burger",
        "name": "Burger",
        "sub": "Burn + Regen + Stun",
        "cfg": ("Burger", 145, 10, 100, 11, [1, 10, 11, 12]),
    },
    {
        "key": "hotdog",
        "name": "Hot-Dog",
        "sub": "Burn + Vampire/Bleed",
        "cfg": ("Hot-Dog", 150, 11, 100, 12, [1, 20, 21, 22]),
    },
    {
        "key": "sushi",
        "name": "Sushi Duo",
        "sub": "Poison + Cleanse + Memory",
        "cfg": ("Sushi Duo", 155, 10, 110, 13, [1, 30, 31, 32]),
    },
]

ENEMY_FIGHTERS = [
    {
        "key": "fries",
        "name": "Minion Fries",
        "sub": "SimpleAI | Freeburn",
        "cfg": ("Minion Fries", 85, 6, 60, 8, [1, 2]),
        "boss_ai": False,
    },
    {
        "key": "burger",
        "name": "Burger Boss",
        "sub": "BossAI | Regen + Stun",
        "cfg": ("Burger Boss", 165, 12, 110, 11, [1, 10, 11, 12]),
        "boss_ai": True,
    },
    {
        "key": "hotdog",
        "name": "Hot-Dog Boss",
        "sub": "BossAI | Vampire + Bleed",
        "cfg": ("Hot-Dog Boss", 190, 14, 120, 12, [1, 20, 21, 22]),
        "boss_ai": True,
    },
    {
        "key": "sushi",
        "name": "Sushi Duo",
        "sub": "BossAI | Poison + Half-Word",
        "cfg": ("Sushi Duo", 220, 15, 130, 13, [1, 30, 31, 32]),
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
        pygame.display.set_caption("Burger Typing Combat RPG — Pixel Edition")
        self.screen = pygame.display.set_mode((WINDOW_W, WINDOW_H))
        self.clock = pygame.time.Clock()

        # Піксельний моноширинний шрифт для ретро-аркадного стилю
        self.font_title = pygame.font.SysFont("consolas", 32, bold=True)
        self.font_big = pygame.font.SysFont("consolas", 30, bold=True)
        self.font_med = pygame.font.SysFont("consolas", 20, bold=True)
        self.font_word = pygame.font.SysFont("consolas", 19, bold=True)
        self.font_small = pygame.font.SysFont("consolas", 15, bold=True)
        self.font_badge = pygame.font.SysFont("consolas", 13, bold=True)

        rpg_core.AbilityDatabase.init()

        self.words_path = os.path.join(PROJECT_ROOT, "data", "defense_words.txt")
        self.save_path = os.path.join(PROJECT_ROOT, "data", "save.txt")
        self.campaign = rpg_core.Campaign(self.save_path)

        # Стан екранів: MAIN_MENU, CAMPAIGN_MAP, SELECT_PLAYER, SELECT_ENEMY,
        # PLAYER_TURN, PAUSE_TO_ENEMY, DEFENSE_TURN, PAUSE_TO_PLAYER, GAME_OVER
        self.phase = "MAIN_MENU"
        self.menu_cursor = 0
        self.in_campaign_battle = False
        self.selected_stage_idx = min(self.campaign.get_current_stage(), self.campaign.get_total_stages() - 1)
        self.last_reward_text = ""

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

        # Вертикальні кнопки головного меню
        self.menu_buttons = [pygame.Rect(WINDOW_W // 2 - 210, 240 + i * 74, 420, 56) for i in range(4)]
        self.select_cards = [pygame.Rect(55 + i * 258, 210, 238, 265) for i in range(4)]

        # Координати 6 точок на карті-драбинці (зигзаг-крива зліва направо)
        self.map_nodes = [
            (130, 395),
            (300, 255),
            (470, 395),
            (640, 255),
            (810, 395),
            (980, 255),
        ]
        self.btn_map_fight = pygame.Rect(WINDOW_W // 2 - 190, 565, 380, 56)
        self.btn_map_back = pygame.Rect(45, 572, 180, 44)

    def add_log(self, msg: str) -> None:
        if not msg:
            return
        self.battle_log.append(msg)
        if len(self.battle_log) > 4:
            self.battle_log = self.battle_log[-4:]

    def spawn_float(self, text: str, x: float, y: float, color: tuple[int, int, int]) -> None:
        self.floating_texts.append(FloatingText(text=text, x=x, y=y, color=color))

    def start_campaign_stage(self, stage_idx: int) -> None:
        self.in_campaign_battle = True
        self.selected_stage_idx = stage_idx
        self.last_reward_text = ""

        enc = self.campaign.get_stage(stage_idx)
        self.player_sprite_key = self.campaign.get_hero_sprite_key()
        self.enemy_sprite_key = enc.sprite_key

        self.battle = self.campaign.create_stage_battle(stage_idx, self.words_path)
        self.battle_log.clear()
        self.floating_texts.clear()
        self.begin_player_turn()

    def start_duel_battle(self, player_idx: int, enemy_idx: int) -> None:
        self.in_campaign_battle = False
        self.last_reward_text = ""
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

        self.battle = rpg_core.create_battle(
            player_cfg,
            enemy_cfg,
            use_boss_ai=e_spec["boss_ai"],
            difficulty=rpg_core.WordDifficulty.Level2,
            words_file_path=self.words_path,
        )
        self.battle_log.clear()
        self.floating_texts.clear()
        self.begin_player_turn()

    def on_battle_ended(self) -> None:
        self.phase = "GAME_OVER"
        if self.in_campaign_battle and self.battle is not None:
            if self.battle.get_state() == rpg_core.BattleState.Victory:
                self.last_reward_text = self.campaign.complete_stage(self.selected_stage_idx)
                self.selected_stage_idx = min(
                    self.campaign.get_current_stage(),
                    self.campaign.get_total_stages() - 1,
                )

    def begin_player_turn(self) -> None:
        assert self.battle is not None
        res = self.battle.start_player_turn()
        if res.damage_dealt > 0:
            self.player_shake = 0.25
            self.spawn_float(f"-{res.damage_dealt}", 270, 185, ui.TEXT_RED)
        if res.healed_amount > 0:
            self.spawn_float(f"+{res.healed_amount}", 270, 185, ui.TEXT_GREEN)
        self.add_log(res.message)

        if self.battle.is_finished():
            self.on_battle_ended()
            return

        if res.skipped_by_stun:
            self.spawn_float("STUNNED!", 270, 150, ui.TEXT_AMBER)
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
                    self.spawn_float(f"-{res.damage_dealt}", 845, 185, ui.TEXT_AMBER)
                if res.healed_amount > 0:
                    self.spawn_float(f"+{res.healed_amount}", 270, 185, ui.TEXT_GREEN)

                self.typed_text = ""
                if self.battle.is_finished():
                    self.on_battle_ended()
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
            self.spawn_float(f"{hp_delta}", 845, 185, ui.TEXT_RED)
            self.add_log(f"{self.battle.get_enemy().get_name()} took {-hp_delta} effect damage.")
        elif hp_delta > 0:
            self.spawn_float(f"+{hp_delta}", 845, 185, ui.TEXT_GREEN)

        if self.battle.is_finished():
            self.on_battle_ended()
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
                self.spawn_float("STUNNED!", 845, 150, ui.TEXT_AMBER)
            if res.healed_amount > 0:
                self.spawn_float(f"+{res.healed_amount}", 845, 185, ui.TEXT_GREEN)
            if self.battle.is_finished():
                self.on_battle_ended()
            else:
                self.phase = "PAUSE_TO_PLAYER"
                self.pause_left = 0.95

    def finish_defense_turn(self) -> None:
        assert self.battle is not None
        res = self.battle.resolve_enemy_turn_with_word(self.typed_text)
        self.add_log(res.message)
        if res.damage_dealt > 0:
            self.player_shake = 0.3
            self.spawn_float(f"-{res.damage_dealt}", 270, 185, ui.TEXT_RED)
        if res.healed_amount > 0:
            self.spawn_float(f"+{res.healed_amount}", 845, 185, ui.TEXT_GREEN)
        if res.blocked_percent > 0:
            self.spawn_float(f"BLOCK {int(round(res.blocked_percent * 100))}%", 270, 150, ui.TEXT_BLUE)

        self.typed_text = ""
        self.defense_prompt = None
        if self.battle.is_finished():
            self.on_battle_ended()
        else:
            self.phase = "PAUSE_TO_PLAYER"
            self.pause_left = 0.95

    def activate_menu_option(self, idx: int) -> bool:
        if idx == 0:
            self.selected_stage_idx = min(
                self.campaign.get_current_stage(),
                self.campaign.get_total_stages() - 1,
            )
            self.phase = "CAMPAIGN_MAP"
        elif idx == 1:
            self.campaign.reset_new_campaign()
            self.selected_stage_idx = 0
            self.phase = "CAMPAIGN_MAP"
        elif idx == 2:
            self.phase = "SELECT_PLAYER"
        elif idx == 3:
            return False
        return True

    def handle_event(self, event: pygame.event.Event) -> bool:
        if event.type == pygame.QUIT:
            return False

        if self.phase == "MAIN_MENU":
            if event.type == pygame.MOUSEMOTION:
                for i, rect in enumerate(self.menu_buttons):
                    if rect.collidepoint(event.pos):
                        self.menu_cursor = i
            elif event.type == pygame.MOUSEBUTTONDOWN and event.button == 1:
                for i, rect in enumerate(self.menu_buttons):
                    if rect.collidepoint(event.pos):
                        return self.activate_menu_option(i)
            elif event.type == pygame.KEYDOWN:
                if event.key == pygame.K_UP:
                    self.menu_cursor = (self.menu_cursor - 1) % 4
                elif event.key == pygame.K_DOWN:
                    self.menu_cursor = (self.menu_cursor + 1) % 4
                elif event.key == pygame.K_RETURN:
                    return self.activate_menu_option(self.menu_cursor)
            return True

        if self.phase == "CAMPAIGN_MAP":
            max_unlocked = min(self.campaign.get_current_stage(), self.campaign.get_total_stages() - 1)
            if event.type == pygame.KEYDOWN:
                if event.key == pygame.K_ESCAPE:
                    self.phase = "MAIN_MENU"
                elif event.key == pygame.K_LEFT:
                    self.selected_stage_idx = max(0, self.selected_stage_idx - 1)
                elif event.key == pygame.K_RIGHT:
                    self.selected_stage_idx = min(max_unlocked, self.selected_stage_idx + 1)
                elif event.key == pygame.K_RETURN:
                    self.start_campaign_stage(self.selected_stage_idx)
            elif event.type == pygame.MOUSEBUTTONDOWN and event.button == 1:
                if self.btn_map_back.collidepoint(event.pos):
                    self.phase = "MAIN_MENU"
                elif self.btn_map_fight.collidepoint(event.pos):
                    self.start_campaign_stage(self.selected_stage_idx)
                else:
                    for idx, (nx, ny) in enumerate(self.map_nodes):
                        node_rect = pygame.Rect(nx - 58, ny - 65, 116, 130)
                        if idx <= max_unlocked and node_rect.collidepoint(event.pos):
                            self.selected_stage_idx = idx
            return True

        if self.phase == "SELECT_PLAYER":
            if event.type == pygame.KEYDOWN:
                if event.key == pygame.K_ESCAPE:
                    self.phase = "MAIN_MENU"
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
                        self.start_duel_battle(self.player_idx, i)
            elif event.type == pygame.MOUSEBUTTONDOWN and event.button == 1:
                for i, rect in enumerate(self.select_cards):
                    if rect.collidepoint(event.pos):
                        self.start_duel_battle(self.player_idx, i)
            return True

        if self.phase == "GAME_OVER":
            if event.type == pygame.KEYDOWN:
                if event.key == pygame.K_RETURN:
                    if self.in_campaign_battle:
                        self.phase = "CAMPAIGN_MAP"
                    else:
                        self.start_duel_battle(self.player_idx, self.enemy_idx)
                elif event.key == pygame.K_r:
                    if self.in_campaign_battle:
                        self.start_campaign_stage(self.selected_stage_idx)
                    else:
                        self.start_duel_battle(self.player_idx, self.enemy_idx)
                elif event.key == pygame.K_ESCAPE:
                    self.phase = "CAMPAIGN_MAP" if self.in_campaign_battle else "MAIN_MENU"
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

    def draw_main_menu(self) -> None:
        ui.draw_pixel_background(self.screen, "menu_bg")

        # Decorative pixel sprites on the sides
        bob = math.sin(self.anim_time * 3.0) * 5.0
        ui.draw_character_sprite(self.screen, self.campaign.get_hero_sprite_key(), 170, 390, bob, size=144)
        ui.draw_character_sprite(self.screen, "sushi", WINDOW_W - 170, 390, -bob, size=144)

        title_box = pygame.Rect(WINDOW_W // 2 - 390, 76, 780, 92)
        ui.draw_pixel_box(self.screen, title_box, ui.PANEL_BG, ui.CARD_ULT_BORDER, border_w=4, shadow_offset=6)

        t1 = self.font_title.render("BURGER TYPING COMBAT RPG", True, ui.TEXT_AMBER)
        self.screen.blit(t1, (WINDOW_W // 2 - t1.get_width() // 2, title_box.centery - t1.get_height() // 2))

        stage_num = min(self.campaign.get_current_stage() + 1, self.campaign.get_total_stages())
        camp_label = (
            "CAMPAIGN (COMPLETED!)"
            if self.campaign.is_completed()
            else f"CAMPAIGN (STAGE {stage_num}/{self.campaign.get_total_stages()})"
        )
        labels = [
            camp_label,
            "NEW CAMPAIGN (RESET)",
            "FREE DUEL 1v1",
            "QUIT GAME",
        ]

        for i, rect in enumerate(self.menu_buttons):
            selected = i == self.menu_cursor
            bg = (36, 72, 50) if selected else ui.PANEL_BG
            border = ui.CARD_MATCH_BORDER if selected else ui.PANEL_BORDER
            ui.draw_pixel_box(self.screen, rect, bg, border, border_w=3, shadow_offset=5)

            prefix = "> " if selected else "  "
            suffix = " <" if selected else "  "
            txt = self.font_med.render(f"{prefix}{labels[i]}{suffix}", True, ui.TEXT_PRIMARY if selected else ui.TEXT_MUTED)
            self.screen.blit(txt, (rect.centerx - txt.get_width() // 2, rect.centery - txt.get_height() // 2))

        hint = self.font_badge.render("Use UP / DOWN + ENTER  or  Mouse Click", True, ui.TEXT_MUTED)
        self.screen.blit(hint, (WINDOW_W // 2 - hint.get_width() // 2, 608))

    def draw_campaign_map(self) -> None:
        ui.draw_pixel_background(self.screen, "menu_bg")

        # Top Hero Status Bar
        hero_panel = pygame.Rect(45, 20, WINDOW_W - 90, 122)
        ui.draw_pixel_box(self.screen, hero_panel, ui.PANEL_BG, ui.PANEL_BORDER, border_w=3, shadow_offset=5)

        ui.draw_character_sprite(self.screen, self.campaign.get_hero_sprite_key(), 104, 81, 0, size=88)
        h_title = self.font_med.render(
            f"HERO SANDWICH  [LVL {self.campaign.get_hero_level()}]   "
            f"MAX HP: {self.campaign.get_hero_max_hp()}   BASE DMG: {self.campaign.get_hero_base_damage()}",
            True,
            ui.TEXT_AMBER,
        )
        self.screen.blit(h_title, (162, 34))

        ings = self.campaign.get_collected_ingredients()
        ing_str = "INGREDIENTS: " + (" + ".join(ings) if ings else "None yet (defeat bosses!)")
        ing_surf = self.font_badge.render(ing_str, True, ui.TEXT_BLUE)
        self.screen.blit(ing_surf, (162, 70))

        ab_names = [rpg_core.AbilityDatabase.get_by_id(aid).get_name() for aid in self.campaign.get_hero_ability_ids()]
        ab_str = "ABILITIES: " + "  |  ".join(ab_names)
        ab_surf = self.font_badge.render(ab_str, True, ui.TEXT_GREEN)
        self.screen.blit(ab_surf, (162, 100))

        # Dotted pixel path between 6 stages
        stages = self.campaign.get_stages()
        curr_stage = self.campaign.get_current_stage()

        for i in range(len(self.map_nodes) - 1):
            x1, y1 = self.map_nodes[i]
            x2, y2 = self.map_nodes[i + 1]
            line_col = ui.TEXT_GREEN if i < curr_stage else ui.PANEL_BORDER
            steps = 12
            for s in range(steps + 1):
                px = int(x1 + (x2 - x1) * (s / steps))
                py = int(y1 + (y2 - y1) * (s / steps))
                pygame.draw.rect(self.screen, line_col, (px - 4, py - 4, 8, 8))

        # Draw 6 Stage Nodes
        for idx, enc in enumerate(stages):
            nx, ny = self.map_nodes[idx]
            is_beaten = idx < curr_stage
            is_unlocked = idx <= curr_stage
            is_selected = idx == self.selected_stage_idx

            node_rect = pygame.Rect(nx - 62, ny - 62, 124, 124)
            if is_selected:
                border = ui.CARD_ULT_BORDER
                bg = (38, 74, 52)
            elif is_beaten:
                border = ui.TEXT_GREEN
                bg = (24, 48, 40)
            elif is_unlocked:
                border = ui.TEXT_BLUE
                bg = ui.PANEL_BG
            else:
                border = ui.PANEL_BORDER
                bg = ui.CARD_DISABLED_BG

            ui.draw_pixel_box(self.screen, node_rect, bg, border, border_w=4 if is_selected else 2, shadow_offset=4)

            bob = math.sin(self.anim_time * 4) * 4 if is_selected else 0
            ui.draw_character_sprite(self.screen, enc.sprite_key, nx, ny - 8, bob, size=76)

            tag = "DONE" if is_beaten else ("NEXT" if idx == curr_stage else "LOCK")
            tag_col = ui.TEXT_GREEN if is_beaten else (ui.TEXT_AMBER if idx == curr_stage else ui.TEXT_MUTED)
            t_surf = self.font_badge.render(f"#{idx + 1} [{tag}]", True, tag_col)
            self.screen.blit(t_surf, (nx - t_surf.get_width() // 2, node_rect.bottom - 22))

            n_surf = self.font_badge.render(enc.enemy_name, True, ui.TEXT_PRIMARY if is_unlocked else ui.TEXT_MUTED)
            self.screen.blit(n_surf, (nx - n_surf.get_width() // 2, node_rect.bottom + 8))

        # Selected Stage Info Box + Fight Button
        sel_enc = stages[self.selected_stage_idx]
        info_txt = self.font_small.render(
            f"STAGE #{self.selected_stage_idx + 1}: {sel_enc.enemy_name.upper()} "
            f"(HP {sel_enc.max_hp}, DMG {sel_enc.base_damage})  -->  REWARD: {sel_enc.reward_text}",
            True,
            ui.TEXT_PRIMARY,
        )
        self.screen.blit(info_txt, (WINDOW_W // 2 - info_txt.get_width() // 2, 518))

        mouse = pygame.mouse.get_pos()
        ui.draw_pixel_box(
            self.screen,
            self.btn_map_back,
            (50, 58, 86) if self.btn_map_back.collidepoint(mouse) else ui.PANEL_BG,
            ui.PANEL_BORDER,
        )
        b_txt = self.font_small.render("< MENU (ESC)", True, ui.TEXT_PRIMARY)
        self.screen.blit(b_txt, (self.btn_map_back.centerx - b_txt.get_width() // 2, self.btn_map_back.centery - b_txt.get_height() // 2))

        fight_hover = self.btn_map_fight.collidepoint(mouse)
        ui.draw_pixel_box(
            self.screen,
            self.btn_map_fight,
            (32, 82, 56) if fight_hover else (24, 64, 44),
            ui.CARD_MATCH_BORDER,
            border_w=3,
        )
        f_txt = self.font_med.render("FIGHT STAGE! (ENTER)", True, ui.TEXT_PRIMARY)
        self.screen.blit(f_txt, (self.btn_map_fight.centerx - f_txt.get_width() // 2, self.btn_map_fight.centery - f_txt.get_height() // 2))

    def draw_fighter_select_screen(self, picking_enemy: bool) -> None:
        ui.draw_pixel_background(self.screen, "menu_bg")
        if not picking_enemy:
            title_str = "FREE DUEL — STEP 1: YOUR FIGHTER"
            title_col = ui.TEXT_GREEN
            sub_str = "Click a card or press 1-4   |   ESC to Main Menu"
            roster = PLAYABLE_FIGHTERS
        else:
            chosen = PLAYABLE_FIGHTERS[self.player_idx]["name"]
            title_str = f"STEP 2: OPPONENT (YOU: {chosen.upper()})"
            title_col = ui.TEXT_AMBER
            sub_str = "Click an opponent or press 1-4   |   ESC to go back"
            roster = ENEMY_FIGHTERS

        title = self.font_title.render(title_str, True, title_col)
        sub = self.font_small.render(sub_str, True, ui.TEXT_MUTED)
        self.screen.blit(title, (WINDOW_W // 2 - title.get_width() // 2, 65))
        self.screen.blit(sub, (WINDOW_W // 2 - sub.get_width() // 2, 118))

        mouse = pygame.mouse.get_pos()
        for i, spec in enumerate(roster):
            rect = self.select_cards[i]
            hovered = rect.collidepoint(mouse)
            hover_col = ui.CARD_ULT_BORDER if picking_enemy else ui.CARD_MATCH_BORDER
            border = hover_col if hovered else ui.PANEL_BORDER
            ui.draw_pixel_box(self.screen, rect, ui.PANEL_BG, border, border_w=4 if hovered else 2, shadow_offset=5)

            ui.draw_character_sprite(
                self.screen,
                spec["key"],
                rect.centerx,
                rect.y + 92,
                math.sin(self.anim_time * 3 + i) * 3,
                size=112,
            )
            t_surf = self.font_med.render(f"[{i + 1}] {spec['name']}", True, ui.TEXT_PRIMARY)
            s_surf = self.font_badge.render(spec["sub"], True, ui.TEXT_MUTED)
            hp_val, dmg_val = spec["cfg"][1], spec["cfg"][2]
            stat_surf = self.font_badge.render(f"HP:{hp_val} | DMG:{dmg_val}", True, ui.TEXT_BLUE)

            self.screen.blit(t_surf, (rect.centerx - t_surf.get_width() // 2, rect.y + 170))
            self.screen.blit(s_surf, (rect.centerx - s_surf.get_width() // 2, rect.y + 202))
            self.screen.blit(stat_surf, (rect.centerx - stat_surf.get_width() // 2, rect.y + 230))

    def draw_battle_screen(self) -> None:
        assert self.battle is not None
        ui.draw_pixel_background(self.screen, "arena_bg")

        player = self.battle.get_player()
        enemy = self.battle.get_enemy()

        mode_tag = f"STAGE #{self.selected_stage_idx + 1}" if self.in_campaign_battle else "DUEL 1v1"
        turn_txt = self.font_med.render(f"{mode_tag}  |  TURN {self.battle.get_turn_number()}", True, ui.TEXT_AMBER)
        self.screen.blit(turn_txt, (WINDOW_W // 2 - turn_txt.get_width() // 2, 18))

        # Player Stats
        p_name = self.font_med.render(player.get_name(), True, ui.TEXT_PRIMARY)
        self.screen.blit(p_name, (50, 20))
        p_hp_color = ui.HP_LOW_COLOR if player.get_hp() <= player.get_max_hp() * 0.3 else ui.HP_COLOR
        ui.draw_bar(
            self.screen,
            pygame.Rect(50, 52, 340, 26),
            player.get_hp(),
            player.get_max_hp(),
            p_hp_color,
            f"HP {player.get_hp()}/{player.get_max_hp()}",
            self.font_badge,
        )
        ui.draw_bar(
            self.screen,
            pygame.Rect(50, 86, 340, 22),
            player.get_stamina(),
            player.get_max_stamina(),
            ui.STAMINA_COLOR,
            f"STAMINA {player.get_stamina()}/{player.get_max_stamina()}",
            self.font_badge,
        )
        ui.draw_effect_badges(self.screen, 50, 116, player.get_active_effects(), self.font_badge)

        # Enemy Stats
        e_name = self.font_med.render(enemy.get_name(), True, ui.TEXT_PRIMARY)
        self.screen.blit(e_name, (WINDOW_W - 50 - e_name.get_width(), 20))
        e_hp_color = ui.HP_LOW_COLOR if enemy.get_hp() <= enemy.get_max_hp() * 0.3 else ui.HP_COLOR
        ui.draw_bar(
            self.screen,
            pygame.Rect(WINDOW_W - 390, 52, 340, 26),
            enemy.get_hp(),
            enemy.get_max_hp(),
            e_hp_color,
            f"HP {enemy.get_hp()}/{enemy.get_max_hp()}",
            self.font_badge,
        )
        ui.draw_bar(
            self.screen,
            pygame.Rect(WINDOW_W - 390, 86, 340, 22),
            enemy.get_stamina(),
            enemy.get_max_stamina(),
            ui.STAMINA_COLOR,
            f"STAMINA {enemy.get_stamina()}/{enemy.get_max_stamina()}",
            self.font_badge,
        )
        ui.draw_effect_badges(self.screen, WINDOW_W - 390, 116, enemy.get_active_effects(), self.font_badge)

        # Pixel Character Sprites
        p_shake_x = (int(self.anim_time * 40) % 2 * 12 - 6) if self.player_shake > 0 else 0
        e_shake_x = (int(self.anim_time * 40) % 2 * 12 - 6) if self.enemy_shake > 0 else 0
        bob = math.sin(self.anim_time * 3.0) * 4.0

        ui.draw_character_sprite(self.screen, self.player_sprite_key, 250 + p_shake_x, 250, bob, size=136)
        ui.draw_character_sprite(self.screen, self.enemy_sprite_key, 870 + e_shake_x, 250, -bob, size=136)

        # Battle Log
        log_rect = pygame.Rect(375, 162, 370, 136)
        ui.draw_pixel_box(self.screen, log_rect, ui.PANEL_BG, ui.PANEL_BORDER, border_w=2, shadow_offset=4)
        for i, line in enumerate(self.battle_log):
            color = ui.TEXT_PRIMARY if i == len(self.battle_log) - 1 else ui.TEXT_MUTED
            clipped = line if len(line) <= 44 else line[:41] + "..."
            surf = self.font_badge.render(clipped, True, color)
            self.screen.blit(surf, (log_rect.x + 12, log_rect.y + 14 + i * 28))

        # Word Curse Banner
        words_masked = self.battle.are_words_masked_this_turn()
        if self.phase == "PLAYER_TURN":
            if self.battle.are_words_harder_this_turn():
                warn = self.font_badge.render("BLEED CURSE: ALL ABILITY WORDS ARE +1 LEVEL HARDER!", True, ui.TEXT_RED)
                self.screen.blit(warn, (WINDOW_W // 2 - warn.get_width() // 2, 334))
            elif words_masked:
                warn = self.font_badge.render("SUSHI TEMPEST: HALF OF EACH WORD IS HIDDEN — FINISH FROM MEMORY!", True, ui.TEXT_AMBER)
                self.screen.blit(warn, (WINDOW_W // 2 - warn.get_width() // 2, 334))

        # Timer + Typed Buffer
        if self.phase in ("PLAYER_TURN", "DEFENSE_TURN"):
            t_color = ui.TIMER_DANGER if self.timer_left <= 1.5 else ui.TIMER_COLOR
            ui.draw_bar(
                self.screen,
                pygame.Rect(210, 360, 700, 26),
                self.timer_left,
                self.timer_max,
                t_color,
                f"TIME LEFT: {max(0.0, self.timer_left):.1f}s",
                self.font_badge,
            )

            input_rect = pygame.Rect(310, 400, 500, 44)
            border_c = ui.TEXT_RED if self.phase == "DEFENSE_TURN" else ui.TEXT_BLUE
            ui.draw_pixel_box(self.screen, input_rect, ui.BAR_BG, border_c, border_w=2, shadow_offset=3)
            display_str = self.typed_text + ("_" if int(self.anim_time * 2) % 2 == 0 else "")
            in_surf = self.font_word.render(
                display_str or "TYPE WORD...",
                True,
                ui.TEXT_PRIMARY if self.typed_text else ui.TEXT_MUTED,
            )
            self.screen.blit(in_surf, (input_rect.centerx - in_surf.get_width() // 2, input_rect.centery - in_surf.get_height() // 2))

        # Bottom Section
        if self.phase == "DEFENSE_TURN" and self.defense_prompt is not None:
            def_panel = pygame.Rect(140, 466, 840, 180)
            ui.draw_pixel_box(self.screen, def_panel, (52, 22, 30), ui.TEXT_RED, border_w=3, shadow_offset=5)

            header = self.font_med.render(
                f"INCOMING: {self.defense_prompt.enemy_ability_name.upper()}! TYPE TO BLOCK",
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
                f"SHIELD BLOCK: {live_block}%  (ACCURACY {int(round(live_ratio * 100))}%)",
                True,
                ui.TEXT_BLUE,
            )
            self.screen.blit(acc_surf, (def_panel.centerx - acc_surf.get_width() // 2, def_panel.y + 136))
        else:
            ability_ids = player.get_ability_ids()
            turn_words = self.battle.get_current_turn_words()
            count = len(ability_ids)
            if count > 0:
                gap = 14
                card_w = min(210, (WINDOW_W - 60 - gap * (count - 1)) // count)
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

                    rect = pygame.Rect(start_x + idx * (card_w + gap), 474, card_w, 170)
                    bg = ui.CARD_BG if can_cast else ui.CARD_DISABLED_BG
                    if matches_prefix:
                        border = ui.CARD_MATCH_BORDER
                    elif is_ult and can_cast:
                        border = ui.CARD_ULT_BORDER
                    else:
                        border = ui.PANEL_BORDER

                    ui.draw_pixel_box(self.screen, rect, bg, border, border_w=3 if matches_prefix else 2, shadow_offset=4)

                    # Якщо діє ульта Суші — показуємо тільки першу половину слова (напр. "mint" -> "mi")
                    half_len = max(1, len(word) // 2)
                    visible_word = word[:max(half_len, len(self.typed_text))] if (words_masked and matches_prefix) else (word[:half_len] if words_masked else word)

                    word_font = self.font_word if len(word) <= 12 else self.font_badge
                    if matches_prefix:
                        ui.draw_highlighted_word(self.screen, word_font, visible_word, self.typed_text, rect.centerx, rect.y + 18)
                    else:
                        w_surf = word_font.render(visible_word, True, ui.TEXT_PRIMARY if can_cast else ui.TEXT_MUTED)
                        self.screen.blit(w_surf, (rect.centerx - w_surf.get_width() // 2, rect.y + 18))

                    pygame.draw.line(self.screen, ui.PANEL_BORDER, (rect.x + 10, rect.y + 50), (rect.right - 10, rect.y + 50), 2)

                    name_surf = self.font_small.render(ab.get_name(), True, ui.TEXT_AMBER if is_ult else ui.TEXT_PRIMARY)
                    self.screen.blit(name_surf, (rect.centerx - name_surf.get_width() // 2, rect.y + 62))

                    if cd > 0:
                        cost_txt = f"COOLDOWN: {cd}t"
                        cost_color = ui.TEXT_RED
                    else:
                        cost_color = ui.TEXT_BLUE if can_cast else ui.TEXT_RED
                        cost_txt = "FREE" if ab.get_stamina_cost() == 0 else f"STAMINA: {ab.get_stamina_cost()}"
                    cost_surf = self.font_badge.render(cost_txt, True, cost_color)
                    self.screen.blit(cost_surf, (rect.centerx - cost_surf.get_width() // 2, rect.y + 96))

                    tag = "ULTIMATE (CD 2)" if is_ult else f"POWER: {ab.get_power()}"
                    tag_surf = self.font_badge.render(tag, True, ui.TEXT_MUTED)
                    self.screen.blit(tag_surf, (rect.centerx - tag_surf.get_width() // 2, rect.y + 128))

        for ft in self.floating_texts:
            surf = self.font_med.render(ft.text, True, ft.color)
            self.screen.blit(surf, (int(ft.x - surf.get_width() // 2), int(ft.y)))

        if self.phase == "GAME_OVER":
            overlay = pygame.Surface((WINDOW_W, WINDOW_H), pygame.SRCALPHA)
            overlay.fill((10, 12, 20, 210))
            self.screen.blit(overlay, (0, 0))

            modal = pygame.Rect(WINDOW_W // 2 - 390, WINDOW_H // 2 - 120, 780, 240)
            won = self.battle.get_state() == rpg_core.BattleState.Victory
            ui.draw_pixel_box(self.screen, modal, ui.PANEL_BG, ui.TEXT_GREEN if won else ui.TEXT_RED, border_w=4, shadow_offset=6)

            banner = self.font_title.render("VICTORY!" if won else "DEFEAT!", True, ui.TEXT_GREEN if won else ui.TEXT_RED)
            self.screen.blit(banner, (modal.centerx - banner.get_width() // 2, modal.y + 28))

            if won and self.last_reward_text:
                rew = self.font_med.render(self.last_reward_text, True, ui.TEXT_AMBER)
                self.screen.blit(rew, (modal.centerx - rew.get_width() // 2, modal.y + 92))

            if self.in_campaign_battle:
                hint_str = "ENTER: Back to Map   |   R: Retry Stage"
            else:
                hint_str = "ENTER / R: Rematch   |   ESC: Main Menu"
            info = self.font_small.render(hint_str, True, ui.TEXT_PRIMARY)
            self.screen.blit(info, (modal.centerx - info.get_width() // 2, modal.y + 166))

    def run(self) -> None:
        running = True
        while running:
            dt = self.clock.tick(FPS) / 1000.0
            for event in pygame.event.get():
                if not self.handle_event(event):
                    running = False
                    break
            self.update(dt)

            if self.phase == "MAIN_MENU":
                self.draw_main_menu()
            elif self.phase == "CAMPAIGN_MAP":
                self.draw_campaign_map()
            elif self.phase == "SELECT_PLAYER":
                self.draw_fighter_select_screen(picking_enemy=False)
            elif self.phase == "SELECT_ENEMY":
                self.draw_fighter_select_screen(picking_enemy=True)
            else:
                self.draw_battle_screen()

            pygame.display.flip()

        pygame.quit()


if __name__ == "__main__":
    BurgerRPGApp().run()
