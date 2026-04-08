"""PySDL2 renderer for the OMEGA battle simulator."""

import ctypes
import sdl2
import sdl2.ext
from PIL import Image

from omega_sim.config import (
    PALETTE_RGB, TILE_SIZE, BATTLEFIELD_SIZE, SYSVAR,
    SPRITE_EXPLOSION, DIR_NAMES,
    TANK_CLASS_NAMES, WEAPON_NAMES, DRIVE_NAMES, SCANNER_NAMES,
)
from omega_sim.data.file_readers import OmegaTile


# Viewport size in tiles
VIEW_TILES_X = 20
VIEW_TILES_Y = 12

# Debug panel width
PANEL_W = 340

# Bottom-right minimap (fixed position inside the debug panel).
# 3 px per battlefield cell × 64 cells = 192 px square. Big enough to
# read tank dots, small enough to leave room for the per-tank readouts
# above it.
MINIMAP_CELL = 3
MINIMAP_SIZE = MINIMAP_CELL * BATTLEFIELD_SIZE
MINIMAP_MARGIN = 8
MINIMAP_FALLBACK_COLORS = {
    0: (40, 40, 40),    1: (60, 80, 60),    2: (30, 30, 180),
    3: (80, 60, 40),    4: (20, 120, 20),   5: (140, 100, 60),
    6: (100, 100, 100),
}


