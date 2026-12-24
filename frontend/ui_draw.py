import pygame
import rpg_core

# Color Palette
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

EFFECT_STYLES = {
    rpg_core.EffectType.Burn: ("BURN", (154, 52, 18), (251, 146, 60)),
    rpg_core.EffectType.Poison: ("POISON", (22, 101, 52), (74, 222, 128)),
    rpg_core.EffectType.Regen: ("REGEN", (13, 110, 110), (45, 212, 191)),
    rpg_core.EffectType.Stun: ("STUN", (113, 63, 18), (250, 204, 21)),
    rpg_core.EffectType.Bleed: ("BLEED", (136, 19, 55), (251, 113, 133)),
}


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
        name, bg, border = EFFECT_STYLES.get(eff.type, ("EFF", PANEL_BG, PANEL_BORDER))
        text = f"{name} L{eff.power} ({eff.remaining}t)"
        surf = font.render(text, True, TEXT_PRIMARY)
        badge = pygame.Rect(cursor_x, y, surf.get_width() + 14, surf.get_height() + 8)
        pygame.draw.rect(surface, bg, badge, border_radius=6)
        pygame.draw.rect(surface, border, badge, width=2, border_radius=6)
        surface.blit(surf, (badge.x + 7, badge.y + 4))
        cursor_x += badge.width + 6


def draw_sandwich(surface: pygame.Surface, cx: int, cy: int, bob_y: float = 0.0) -> None:
    y = int(cy + bob_y)
    pygame.draw.ellipse(surface, (12, 15, 24), (cx - 60, cy + 52, 120, 20))
    # Bottom toast
    pygame.draw.rect(surface, (222, 168, 104), (cx - 56, y + 20, 112, 22), border_radius=8)
    # Cheese + lettuce filling
    pygame.draw.rect(surface, (74, 222, 128), (cx - 58, y + 12, 116, 10), border_radius=5)
    pygame.draw.rect(surface, (250, 204, 21), (cx - 54, y + 4, 108, 10), border_radius=4)
    # Top toast slice
    pygame.draw.rect(surface, (238, 186, 118), (cx - 56, y - 34, 112, 42), border_radius=10)
    pygame.draw.rect(surface, (184, 126, 62), (cx - 56, y - 34, 112, 42), width=3, border_radius=10)
    # Hero eyes
    pygame.draw.circle(surface, (20, 24, 36), (cx - 18, y - 12), 6)
    pygame.draw.circle(surface, (20, 24, 36), (cx + 18, y - 12), 6)
    pygame.draw.circle(surface, TEXT_PRIMARY, (cx - 16, y - 14), 2)
    pygame.draw.circle(surface, TEXT_PRIMARY, (cx + 20, y - 14), 2)


def draw_burger(surface: pygame.Surface, cx: int, cy: int, bob_y: float = 0.0) -> None:
    y = int(cy + bob_y)
    pygame.draw.ellipse(surface, (12, 15, 24), (cx - 65, cy + 52, 130, 22))
    pygame.draw.rect(surface, (217, 148, 72), (cx - 58, y + 26, 116, 24), border_radius=10)
    pygame.draw.rect(surface, (112, 54, 34), (cx - 64, y + 8, 128, 22), border_radius=10)
    pygame.draw.polygon(
        surface,
        (250, 204, 21),
        [(cx - 60, y + 6), (cx + 60, y + 6), (cx + 46, y + 18), (cx + 10, y + 12), (cx - 20, y + 20), (cx - 54, y + 12)],
    )
    pygame.draw.ellipse(surface, (232, 162, 82), (cx - 60, y - 46, 120, 62))
    for sx, sy in [(-28, -32), (-4, -38), (22, -32), (-14, -23), (14, -23)]:
        pygame.draw.ellipse(surface, (254, 243, 199), (cx + sx, y + sy, 9, 5))
    # Angry boss eyes
    pygame.draw.circle(surface, (20, 24, 36), (cx - 20, y - 8), 7)
    pygame.draw.circle(surface, (20, 24, 36), (cx + 20, y - 8), 7)
    pygame.draw.line(surface, (20, 24, 36), (cx - 30, y - 18), (cx - 10, y - 12), 4)
    pygame.draw.line(surface, (20, 24, 36), (cx + 30, y - 18), (cx + 10, y - 12), 4)


