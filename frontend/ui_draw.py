import os
import pygame
import rpg_core

# Retro 16-bit Pixel Palette (Dark Green Theme)
BG_COLOR = (14, 30, 20)
BG_TILE = (19, 38, 26)
FLOOR_DARK = (21, 43, 30)
FLOOR_LIGHT = (27, 54, 38)

PANEL_BG = (22, 44, 32)
PANEL_SHADOW = (7, 16, 11)
PANEL_BORDER = (72, 124, 90)
CARD_BG = (28, 54, 39)
CARD_DISABLED_BG = (17, 32, 23)
CARD_MATCH_BORDER = (110, 242, 154)
CARD_ULT_BORDER = (250, 204, 21)

TEXT_PRIMARY = (241, 248, 243)
TEXT_MUTED = (148, 178, 158)
TEXT_GREEN = (74, 222, 128)
TEXT_RED = (248, 113, 113)
TEXT_AMBER = (250, 204, 21)
TEXT_BLUE = (56, 189, 248)

HP_COLOR = (34, 197, 94)
HP_LOW_COLOR = (239, 68, 68)
STAMINA_COLOR = (56, 189, 248)
TIMER_COLOR = (250, 204, 21)
TIMER_DANGER = (239, 68, 68)
BAR_BG = (10, 22, 15)

EFFECT_STYLES = {
    rpg_core.EffectType.Burn: ("BURN", (154, 52, 18), (251, 146, 60)),
    rpg_core.EffectType.Poison: ("POISON", (22, 101, 52), (74, 222, 128)),
    rpg_core.EffectType.Regen: ("REGEN", (13, 110, 110), (45, 212, 191)),
    rpg_core.EffectType.Stun: ("STUN", (113, 63, 18), (250, 204, 21)),
    rpg_core.EffectType.Bleed: ("BLEED", (136, 19, 55), (251, 113, 133)),
}

PROJECT_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SPRITES_DIR = os.path.join(PROJECT_ROOT, "data", "sprites")
_SPRITE_CACHE: dict[tuple[str, int], pygame.Surface] = {}
_BG_CACHE: dict[str, pygame.Surface | None] = {}


def draw_pixel_box(
    surface: pygame.Surface,
    rect: pygame.Rect,
    bg_color: tuple[int, int, int] = PANEL_BG,
    border_color: tuple[int, int, int] = PANEL_BORDER,
    border_w: int = 3,
    shadow_offset: int = 4,
) -> None:
    if shadow_offset > 0:
        pygame.draw.rect(surface, PANEL_SHADOW, (rect.x + shadow_offset, rect.y + shadow_offset, rect.width, rect.height))
    pygame.draw.rect(surface, bg_color, rect)
    pygame.draw.rect(surface, border_color, rect, width=border_w)


def draw_pixel_background(surface: pygame.Surface, bg_name: str = "arena_bg") -> None:
    if bg_name not in _BG_CACHE:
        path = os.path.join(SPRITES_DIR, f"{bg_name}.png")
        if os.path.isfile(path):
            img = pygame.image.load(path).convert()
            _BG_CACHE[bg_name] = pygame.transform.scale(img, surface.get_size())
        else:
            _BG_CACHE[bg_name] = None

    if _BG_CACHE[bg_name] is not None:
        surface.blit(_BG_CACHE[bg_name], (0, 0))
        return

    w, h = surface.get_size()
    surface.fill(BG_COLOR)
    tile = 32
    for y in range(0, h, tile):
        for x in range(0, w, tile):
            if ((x // tile) + (y // tile)) % 2 == 0:
                c = FLOOR_LIGHT if y >= 270 and bg_name == "arena_bg" else BG_TILE
                pygame.draw.rect(surface, c, (x, y, tile, tile))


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
    pygame.draw.rect(surface, PANEL_SHADOW, (rect.x + 3, rect.y + 3, rect.width, rect.height))
    pygame.draw.rect(surface, BAR_BG, rect)

    inner_w = rect.width - 6
    fill_w = int(inner_w * ratio)
    if fill_w > 0:
        seg_w = 12
        for sx in range(0, fill_w, seg_w):
            w = min(seg_w - 2, fill_w - sx)
            if w > 0:
                pygame.draw.rect(surface, fill_color, (rect.x + 3 + sx, rect.y + 3, w, rect.height - 6))

    pygame.draw.rect(surface, PANEL_BORDER, rect, width=2)

    if label:
        shadow = font.render(label, True, PANEL_SHADOW)
        txt = font.render(label, True, TEXT_PRIMARY)
        tx = rect.centerx - txt.get_width() // 2
        ty = rect.centery - txt.get_height() // 2
        surface.blit(shadow, (tx + 1, ty + 1))
        surface.blit(txt, (tx, ty))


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
        text = f"{name} L{eff.power}:{eff.remaining}t"
        surf = font.render(text, True, TEXT_PRIMARY)
        badge = pygame.Rect(cursor_x, y, surf.get_width() + 14, surf.get_height() + 8)
        draw_pixel_box(surface, badge, bg, border, border_w=2, shadow_offset=2)
        surface.blit(surf, (badge.x + 7, badge.y + 4))
        cursor_x += badge.width + 6


def get_sprite(sprite_key: str, size: int = 128) -> pygame.Surface:
    cache_key = (sprite_key, size)
    if cache_key in _SPRITE_CACHE:
        return _SPRITE_CACHE[cache_key]

    png_path = os.path.join(SPRITES_DIR, f"{sprite_key}.png")
    if not os.path.isfile(png_path):
        png_path = os.path.join(SPRITES_DIR, "sandwich.png")
    raw = pygame.image.load(png_path).convert_alpha()
    scaled = pygame.transform.scale(raw, (size, size))
    _SPRITE_CACHE[cache_key] = scaled
    return scaled


def draw_character_sprite(
    surface: pygame.Surface,
    sprite_key: str,
    cx: int,
    cy: int,
    bob_y: float = 0.0,
    size: int = 128,
) -> None:
    shadow_w = int(size * 0.72)
    pygame.draw.rect(surface, PANEL_SHADOW, (cx - shadow_w // 2, cy + size // 2 - 6, shadow_w, 12))
    snap_bob = int(bob_y // 2) * 2
    img = get_sprite(sprite_key, size)
    surface.blit(img, (cx - size // 2, cy - size // 2 + snap_bob))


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
