"""Backend-agnostic layout constants shared by the SDL2 and web renderers.

The two renderers (``omega_sim.render.renderer`` for SDL2, and
``omega_sim.render.web_renderer`` for the PIL/HTTP preview) intentionally
keep their drawing primitives separate — one talks to ``SDL_Texture``
and the other to ``PIL.Image``. But the *layout* — viewport size, panel
geometry, team colors, debug-row content, fallback tile colors,
minimap placement — was previously copy/pasted between them.

Pulling those constants here means a future tweak to the debug panel
(rename a damage label, shift the minimap, recolor a team) is one edit,
not two diverging ones. This module is pure data + one tiny helper:
no SDL2 import, no PIL import, no rendering logic.
"""

from omega_sim.config import BATTLEFIELD_SIZE


# ---------------------------------------------------------------- viewport
# Viewport size in tiles. Both renderers center this on the tracked tank
# and scale it by their per-instance ``scale`` factor.
VIEW_TILES_X = 24
VIEW_TILES_Y = 24

# Debug panel sits BELOW the battlefield. ``PANEL_H`` is its total
# height in pixels; ``PANEL_W`` is the width of one per-tank column
# inside that strip (two tanks → two columns side-by-side, with the
# minimap pinned to the right edge).
PANEL_H = 220
PANEL_W = 340


# ---------------------------------------------------------------- minimap
# Bottom-right battlefield overview inside the debug panel.
# 3 px per battlefield cell × 64 cells = 192 px square. Big enough to
# read tank dots, small enough to leave room for the per-tank readouts
# above it.
MINIMAP_CELL = 3
MINIMAP_SIZE = MINIMAP_CELL * BATTLEFIELD_SIZE
MINIMAP_MARGIN = 8


# ---------------------------------------------------------------- colors
# Per-team RGB tints applied to tank body / turret sprites. The
# original Atari ST game didn't tint tanks; it overlaid a tank-number
# text. We tint because the test bench has no font setup. Cycles for
# >6 teams.
TEAM_TINTS = (
    (0, 255, 0),       # team 1: green
    (255, 64, 64),     # team 2: red
    (64, 200, 255),    # team 3: cyan
    (255, 220, 0),     # team 4: yellow
    (255, 0, 255),     # team 5: magenta
    (255, 140, 0),     # team 6: orange
)
DEAD_TINT = (96, 96, 96)

# Color used to fill viewport cells that fall outside the 64×64
# battlefield. Picked to contrast the blacked-out window background
# while staying clearly "not terrain", so the map edge is legible
# when the camera is against a corner.
OOB_COLOR = (24, 24, 28)

# Tracked-tank ring color (drawn as a 1-px outline around the tracked
# tank's body sprite on the main battlefield view).
TRACKED_RING_COLOR = (255, 255, 255)

# Color used for a DAMAGE bar label + fill when the underlying
# subsystem is at 100 — the subsystem is considered destroyed and
# the row is highlighted in red instead of its usual muted tint.
DESTROYED_LABEL_COLOR = (255, 80, 80)
DESTROYED_BAR_COLOR = (255, 40, 40)


def team_tint(team, is_dead):
    """Return the RGB tint for ``team`` (1-based), or DEAD_TINT if dead."""
    if is_dead:
        return DEAD_TINT
    return TEAM_TINTS[(max(team, 1) - 1) % len(TEAM_TINTS)]


# Fallback colors used when a tile texture isn't loaded (also used by
# the satellite minimap and the bottom-right minimap, which only need
# coarse type-based color anyway). Keys are OBJECT_TYPE_* values from
# omega_sim.config; index 7 is the cybertank flag and is intentionally
# bright for satellite mode.
FALLBACK_TILE_COLORS = {
    0: (40, 40, 40),     1: (60, 80, 60),    2: (30, 30, 180),
    3: (80, 60, 40),     4: (20, 120, 20),   5: (140, 100, 60),
    6: (100, 100, 100),  7: (255, 255, 0),
}


# ---------------------------------------------------------------- panel rows
# The five damage subsystems shown in the debug panel as label + bar.
# Tuple is (short_label, sysvar_name, bar_rgb).
DAMAGE_VARS = (
    ('ARM', 'ARMORDAMAGE', (255, 100, 100)),
    ('INT', 'INTDAMAGE',   (255, 150,  50)),
    ('TRD', 'TREADDAMAGE', (200, 200,  50)),
    ('SCN', 'SCANDAMAGE',  (100, 200, 255)),
    ('WPN', 'WEAPDAMAGE',  (200, 100, 255)),
)

# Two-letter labels for each special-item slot in tank.special_items[],
# in the order the cybertank editor stores them. Indexed 0..8 to match
# the SPECIAL_* constants in config.py.
SPECIAL_SHORT = ('EM', 'CL', 'RK', 'SL', 'LI', 'JM', 'LA', 'SH', 'AC')


# Compact-row team palette: when there are >2 tanks the panel switches
# to one-line summaries and uses these stronger colors so dead tanks
# clearly stand apart.
COMPACT_TEAM_COLORS = {
    1: (80, 220,  80),     # team 1: green
    2: (220, 80,  80),     # team 2: red
}
COMPACT_OTHER_TEAM_COLOR = (80, 200, 220)
COMPACT_DEAD_COLOR = (120, 120, 120)