class Renderer:
    """SDL2 renderer for the battle simulator."""

    def __init__(self, game_data, state, scale=3):
        self.game_data = game_data
        self.state = state
        self.scale = scale
        self.show_satellite = False

        # Calculate window size
        self.battle_w = VIEW_TILES_X * TILE_SIZE * scale
        self.battle_h = VIEW_TILES_Y * TILE_SIZE * scale
        self.win_w = self.battle_w + PANEL_W
        self.win_h = self.battle_h

        # Init SDL2
        sdl2.SDL_Init(sdl2.SDL_INIT_VIDEO)
        self.window = sdl2.SDL_CreateWindow(
            b'OMEGA Battle Simulator',
            sdl2.SDL_WINDOWPOS_CENTERED, sdl2.SDL_WINDOWPOS_CENTERED,
            self.win_w, self.win_h,
            sdl2.SDL_WINDOW_SHOWN
        )
        self.renderer = sdl2.SDL_CreateRenderer(
            self.window, -1,
            sdl2.SDL_RENDERER_ACCELERATED | sdl2.SDL_RENDERER_PRESENTVSYNC
        )

        # Load tile textures from TLB data
        self.textures = {}
        self._load_textures()

        # Font textures (simple bitmap text)
        self.font_textures = {}
        self._load_font()

    def _pil_to_texture(self, pil_img):
        """Convert a PIL RGBA image to an SDL2 texture."""
        if pil_img.mode != 'RGBA':
            pil_img = pil_img.convert('RGBA')
        w, h = pil_img.size
        raw = pil_img.tobytes()
        surface = sdl2.SDL_CreateRGBSurfaceFrom(
            raw, w, h, 32, w * 4,
            0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000
        )
        texture = sdl2.SDL_CreateTextureFromSurface(self.renderer, surface)
        sdl2.SDL_FreeSurface(surface)
        # Keep a reference to raw data so it's not garbage collected
        return texture, raw

    def _load_textures(self):
        """Convert all TLB tiles to SDL2 textures.

        Each entry is stored as (texture, raw_bytes, (w, h), (xoff, yoff))
        where xoff/yoff are the per-tile pixel offsets from the TLB
        element header. The canonical blt_draw_tile (decomp 13197-13201)
        subtracts these from the requested draw position before blitting,
        so each tile sprite is positioned relative to a notional anchor
        point — without this, tank turrets and other multi-element
        sprites don't sit on top of their bodies correctly.
        """
        for filename, tiles in self.game_data.tiles.items():
            for idx, tile in enumerate(tiles):
                if tile is None:
                    continue
                if isinstance(tile, OmegaTile) and isinstance(tile.image, Image.Image):
                    tex, raw = self._pil_to_texture(tile.image)
                    self.textures[(filename, idx)] = (
                        tex, raw, tile.image.size,
                        (tile.x_offset, tile.y_offset),
                    )

    def _load_font(self):
        """Convert font glyphs to SDL2 textures."""
        if self.game_data.font:
            for ascii_code, glyph_img in self.game_data.font.items():
                tex, raw = self._pil_to_texture(glyph_img)
                self.font_textures[ascii_code] = (tex, raw)

    def toggle_satellite(self):
        self.show_satellite = not self.show_satellite

    def poll_events(self):
        """Poll SDL2 events, yield (type, data) tuples."""
        event = sdl2.SDL_Event()
        while sdl2.SDL_PollEvent(ctypes.byref(event)):
            if event.type == sdl2.SDL_QUIT:
                yield ('QUIT', None)
            elif event.type == sdl2.SDL_KEYDOWN:
                sym = event.key.keysym.sym
                key_map = {
                    sdl2.SDLK_ESCAPE: 'ESCAPE',
                    sdl2.SDLK_SPACE: 'SPACE',
                    sdl2.SDLK_TAB: 'TAB',
                    sdl2.SDLK_PLUS: 'PLUS',
                    sdl2.SDLK_EQUALS: 'EQUALS',
                    sdl2.SDLK_MINUS: 'MINUS',
                    sdl2.SDLK_s: 'S',
                }
                if sym in key_map:
                    yield ('KEY', key_map[sym])

    def draw_frame(self):
        """Draw one complete frame."""
        sdl2.SDL_SetRenderDrawColor(self.renderer, 0, 0, 0, 255)
        sdl2.SDL_RenderClear(self.renderer)

        if self.show_satellite:
            self._draw_satellite()
        else:
            self._draw_battlefield()

        self._draw_debug_panel()

    def _draw_battlefield(self):
        """Draw the battlefield viewport centered on the tracked tank."""
        tank = self.state.tanks[self.state.tracked_tank]
        cam_x = tank.get_var('TANKX') - VIEW_TILES_X // 2
        cam_y = tank.get_var('TANKY') - VIEW_TILES_Y // 2

        s = self.scale
        ts = TILE_SIZE

        # Draw terrain tiles
        for dy in range(VIEW_TILES_Y + 1):
            for dx in range(VIEW_TILES_X + 1):
                gx = cam_x + dx
                gy = cam_y + dy
                if 0 <= gx < BATTLEFIELD_SIZE and 0 <= gy < BATTLEFIELD_SIZE:
                    tile_idx = self.state.battlefield.get_tile_index(gy, gx)
                    key = ('TERRAIN.TLB', tile_idx)
                    if key in self.textures:
                        tex, _, (tw, th), (xoff, yoff) = self.textures[key]
                        dst = sdl2.SDL_Rect(
                            dx * ts * s - xoff * s,
                            dy * ts * s - yoff * s,
                            tw * s, th * s,
                        )
                        sdl2.SDL_RenderCopy(self.renderer, tex, None, dst)
                    else:
                        # Draw solid color based on tile type
                        tile_type = self.state.battlefield.get_type(gy, gx)
                        colors = {0: (40, 40, 40), 1: (60, 80, 60), 2: (30, 30, 180),
                                  3: (80, 60, 40), 4: (20, 120, 20), 5: (140, 100, 60),
                                  6: (100, 100, 100)}
                        r, g, b = colors.get(tile_type, (40, 40, 40))
                        sdl2.SDL_SetRenderDrawColor(self.renderer, r, g, b, 255)
                        dst = sdl2.SDL_Rect(dx * ts * s, dy * ts * s, ts * s, ts * s)
                        sdl2.SDL_RenderFillRect(self.renderer, dst)

        # Draw tanks. The original game (decomp lines 19159-19172) does
        # NOT have separate team sprites in TANKS.TLB:
        #   body sprites are at indices 0-7 (one per direction; N maps
        #     to slot 7, NE to 0, E to 1, ..., NW to 6 — i.e.
        #     ``(direction - 1) & 7``)
        #   turret/gun sprites are at indices 8-15 with the same
        #     remapping plus 8
        #   indices 16-23 are MUZZLE-FLASH frames, not team-2 tanks —
        #     drawing them as tank bodies is what produced the
        #     "transmission wave" rendering bug.
        # For team distinction we color-modulate the body texture per
        # team since the original sprite is monochromatic.
        for i, t in enumerate(self.state.tanks):
            sx = (t.get_var('TANKX') - cam_x) * ts * s
            sy = (t.get_var('TANKY') - cam_y) * ts * s
            if not (0 <= sx < self.battle_w and 0 <= sy < self.battle_h):
                continue

            tank_dir = t.get_var('TANKDIR') & 7
            scan_dir = t.get_var('SCANDIR') & 7
            body_idx = (tank_dir - 1) & 7
            turret_idx = ((scan_dir - 1) & 7) + 8

            tint = self._team_tint(t.team, t.is_dead)
            self._draw_tank_sprite_or_fallback(
                'TANKS.TLB', body_idx, sx, sy, ts, s, tint,
                fallback_size=12,
            )
            self._draw_tank_sprite_or_fallback(
                'TANKS.TLB', turret_idx, sx, sy, ts, s, tint,
                fallback_size=8,
            )

        # Draw visual events (projectiles, lasers, plasma, explosions).
        # Each event has a frame counter; the renderer derives an animation
        # phase in [0, 1] from frame / max_frames and uses it to fade or
        # scale the sprite.
        for ev in self.state.visual_events:
            ex = (ev['x'] - cam_x) * ts * s
            ey = (ev['y'] - cam_y) * ts * s
            if not (0 <= ex < self.battle_w and 0 <= ey < self.battle_h):
                continue
            self._draw_visual_event(ev, ex, ey, ts, s)

    # Per-team color tints applied via SDL_SetTextureColorMod when
    # drawing tank body / turret sprites. The original Atari ST game
    # didn't tint tanks; it overlaid a tank-number text. We tint
    # because the test bench has no font setup. Cycles for >6 teams.
    _TEAM_TINTS = (
        (0, 255, 0),       # team 1: green
        (255, 64, 64),     # team 2: red
        (64, 200, 255),    # team 3: cyan
        (255, 220, 0),     # team 4: yellow
        (255, 0, 255),     # team 5: magenta
        (255, 140, 0),     # team 6: orange
    )
    _DEAD_TINT = (96, 96, 96)

    def _team_tint(self, team, is_dead):
        if is_dead:
            return self._DEAD_TINT
        return self._TEAM_TINTS[(max(team, 1) - 1) % len(self._TEAM_TINTS)]

    def _draw_tank_sprite_or_fallback(self, tlb, idx, sx, sy, ts, s,
                                      tint, fallback_size):
        """Draw a tank-related sprite (body, turret) with a tint, or
        a fallback colored rectangle if the texture isn't loaded.

        Per-tile xOffset/yOffset from the TLB element header are
        SUBTRACTED from the draw position, mirroring blt_draw_tile in
        OMEGA.PRG (decomp 13197-13201). This is what positions tank
        turret sprites at the correct pixel relative to the body —
        each turret sprite has its own offsets baked in by the
        original artist.

        ``fallback_size`` is the side length of the fallback rect in
        unscaled tile pixels (0..16). Body uses 12, turret 8.
        """
        key = (tlb, idx)
        tex_entry = self.textures.get(key)
        if tex_entry is not None:
            tex, _, (tw, th), (xoff, yoff) = tex_entry
            sdl2.SDL_SetTextureColorMod(tex, *tint)
            dst = sdl2.SDL_Rect(sx - xoff * s, sy - yoff * s,
                                tw * s, th * s)
            sdl2.SDL_RenderCopy(self.renderer, tex, None, dst)
            sdl2.SDL_SetTextureColorMod(tex, 255, 255, 255)
        else:
            offset = (ts - fallback_size) // 2 * s
            sdl2.SDL_SetRenderDrawColor(self.renderer, *tint, 255)
            dst = sdl2.SDL_Rect(sx + offset, sy + offset,
                                fallback_size * s, fallback_size * s)
            sdl2.SDL_RenderFillRect(self.renderer, dst)

    def _visual_sprite_index(self, kind, direction):
        """Return the TANKS.TLB sprite index for a visual event.

        WARNING: TANKS.TLB indices 24..43 are NOT directional projectile
        sprites — they're per-weapon animation frames keyed by sub-pixel
        screen position. The canonical SIM_projectile_blt_to_screen
        (decomp 18672) computes the index as
        ``(x & 3) * 5 + itemIndex + 24`` where itemIndex is per-weapon
        and the (x & 3) factor selects an animation frame from a 4-bank
        x 5-frame grid. There's no direction-indexed sprite layout to
        match here; the original game animates the projectile pixel by
        pixel.

        Our simpler model just queues a single visual event at the
        trace endpoint, so trying to pick a 'directional' sprite from
        the projectile bank produces a wrong-direction-looking sprite
        no matter what offset we use. The cleanest fix: render every
        projectile / laser / plasma event with the explosion sprite,
        which is non-directional and always renders correctly. The
        per-kind colored fallback (when the texture isn't loaded) is
        what visually distinguishes the weapon types.
        """
        return SPRITE_EXPLOSION

    def _draw_visual_event(self, ev, ex, ey, ts, s):
        kind = ev['type']
        sprite_idx = self._visual_sprite_index(kind, ev['direction'])
        key = ('TANKS.TLB', sprite_idx)

        # Animation phase 0..1 over the event's lifetime.
        if ev['max_frames'] > 0:
            phase = ev['frame'] / ev['max_frames']
        else:
            phase = 0.0

        if key in self.textures:
            tex, _, (tw, th), (xoff, yoff) = self.textures[key]
            # Explosions grow then fade; lasers/plasma fade in alpha;
            # projectiles render at full size. Per-tile offsets apply
            # to the base draw position so the projectile sprite is
            # centered on its hit point rather than corner-anchored.
            base_x = ex - xoff * s
            base_y = ey - yoff * s
            if kind == 'explosion':
                grow = 0.6 + 0.6 * phase  # 60% -> 120% over lifetime
                w = int(tw * s * grow)
                h = int(th * s * grow)
                offset_x = (tw * s - w) // 2
                offset_y = (th * s - h) // 2
                alpha = max(0, int(255 * (1.0 - phase)))
                sdl2.SDL_SetTextureAlphaMod(tex, alpha)
                dst = sdl2.SDL_Rect(base_x + offset_x, base_y + offset_y, w, h)
                sdl2.SDL_RenderCopy(self.renderer, tex, None, dst)
                sdl2.SDL_SetTextureAlphaMod(tex, 255)
            else:
                alpha = max(0, int(255 * (1.0 - phase * 0.5)))
                sdl2.SDL_SetTextureAlphaMod(tex, alpha)
                dst = sdl2.SDL_Rect(base_x, base_y, tw * s, th * s)
                sdl2.SDL_RenderCopy(self.renderer, tex, None, dst)
                sdl2.SDL_SetTextureAlphaMod(tex, 255)
        else:
            # Fallback: per-kind colored rect
            colors = {
                'explosion': (255, 200, 0),
                'projectile': (200, 200, 200),
                'laser': (255, 0, 0),
                'plasma': (200, 0, 255),
            }
            r, g, b = colors.get(kind, (255, 255, 255))
            alpha = max(0, int(255 * (1.0 - phase)))
            sdl2.SDL_SetRenderDrawBlendMode(self.renderer, sdl2.SDL_BLENDMODE_BLEND)
            sdl2.SDL_SetRenderDrawColor(self.renderer, r, g, b, alpha)
            dst = sdl2.SDL_Rect(ex, ey, ts * s, ts * s)
            sdl2.SDL_RenderFillRect(self.renderer, dst)
            sdl2.SDL_SetRenderDrawBlendMode(self.renderer, sdl2.SDL_BLENDMODE_NONE)

    def _draw_satellite(self):
        """Draw full 64×64 minimap."""
        s = min(self.battle_w, self.battle_h) // BATTLEFIELD_SIZE
        for gy in range(BATTLEFIELD_SIZE):
            for gx in range(BATTLEFIELD_SIZE):
                tile_type = self.state.battlefield.get_type(gy, gx)
                colors = {0: (40, 40, 40), 1: (60, 80, 60), 2: (30, 30, 180),
                          3: (80, 60, 40), 4: (20, 120, 20), 5: (140, 100, 60),
                          6: (100, 100, 100), 7: (255, 255, 0)}
                r, g, b = colors.get(tile_type, (40, 40, 40))
                sdl2.SDL_SetRenderDrawColor(self.renderer, r, g, b, 255)
                dst = sdl2.SDL_Rect(gx * s, gy * s, s, s)
                sdl2.SDL_RenderFillRect(self.renderer, dst)

        # Draw tanks as bright dots, color-coded by team
        team_colors = [
            (0, 255, 0),     # team 1: green
            (255, 0, 0),     # team 2: red
            (0, 200, 255),   # team 3: cyan
            (255, 220, 0),   # team 4: yellow
            (255, 0, 255),   # team 5: magenta
            (255, 140, 0),   # team 6+: orange
        ]
        for t in self.state.tanks:
            if t.is_dead:
                continue
            tx = t.get_var('TANKX') * s
            ty = t.get_var('TANKY') * s
            color = team_colors[(t.team - 1) % len(team_colors)] if t.team > 0 \
                else (200, 200, 200)
            sdl2.SDL_SetRenderDrawColor(self.renderer, *color, 255)
            dst = sdl2.SDL_Rect(tx, ty, s * 2, s * 2)
            sdl2.SDL_RenderFillRect(self.renderer, dst)

    def _draw_debug_panel(self):
        """Draw the debug information panel on the right side.

        With more than two tanks the panel switches to a hybrid layout:
        the currently tracked tank gets the full readout (≈210 px), and
        every other tank gets a compact one-row summary (name + team
        color + alive/dead + fuel + total damage). Press TAB in-game to
        cycle which tank gets the detail view.
        """
        x0 = self.battle_w
        sdl2.SDL_SetRenderDrawColor(self.renderer, 20, 20, 30, 255)
        dst = sdl2.SDL_Rect(x0, 0, PANEL_W, self.win_h)
        sdl2.SDL_RenderFillRect(self.renderer, dst)

        y = 8
        compact_others = len(self.state.tanks) > 2
        for i, tank in enumerate(self.state.tanks):
            if compact_others and i != self.state.tracked_tank:
                self._draw_tank_compact(tank, x0, y)
                y += 18
                continue
            # Highlight tracked tank
            if i == self.state.tracked_tank:
                sdl2.SDL_SetRenderDrawColor(self.renderer, 40, 40, 60, 255)
                dst = sdl2.SDL_Rect(x0, y - 4, PANEL_W, 210)
                sdl2.SDL_RenderFillRect(self.renderer, dst)

            color = (0, 255, 0) if tank.team <= 1 else (255, 80, 80)
            status = 'DEAD' if tank.is_dead else 'ALIVE'

            self._draw_text(f'{tank.name} [{status}]', x0 + 8, y, color)
            y += 14
            self._draw_text(f'Class: {TANK_CLASS_NAMES[tank.tank_class]}  '
                            f'Weapon: {WEAPON_NAMES[tank.weapon]}', x0 + 8, y, (180, 180, 180))
            y += 12
            self._draw_text(f'Drive: {DRIVE_NAMES[tank.drive_system]}  '
                            f'Scanner: {SCANNER_NAMES[tank.scanner]}', x0 + 8, y, (180, 180, 180))
            y += 14

            fuel = tank.get_var('FUELLEVEL')
            self._draw_text(f'Fuel: {fuel}', x0 + 8, y, (180, 180, 180))
            self._draw_bar(x0 + 80, y, 120, fuel, (0, 180, 255))
            y += 14

            # Position and direction. TANKDIR / SCANDIR are stored as
            # raw bytes (0..255) so a CCL script that does
            # ``Set TankDir = 42`` can leave a non-normalized value in
            # there. Normalize before indexing DIR_NAMES.
            tx = tank.get_var('TANKX')
            ty = tank.get_var('TANKY')
            td = tank.get_var('TANKDIR') & 7
            sd = tank.get_var('SCANDIR') & 7
            self._draw_text(f'Pos:({tx},{ty}) Dir:{DIR_NAMES[td]} Scan:{DIR_NAMES[sd]}',
                            x0 + 8, y, (180, 180, 180))
            y += 14

            # Damage bars
            damage_vars = [
                ('ARM', 'ARMORDAMAGE', (255, 100, 100)),
                ('INT', 'INTDAMAGE', (255, 150, 50)),
                ('TRD', 'TREADDAMAGE', (200, 200, 50)),
                ('SCN', 'SCANDAMAGE', (100, 200, 255)),
                ('WPN', 'WEAPDAMAGE', (200, 100, 255)),
            ]
            for label, var_name, bar_color in damage_vars:
                val = tank.get_var(var_name)
                self._draw_text(f'{label}:{val:3d}', x0 + 8, y, (180, 180, 180))
                self._draw_bar(x0 + 70, y, 100, val, bar_color)
                y += 12

            # Shield status
            if tank.shield_up:
                self._draw_text('SHIELD UP', x0 + 180, y - 24, (0, 255, 255))

            # Special items
            specials = []
            special_short = ['EM', 'CL', 'RK', 'SL', 'LI', 'JM', 'LA', 'SH', 'AC']
            for si in range(9):
                if tank.special_items[si]:
                    specials.append(special_short[si])
            if specials:
                self._draw_text(f'Items: {",".join(specials)}', x0 + 8, y, (150, 150, 150))
            y += 14

            # Scanned enemy info
            enemy_dist = tank.get_var('ENEMYDIST')
            if enemy_dist > 0:
                ex = tank.get_var('ENEMYX')
                ey = tank.get_var('ENEMYY')
                self._draw_text(f'Enemy: ({ex},{ey}) dist={enemy_dist}',
                                x0 + 8, y, (255, 255, 100))
            y += 20

        # Active count + alive teams at bottom
        alive = self.state.alive_teams()
        self._draw_text(
            f'Active: {self.state.active_count}/{len(self.state.tanks)}  '
            f'Teams alive: {len(alive)}  Idle: {self.state.idle_counter}',
            x0 + 8, self.win_h - 20, (150, 150, 150),
        )

        # Minimap pinned to the bottom-right corner of the panel.
        mm_x = x0 + PANEL_W - MINIMAP_SIZE - MINIMAP_MARGIN
        mm_y = self.win_h - MINIMAP_SIZE - 28
        if mm_y >= 0:
            self._draw_minimap(mm_x, mm_y)

    def _draw_minimap(self, x0, y0):
        """Draw a 64×64 battlefield overview with team-colored tank dots."""
        cell = MINIMAP_CELL
        # Border
        sdl2.SDL_SetRenderDrawColor(self.renderer, 80, 80, 100, 255)
        border = sdl2.SDL_Rect(x0 - 1, y0 - 1, MINIMAP_SIZE + 2, MINIMAP_SIZE + 2)
        sdl2.SDL_RenderDrawRect(self.renderer, border)

        for gy in range(BATTLEFIELD_SIZE):
            for gx in range(BATTLEFIELD_SIZE):
                tile_type = self.state.battlefield.get_type(gy, gx)
                r, g, b = MINIMAP_FALLBACK_COLORS.get(tile_type, (40, 40, 40))
                sdl2.SDL_SetRenderDrawColor(self.renderer, r, g, b, 255)
                rect = sdl2.SDL_Rect(x0 + gx * cell, y0 + gy * cell, cell, cell)
                sdl2.SDL_RenderFillRect(self.renderer, rect)

        # Tank dots — slightly larger than a cell so they're visible.
        dot = cell + 1
        for i, t in enumerate(self.state.tanks):
            if t.is_dead:
                continue
            tx = x0 + t.get_var('TANKX') * cell - 1
            ty = y0 + t.get_var('TANKY') * cell - 1
            tint = self._team_tint(t.team, False)
            sdl2.SDL_SetRenderDrawColor(self.renderer, *tint, 255)
            rect = sdl2.SDL_Rect(tx, ty, dot, dot)
            sdl2.SDL_RenderFillRect(self.renderer, rect)
            # Highlight the tracked tank with a white outline.
            if i == self.state.tracked_tank:
                sdl2.SDL_SetRenderDrawColor(self.renderer, 255, 255, 255, 255)
                ring = sdl2.SDL_Rect(tx - 1, ty - 1, dot + 2, dot + 2)
                sdl2.SDL_RenderDrawRect(self.renderer, ring)

    def _draw_tank_compact(self, tank, x0, y):
        """One-row compact summary used when there are more than two tanks."""
        if tank.is_dead:
            color = (120, 120, 120)
            label = f'{tank.name} [t{tank.team}] DEAD'
        else:
            # Two-team palette: green for team 1, red for team 2,
            # cyan for everything else.
            if tank.team == 1:
                color = (80, 220, 80)
            elif tank.team == 2:
                color = (220, 80, 80)
            else:
                color = (80, 200, 220)
            label = f'{tank.name} [t{tank.team}]'

        self._draw_text(label, x0 + 8, y, color)

        if tank.is_dead:
            return

        fuel = tank.get_var('FUELLEVEL')
        total_dmg = (
            tank.get_var('ARMORDAMAGE') + tank.get_var('INTDAMAGE')
            + tank.get_var('TREADDAMAGE') + tank.get_var('SCANDAMAGE')
            + tank.get_var('WEAPDAMAGE')
        )
        # Average damage across the 5 subsystems → 0..100
        avg_dmg = total_dmg // 5
        # Two compact bars on the right edge of the panel
        self._draw_bar(x0 + 170, y, 70, fuel, (0, 180, 255))
        self._draw_bar(x0 + 250, y, 70, avg_dmg, (255, 80, 80))

    def _draw_text(self, text, x, y, color=(255, 255, 255)):
        """Draw text using font glyphs or SDL2 fallback."""
        for ch in text:
            code = ord(ch)
            if code in self.font_textures:
                tex, _ = self.font_textures[code]
                sdl2.SDL_SetTextureColorMod(tex, *color)
                dst = sdl2.SDL_Rect(x, y, 8, 8)
                sdl2.SDL_RenderCopy(self.renderer, tex, None, dst)
            x += 7

    def _draw_bar(self, x, y, width, value, color):
        """Draw a horizontal bar (0-100 range)."""
        # Background
        sdl2.SDL_SetRenderDrawColor(self.renderer, 30, 30, 30, 255)
        dst = sdl2.SDL_Rect(x, y + 1, width, 8)
        sdl2.SDL_RenderFillRect(self.renderer, dst)
        # Fill
        fill_w = max(0, min(width, int(value * width / 100)))
        if fill_w > 0:
            sdl2.SDL_SetRenderDrawColor(self.renderer, *color, 255)
            dst = sdl2.SDL_Rect(x, y + 1, fill_w, 8)
            sdl2.SDL_RenderFillRect(self.renderer, dst)

    def present(self):
        sdl2.SDL_RenderPresent(self.renderer)

    def delay(self, ms):
        sdl2.SDL_Delay(ms)

    def cleanup(self):
        """Clean up SDL2 resources."""
        for key, (tex, raw, _) in self.textures.items():
            sdl2.SDL_DestroyTexture(tex)
        for code, (tex, raw) in self.font_textures.items():
            sdl2.SDL_DestroyTexture(tex)
        sdl2.SDL_DestroyRenderer(self.renderer)
        sdl2.SDL_DestroyWindow(self.window)
        sdl2.SDL_Quit()
