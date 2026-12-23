import math
import pygame
import rpg_core

# Color Palette (Modern Dark Arcade Kitchen)
BG_COLOR = (20, 24, 36)
PANEL_BG = (31, 37, 54)
PANEL_BORDER = (58, 69, 98)
CARD_BG = (36, 43, 64)
CARD_DISABLED_BG = (26, 30, 44)
CARD_MATCH_BORDER = (74, 222, 128)
CARD_ULT_BORDER = (250, 204, 21)

TEXT_PRIMARY = (241, 245, 249)
TEXT_MUTED = (148, 163, 184)
TEXT_GREEN = (74, 222, 128)
TEXT_RED = (248, 113, 113)
TEXT_AMBER = (251, 191, 36)
TEXT_BLUE = (56, 189, 248)

HP_COLOR = (34, 197, 94)
HP_LOW_COLOR = (239, 68, 68)
STAMINA_COLOR = (56, 189, 248)
TIMER_COLOR = (251, 191, 36)
TIMER_DANGER = (239, 68, 68)
BAR_BG = (15, 18, 28)

BURN_BG = (154, 52, 18)
BURN_BORDER = (251, 146, 60)
POISON_BG = (22, 101, 52)
POISON_BORDER = (74, 222, 128)


def draw_bar(
    surface: pygame.Surface,
    rect: pygame.Rect,
    value: float,
    max_value: float,
    fill_color: tuple[int, int, int],
    label: str,
    font: pygame.font.Font,
) -> None:
    ratio = max(0.0, min(1.0, value / max_value)) if max_value > 0 else 0.0
    pygame.draw.rect(surface, BAR_BG, rect, border_radius=8)
    if ratio > 0:
        fill_rect = pygame.Rect(rect.x, rect.y, max(6, int(rect.width * ratio)), rect.height)
        pygame.draw.rect(surface, fill_color, fill_rect, border_radius=8)
    pygame.draw.rect(surface, PANEL_BORDER, rect, width=2, border_radius=8)

    if label:
        txt = font.render(label, True, TEXT_PRIMARY)
        surface.blit(txt, (rect.centerx - txt.get_width() // 2, rect.centery - txt.get_height() // 2))


def draw_effect_badges(
    surface: pygame.Surface,
    x: int,
    y: int,
    effects: list,
    font: pygame.font.Font,
) -> None:
    cursor_x = x
    for eff in effects:
        if eff.type == rpg_core.EffectType.Burn:
            text = f"BURN L{eff.power} ({eff.remaining}t)"
            bg, border = BURN_BG, BURN_BORDER
        elif eff.type == rpg_core.EffectType.Poison:
            text = f"POISON L{eff.power} ({eff.remaining}t)"
            bg, border = POISON_BG, POISON_BORDER
        else:
            text = f"EFF ({eff.remaining}t)"
            bg, border = PANEL_BG, PANEL_BORDER

        surf = font.render(text, True, TEXT_PRIMARY)
        badge = pygame.Rect(cursor_x, y, surf.get_width() + 16, surf.get_height() + 8)
        pygame.draw.rect(surface, bg, badge, border_radius=6)
        pygame.draw.rect(surface, border, badge, width=2, border_radius=6)
        surface.blit(surf, (badge.x + 8, badge.y + 4))
        cursor_x += badge.width + 8


def draw_burger(surface: pygame.Surface, cx: int, cy: int, bob_y: float = 0.0) -> None:
    y = int(cy + bob_y)
    # Shadow
    pygame.draw.ellipse(surface, (12, 15, 24), (cx - 65, cy + 52, 130, 22))
    # Bottom bun
    pygame.draw.rect(surface, (217, 148, 72), (cx - 58, y + 26, 116, 24), border_radius=10)
    # Patty
    pygame.draw.rect(surface, (112, 54, 34), (cx - 64, y + 8, 128, 22), border_radius=10)
    # Melted cheese
    pygame.draw.polygon(
        surface,
        (250, 204, 21),
        [(cx - 60, y + 6), (cx + 60, y + 6), (cx + 46, y + 18), (cx + 10, y + 12), (cx - 20, y + 20), (cx - 54, y + 12)],
    )
    # Lettuce
    for offset in range(-52, 56, 18):
        pygame.draw.circle(surface, (74, 222, 128), (cx + offset, y + 4), 10)
    # Top bun
    pygame.draw.ellipse(surface, (232, 162, 82), (cx - 60, y - 46, 120, 62))
    pygame.draw.rect(surface, (232, 162, 82), (cx - 60, y - 16, 120, 18), border_radius=6)
    # Sesame seeds
    for sx, sy in [(-30, -32), (-6, -38), (22, -33), (-16, -24), (12, -23), (36, -22)]:
        pygame.draw.ellipse(surface, (254, 243, 199), (cx + sx, y + sy, 9, 5))
    # Hero eyes
    pygame.draw.circle(surface, (20, 24, 36), (cx - 18, y - 8), 6)
    pygame.draw.circle(surface, (20, 24, 36), (cx + 18, y - 8), 6)
    pygame.draw.circle(surface, TEXT_PRIMARY, (cx - 16, y - 10), 2)
    pygame.draw.circle(surface, TEXT_PRIMARY, (cx + 20, y - 10), 2)


def draw_hotdog(surface: pygame.Surface, cx: int, cy: int, bob_y: float = 0.0) -> None:
    y = int(cy + bob_y)
    # Shadow
    pygame.draw.ellipse(surface, (12, 15, 24), (cx - 72, cy + 52, 144, 22))
    # Back bun
    pygame.draw.rect(surface, (224, 158, 78), (cx - 66, y - 22, 132, 62), border_radius=26)
    # Sausage
    pygame.draw.rect(surface, (185, 62, 48), (cx - 78, y - 10, 156, 36), border_radius=18)
    # Mustard zigzag
    pts = []
    for i in range(9):
        px = cx - 56 + i * 14
        py = y + (2 if i % 2 == 0 else 14)
        pts.append((px, py))
    pygame.draw.lines(surface, (250, 204, 21), False, pts, 5)
    # Front bun lip
    pygame.draw.rect(surface, (238, 176, 98), (cx - 64, y + 18, 128, 24), border_radius=12)
    # Boss angry eyes
    pygame.draw.circle(surface, (20, 24, 36), (cx - 22, y - 18), 7)
    pygame.draw.circle(surface, (20, 24, 36), (cx + 22, y - 18), 7)
    pygame.draw.circle(surface, TEXT_RED, (cx - 22, y - 18), 3)
    pygame.draw.circle(surface, TEXT_RED, (cx + 22, y - 18), 3)
    pygame.draw.line(surface, (20, 24, 36), (cx - 32, y - 28), (cx - 12, y - 22), 4)
    pygame.draw.line(surface, (20, 24, 36), (cx + 32, y - 28), (cx + 12, y - 22), 4)


def draw_fries(surface: pygame.Surface, cx: int, cy: int, bob_y: float = 0.0) -> None:
    y = int(cy + bob_y)
    # Shadow
    pygame.draw.ellipse(surface, (12, 15, 24), (cx - 52, cy + 52, 104, 20))
    # Fries sticks
    sticks = [(-30, -48, 14, 54), (-14, -56, 14, 62), (2, -52, 14, 58), (18, -46, 14, 52)]
    for sx, sy, sw, sh in sticks:
        pygame.draw.rect(surface, (250, 204, 21), (cx + sx, y + sy, sw, sh), border_radius=4)
        pygame.draw.rect(surface, (202, 138, 4), (cx + sx, y + sy, sw, sh), width=2, border_radius=4)
    # Red carton
    pygame.draw.polygon(
        surface,
        (220, 38, 38),
        [(cx - 46, y - 10), (cx + 46, y - 10), (cx + 36, y + 48), (cx - 36, y + 48)],
    )
    pygame.draw.polygon(
        surface,
        (153, 27, 27),
        [(cx - 46, y - 10), (cx + 46, y - 10), (cx + 36, y + 48), (cx - 36, y + 48)],
        width=3,
    )
    # Minion eyes
    pygame.draw.circle(surface, TEXT_PRIMARY, (cx - 14, y + 16), 8)
    pygame.draw.circle(surface, TEXT_PRIMARY, (cx + 14, y + 16), 8)
    pygame.draw.circle(surface, (20, 24, 36), (cx - 14, y + 16), 4)
    pygame.draw.circle(surface, (20, 24, 36), (cx + 14, y + 16), 4)


def draw_highlighted_word(
    surface: pygame.Surface,
    font: pygame.font.Font,
    target_word: str,
    typed_text: str,
    center_x: int,
    y: int,
    dimmed: bool = False,
) -> None:
    target_l = target_word.lower()
    typed_l = typed_text.lower()

    # Measure total width to center cleanly
    char_surfs = []
    total_w = 0
    for idx, ch in enumerate(target_word):
        if dimmed:
            color = TEXT_MUTED
        elif idx < len(typed_l):
            if typed_l[idx] == target_l[idx]:
                color = TEXT_GREEN
            else:
                color = TEXT_RED
        else:
            color = TEXT_PRIMARY
        surf = font.render(ch, True, color)
        char_surfs.append(surf)
        total_w += surf.get_width()

    cursor_x = center_x - total_w // 2
    for surf in char_surfs:
        surface.blit(surf, (cursor_x, y))
        cursor_x += surf.get_width()
