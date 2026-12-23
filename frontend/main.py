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

        self.font_title = pygame.font.SysFont("segoeui", 34, bold=True)
        self.font_big = pygame.font.SysFont("consolas", 34, bold=True)
        self.font_med = pygame.font.SysFont("segoeui", 22, bold=True)
        self.font_word = pygame.font.SysFont("consolas", 20, bold=True)
        self.font_small = pygame.font.SysFont("segoeui", 16)
        self.font_badge = pygame.font.SysFont("segoeui", 14, bold=True)

        rpg_core.AbilityDatabase.init()

        self.phase = "SELECT"  # SELECT, PLAYER_TURN, PAUSE_TO_ENEMY, DEFENSE_TURN, PAUSE_TO_PLAYER, GAME_OVER
        self.use_boss_mode = True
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

        # Clickable rects on opponent select screen
        self.btn_mob = pygame.Rect(180, 250, 340, 210)
        self.btn_boss = pygame.Rect(600, 250, 340, 210)

    def add_log(self, msg: str) -> None:
        if not msg:
            return
        self.battle_log.append(msg)
        if len(self.battle_log) > 4:
            self.battle_log = self.battle_log[-4:]

    def spawn_float(self, text: str, x: float, y: float, color: tuple[int, int, int]) -> None:
        self.floating_texts.append(FloatingText(text=text, x=x, y=y, color=color))

    def start_battle(self, use_boss: bool) -> None:
        self.use_boss_mode = use_boss
        player_cfg = rpg_core.CharacterConfig("Hero Burger", 120, 10, 100, 20, [1, 2, 3, 4, 5])
        if use_boss:
            enemy_cfg = rpg_core.CharacterConfig("Hot-Dog Boss", 140, 10, 100, 25, [1, 2, 3, 4])
            diff = rpg_core.WordDifficulty.Medium
        else:
            enemy_cfg = rpg_core.CharacterConfig("Minion Fries", 85, 6, 60, 15, [1, 2])
            diff = rpg_core.WordDifficulty.Easy

        words_path = os.path.join(os.path.dirname(FRONTEND_DIR), "data", "defense_words.txt")
        self.battle = rpg_core.create_battle(
            player_cfg,
            enemy_cfg,
            use_boss_ai=use_boss,
            difficulty=diff,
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
        self.add_log(res.message)

        if self.battle.is_finished():
            self.phase = "GAME_OVER"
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
        enemy_eff_dmg = enemy_hp_before - self.battle.get_enemy().get_hp()
        if enemy_eff_dmg > 0:
            self.enemy_shake = 0.25
            self.spawn_float(f"-{enemy_eff_dmg}", 840, 190, ui.TEXT_RED)
            self.add_log(f"{self.battle.get_enemy().get_name()} took {enemy_eff_dmg} effect damage.")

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

        if self.phase == "SELECT":
            if event.type == pygame.KEYDOWN:
                if event.key == pygame.K_1:
                    self.start_battle(use_boss=False)
                elif event.key == pygame.K_2:
                    self.start_battle(use_boss=True)
            elif event.type == pygame.MOUSEBUTTONDOWN and event.button == 1:
                if self.btn_mob.collidepoint(event.pos):
                    self.start_battle(use_boss=False)
                elif self.btn_boss.collidepoint(event.pos):
                    self.start_battle(use_boss=True)
            return True

        if self.phase == "GAME_OVER":
            if event.type == pygame.KEYDOWN:
                if event.key in (pygame.K_RETURN, pygame.K_r):
                    self.start_battle(use_boss=self.use_boss_mode)
                elif event.key == pygame.K_ESCAPE:
                    self.phase = "SELECT"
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

    def draw_select_screen(self) -> None:
        self.screen.fill(ui.BG_COLOR)
        title = self.font_title.render("BURGER TYPING COMBAT RPG (BETA)", True, ui.TEXT_AMBER)
        sub = self.font_small.render("Choose your opponent (click a card or press 1 / 2)", True, ui.TEXT_MUTED)
        self.screen.blit(title, (WINDOW_W // 2 - title.get_width() // 2, 70))
        self.screen.blit(sub, (WINDOW_W // 2 - sub.get_width() // 2, 122))

        mouse = pygame.mouse.get_pos()

        # Card 1: Mob
        border1 = ui.CARD_MATCH_BORDER if self.btn_mob.collidepoint(mouse) else ui.PANEL_BORDER
        pygame.draw.rect(self.screen, ui.PANEL_BG, self.btn_mob, border_radius=14)
        pygame.draw.rect(self.screen, border1, self.btn_mob, width=3, border_radius=14)
        ui.draw_fries(self.screen, self.btn_mob.centerx, self.btn_mob.y + 85, math.sin(self.anim_time * 3) * 3)
        t1 = self.font_med.render("[1] Minion Fries", True, ui.TEXT_PRIMARY)
        d1 = self.font_small.render("SimpleAI  |  Easy Defense Words", True, ui.TEXT_MUTED)
        self.screen.blit(t1, (self.btn_mob.centerx - t1.get_width() // 2, self.btn_mob.y + 150))
        self.screen.blit(d1, (self.btn_mob.centerx - d1.get_width() // 2, self.btn_mob.y + 180))

        # Card 2: Boss
        border2 = ui.CARD_ULT_BORDER if self.btn_boss.collidepoint(mouse) else ui.PANEL_BORDER
        pygame.draw.rect(self.screen, ui.PANEL_BG, self.btn_boss, border_radius=14)
        pygame.draw.rect(self.screen, border2, self.btn_boss, width=3, border_radius=14)
        ui.draw_hotdog(self.screen, self.btn_boss.centerx, self.btn_boss.y + 85, math.sin(self.anim_time * 3 + 1.5) * 3)
        t2 = self.font_med.render("[2] Hot-Dog Boss", True, ui.TEXT_PRIMARY)
        d2 = self.font_small.render("BossAI  |  Medium Defense Words", True, ui.TEXT_MUTED)
        self.screen.blit(t2, (self.btn_boss.centerx - t2.get_width() // 2, self.btn_boss.y + 150))
        self.screen.blit(d2, (self.btn_boss.centerx - d2.get_width() // 2, self.btn_boss.y + 180))

        hint = self.font_small.render(
            "Player Turn: type any ability word before 5s runs out!   |   Enemy Turn: type defense word for up to 75% block!",
            True,
            ui.TEXT_MUTED,
        )
        self.screen.blit(hint, (WINDOW_W // 2 - hint.get_width() // 2, 540))

    def draw_battle_screen(self) -> None:
        assert self.battle is not None
        self.screen.fill(ui.BG_COLOR)

        player = self.battle.get_player()
        enemy = self.battle.get_enemy()

        # Top HUD Bar
        turn_txt = self.font_med.render(f"TURN {self.battle.get_turn_number()}", True, ui.TEXT_AMBER)
        self.screen.blit(turn_txt, (WINDOW_W // 2 - turn_txt.get_width() // 2, 16))

        # Player Stats Panel (Left)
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

        # Enemy Stats Panel (Right)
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

        # Arena Characters
        p_shake_x = int(math.sin(self.anim_time * 60) * 9) if self.player_shake > 0 else 0
        e_shake_x = int(math.sin(self.anim_time * 60) * 9) if self.enemy_shake > 0 else 0
        bob = math.sin(self.anim_time * 3.0) * 4.0

        ui.draw_burger(self.screen, 270 + p_shake_x, 265, bob)
        if self.use_boss_mode:
            ui.draw_hotdog(self.screen, 850 + e_shake_x, 265, -bob)
        else:
            ui.draw_fries(self.screen, 850 + e_shake_x, 265, -bob)

        # Battle Log (Center Arena)
        log_rect = pygame.Rect(390, 165, 340, 140)
        pygame.draw.rect(self.screen, ui.PANEL_BG, log_rect, border_radius=10)
        pygame.draw.rect(self.screen, ui.PANEL_BORDER, log_rect, width=2, border_radius=10)
        for i, line in enumerate(self.battle_log):
            color = ui.TEXT_PRIMARY if i == len(self.battle_log) - 1 else ui.TEXT_MUTED
            clipped = line if len(line) <= 42 else line[:39] + "..."
            surf = self.font_badge.render(clipped, True, color)
            self.screen.blit(surf, (log_rect.x + 12, log_rect.y + 14 + i * 28))

        # Timer Bar (during Player Turn or Defense Turn)
        if self.phase in ("PLAYER_TURN", "DEFENSE_TURN"):
            t_color = ui.TIMER_DANGER if self.timer_left <= 1.5 else ui.TIMER_COLOR
            label = f"TIME LEFT: {max(0.0, self.timer_left):.1f}s"
            ui.draw_bar(
                self.screen,
                pygame.Rect(210, 365, 700, 26),
                self.timer_left,
                self.timer_max,
                t_color,
                label,
                self.font_badge,
            )

        # Current Typed Buffer Box
        if self.phase in ("PLAYER_TURN", "DEFENSE_TURN"):
            input_rect = pygame.Rect(310, 405, 500, 44)
            pygame.draw.rect(self.screen, ui.BAR_BG, input_rect, border_radius=10)
            border_c = ui.TEXT_RED if self.phase == "DEFENSE_TURN" else ui.TEXT_BLUE
            pygame.draw.rect(self.screen, border_c, input_rect, width=2, border_radius=10)
            display_str = self.typed_text + ("_" if int(self.anim_time * 2) % 2 == 0 else "")
            in_surf = self.font_word.render(display_str or "Start typing...", True, ui.TEXT_PRIMARY if self.typed_text else ui.TEXT_MUTED)
            self.screen.blit(in_surf, (input_rect.centerx - in_surf.get_width() // 2, input_rect.centery - in_surf.get_height() // 2))

        # Bottom Section: Either Ability Cards OR Defense Prompt
        if self.phase == "DEFENSE_TURN" and self.defense_prompt is not None:
            def_panel = pygame.Rect(140, 470, 840, 175)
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
            self.screen.blit(acc_surf, (def_panel.centerx - acc_surf.get_width() // 2, def_panel.y + 132))
        else:
            # Ability Cards Row
            ability_ids = player.get_ability_ids()
            turn_words = self.battle.get_current_turn_words()
            count = len(ability_ids)
            if count > 0:
                gap = 14
                card_w = min(204, (WINDOW_W - 60 - gap * (count - 1)) // count)
                total_w = card_w * count + gap * (count - 1)
                start_x = (WINDOW_W - total_w) // 2

                for idx, ab_id in enumerate(ability_ids):
                    ab = rpg_core.AbilityDatabase.get_by_id(ab_id)
                    can_cast = player.can_use(ab) and self.phase == "PLAYER_TURN"
                    word = turn_words.get(ab_id, ab.get_word())

                    typed_l = self.typed_text.lower()
                    matches_prefix = bool(typed_l) and word.lower().startswith(typed_l) and can_cast

                    rect = pygame.Rect(start_x + idx * (card_w + gap), 478, card_w, 165)
                    bg = ui.CARD_BG if can_cast else ui.CARD_DISABLED_BG
                    if matches_prefix:
                        border = ui.CARD_MATCH_BORDER
                    elif ab.has_dynamic_word() and can_cast:
                        border = ui.CARD_ULT_BORDER
                    else:
                        border = ui.PANEL_BORDER

                    pygame.draw.rect(self.screen, bg, rect, border_radius=12)
                    pygame.draw.rect(self.screen, border, rect, width=3 if matches_prefix else 2, border_radius=12)

                    # Word to type (top of card)
                    word_font = self.font_word if len(word) <= 12 else self.font_badge
                    if matches_prefix:
                        ui.draw_highlighted_word(self.screen, word_font, word, self.typed_text, rect.centerx, rect.y + 18)
                    else:
                        w_surf = word_font.render(word, True, ui.TEXT_PRIMARY if can_cast else ui.TEXT_MUTED)
                        self.screen.blit(w_surf, (rect.centerx - w_surf.get_width() // 2, rect.y + 18))

                    pygame.draw.line(self.screen, ui.PANEL_BORDER, (rect.x + 12, rect.y + 52), (rect.right - 12, rect.y + 52), 1)

                    # Ability Name + Tags
                    name_surf = self.font_small.render(ab.get_name().title(), True, ui.TEXT_AMBER if ab.has_dynamic_word() else ui.TEXT_PRIMARY)
                    self.screen.blit(name_surf, (rect.centerx - name_surf.get_width() // 2, rect.y + 64))

                    cost_color = ui.TEXT_BLUE if can_cast else ui.TEXT_RED
                    cost_txt = "FREE" if ab.get_stamina_cost() == 0 else f"Stamina: {ab.get_stamina_cost()}"
                    cost_surf = self.font_badge.render(cost_txt, True, cost_color)
                    self.screen.blit(cost_surf, (rect.centerx - cost_surf.get_width() // 2, rect.y + 98))

                    tag = "ULTIMATE" if ab.has_dynamic_word() else f"Power: {ab.get_power()}"
                    tag_surf = self.font_badge.render(tag, True, ui.TEXT_MUTED)
                    self.screen.blit(tag_surf, (rect.centerx - tag_surf.get_width() // 2, rect.y + 126))

        # Floating Damage/Heal Numbers
        for ft in self.floating_texts:
            surf = self.font_med.render(ft.text, True, ft.color)
            self.screen.blit(surf, (int(ft.x - surf.get_width() // 2), int(ft.y)))

        # Game Over Overlay
        if self.phase == "GAME_OVER":
            overlay = pygame.Surface((WINDOW_W, WINDOW_H), pygame.SRCALPHA)
            overlay.fill((10, 12, 20, 195))
            self.screen.blit(overlay, (0, 0))

            won = self.battle.get_state() == rpg_core.BattleState.Victory
            banner = self.font_title.render("VICTORY!" if won else "DEFEAT!", True, ui.TEXT_GREEN if won else ui.TEXT_RED)
            info = self.font_med.render("Press ENTER / R to Play Again  |  ESC to Change Opponent", True, ui.TEXT_PRIMARY)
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

            if self.phase == "SELECT":
                self.draw_select_screen()
            else:
                self.draw_battle_screen()

            pygame.display.flip()

        pygame.quit()


if __name__ == "__main__":
    BurgerRPGApp().run()