def draw_hotdog(surface: pygame.Surface, cx: int, cy: int, bob_y: float = 0.0) -> None:
    y = int(cy + bob_y)
    pygame.draw.ellipse(surface, (12, 15, 24), (cx - 72, cy + 52, 144, 22))
    pygame.draw.rect(surface, (224, 158, 78), (cx - 66, y - 22, 132, 62), border_radius=26)
    pygame.draw.rect(surface, (185, 62, 48), (cx - 78, y - 10, 156, 36), border_radius=18)
    pts = [(cx - 56 + i * 14, y + (2 if i % 2 == 0 else 14)) for i in range(9)]
    pygame.draw.lines(surface, (250, 204, 21), False, pts, 5)
    pygame.draw.rect(surface, (238, 176, 98), (cx - 64, y + 18, 128, 24), border_radius=12)
    pygame.draw.circle(surface, (20, 24, 36), (cx - 22, y - 18), 7)
    pygame.draw.circle(surface, (20, 24, 36), (cx + 22, y - 18), 7)
    pygame.draw.circle(surface, TEXT_RED, (cx - 22, y - 18), 3)
    pygame.draw.circle(surface, TEXT_RED, (cx + 22, y - 18), 3)


def draw_sushi_duo(surface: pygame.Surface, cx: int, cy: int, bob_y: float = 0.0) -> None:
    y = int(cy + bob_y)
    pygame.draw.ellipse(surface, (12, 15, 24), (cx - 78, cy + 52, 156, 22))
    # Sushi 2 (Helper Maki Roll - behind/right)
    hx, hy = cx + 38, y + 4
    pygame.draw.rect(surface, (25, 35, 28), (hx - 34, hy - 26, 68, 58), border_radius=14)
    pygame.draw.ellipse(surface, (241, 245, 249), (hx - 30, hy - 32, 60, 26))
    pygame.draw.ellipse(surface, (74, 222, 128), (hx - 12, hy - 25, 24, 12))
    pygame.draw.circle(surface, TEXT_PRIMARY, (hx - 10, hy + 2), 4)
    pygame.draw.circle(surface, TEXT_PRIMARY, (hx + 10, hy + 2), 4)

    # Sushi 1 (Poison Attacker Roll - front/left)
    ax, ay = cx - 32, y + 10
    pygame.draw.rect(surface, (241, 245, 249), (ax - 42, ay - 8, 84, 38), border_radius=14)
    pygame.draw.rect(surface, (249, 115, 22), (ax - 46, ay - 24, 92, 24), border_radius=12)
    pygame.draw.rect(surface, (25, 35, 28), (ax - 12, ay - 24, 24, 54))
    pygame.draw.circle(surface, (20, 24, 36), (ax - 18, ay + 8), 5)
    pygame.draw.circle(surface, (20, 24, 36), (ax + 18, ay + 8), 5)


def draw_fries(surface: pygame.Surface, cx: int, cy: int, bob_y: float = 0.0) -> None:
    y = int(cy + bob_y)
    pygame.draw.ellipse(surface, (12, 15, 24), (cx - 52, cy + 52, 104, 20))
    for sx, sy, sw, sh in [(-30, -48, 14, 54), (-14, -56, 14, 62), (2, -52, 14, 58), (18, -46, 14, 52)]:
        pygame.draw.rect(surface, (250, 204, 21), (cx + sx, y + sy, sw, sh), border_radius=4)
    pygame.draw.polygon(
        surface,
        (220, 38, 38),
        [(cx - 46, y - 10), (cx + 46, y - 10), (cx + 36, y + 48), (cx - 36, y + 48)],
    )
    pygame.draw.circle(surface, TEXT_PRIMARY, (cx - 14, y + 16), 7)
    pygame.draw.circle(surface, TEXT_PRIMARY, (cx + 14, y + 16), 7)
    pygame.draw.circle(surface, (20, 24, 36), (cx - 14, y + 16), 3)
    pygame.draw.circle(surface, (20, 24, 36), (cx + 14, y + 16), 3)


def draw_character_sprite(surface: pygame.Surface, sprite_key: str, cx: int, cy: int, bob_y: float = 0.0) -> None:
    if sprite_key == "sandwich":
        draw_sandwich(surface, cx, cy, bob_y)
    elif sprite_key == "burger":
        draw_burger(surface, cx, cy, bob_y)
    elif sprite_key == "hotdog":
        draw_hotdog(surface, cx, cy, bob_y)
    elif sprite_key == "sushi":
        draw_sushi_duo(surface, cx, cy, bob_y)
    else:
        draw_fries(surface, cx, cy, bob_y)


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

    char_surfs = []
    total_w = 0
    for idx, ch in enumerate(target_word):
        if dimmed:
            color = TEXT_MUTED
        elif idx < len(typed_l):
            color = TEXT_GREEN if typed_l[idx] == target_l[idx] else TEXT_RED
        else:
            color = TEXT_PRIMARY
        surf = font.render(ch, True, color)
        char_surfs.append(surf)
        total_w += surf.get_width()

    cursor_x = center_x - total_w // 2
    for surf in char_surfs:
        surface.blit(surf, (cursor_x, y))
        cursor_x += surf.get_width()
