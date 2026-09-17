"""PIL-only renderer for the OMEGA web preview mode.

Mirrors the visual layout of ``omega_sim.render.renderer.Renderer``
(battlefield viewport on the left, debug panel on the right) but uses
only PIL primitives — no SDL2, no native window — so the same frames
can be served as PNGs through ``WebPreviewServer``. The Renderer class
is preserved for the desktop SDL2 build; this module is what
``--web`` (and the Claude Code Preview integration) drives.

Tile data lives in ``game_data.tiles`` as PIL ``Image`` objects with
``x_offset`` / ``y_offset`` attributes (the per-tile anchor offsets
parsed out of the TLB element header). We composite those directly,
mirroring the SDL2 renderer's blit math, which is Tdrawp/Tdrawn's
(tdraw.c:63, tdrawn.c):

    paste_x = draw_x - x_offset
    paste_y = draw_y - y_offset

Tank body / turret tinting follows the same per-team palette as the
SDL2 renderer; for PIL we colorize the alpha-masked sprite via a
fill-then-mask composite (PIL has no SDL_SetTextureColorMod analog).
"""

from PIL import Image, ImageChops, ImageDraw, ImageFont

from omega_sim.config import (
    BATTLEFIELD_SIZE, DIR_NAMES,
    DRIVE_NAMES, SCANNER_NAMES, SPRITE_EXPLOSION,
    TANK_CLASS_NAMES, TILE_SIZE, WEAPON_NAMES,
)
from omega_sim.data.file_readers import OmegaTile
# Sentinel for distinguishing "not in cache" from a cached ``None`` (which
# means "this codepoint has no glyph in OMEGA.FON" — also a valid result we
# want to memoize so repeated lookups don't keep hitting the missing-key path).
_UNCACHED = object()

from omega_sim.render._layout import (
    VIEW_TILES_X, VIEW_TILES_Y, PANEL_W, PANEL_H,
    MINIMAP_CELL, MINIMAP_SIZE, MINIMAP_MARGIN,
    FALLBACK_TILE_COLORS, DAMAGE_VARS, SPECIAL_SHORT,
    COMPACT_TEAM_COLORS, COMPACT_OTHER_TEAM_COLOR, COMPACT_DEAD_COLOR,
    OOB_COLOR, TRACKED_RING_COLOR,
    DESTROYED_LABEL_COLOR, DESTROYED_BAR_COLOR,
    team_tint,
)


class WebRenderer:
    """Render one full frame (battlefield + debug panel) into a PIL image.

    The output image is a single composited RGB ``PIL.Image`` of size
    ``(battle_w, battle_h + PANEL_H)``. Use :meth:`render_frame` for
    the raw image or :meth:`render_frame_png` for PNG-encoded bytes
    suitable for serving over HTTP.
    """

    def __init__(self, game_data, state, scale=3, *, code_trace=None):
        self.game_data = game_data
        self.state = state
        self.scale = scale
        self.show_satellite = False
        # Matches the SDL2 renderer: when ``code_trace`` is supplied
        # the server's ``toggle_code`` endpoint swaps the minimap for
        # a live P-code view of the tracked tank.
        self.code_trace = code_trace
        self.show_code = False

        self.battle_w = VIEW_TILES_X * TILE_SIZE * scale
        self.battle_h = VIEW_TILES_Y * TILE_SIZE * scale
        self.win_w = self.battle_w
        self.win_h = self.battle_h + PANEL_H

        # Pre-build a tinted copy of every TANKS.TLB sprite for each
        # team — color-modulating on every frame would be hot-loop
        # expensive in pure Python. Built lazily; populated by
        # ``_get_tank_sprite``.
        self._tinted_cache = {}

        # Text rendering: prefer the OMEGA.FON glyphs loaded by
        # GameData so the web preview matches the SDL2 renderer's
        # authentic 8×8 bitmap look. The glyphs are PIL RGBA images
        # with white pixels on a transparent ground, which we recolor
        # per-call via an alpha-mask splat (see ``_text``) and cache
        # by (ascii_code, color) so the hot loop only pays a dict
        # lookup per character once the first frame is drawn.
        # Fall back to ImageFont.load_default() if GameData couldn't
        # find OMEGA.FON — primarily for tests and for running against
        # a partial disk image.
        self._glyphs = game_data.font if getattr(game_data, 'font', None) else None
        self._glyph_cache = {}
        self._default_font = None
        if self._glyphs is None:
            try:
                self._default_font = ImageFont.load_default()
            except Exception:
                self._default_font = None

    # ----------------------------------------------------------------
    # Public API
    # ----------------------------------------------------------------

    def toggle_satellite(self):
        self.show_satellite = not self.show_satellite

    def toggle_code(self):
        """Toggle the live P-code view. No-op when ``code_trace`` is None."""
        if self.code_trace is not None:
            self.show_code = not self.show_code

    def render_frame(self):
        """Build and return a fresh PIL.Image for the current state."""
        img = Image.new('RGB', (self.win_w, self.win_h), (0, 0, 0))
        if self.show_satellite:
            self._draw_satellite(img)
        else:
            # Pre-fill the battlefield area with the off-map tint so
            # viewport cells outside [0, BATTLEFIELD_SIZE) leave a
            # subtle dark-gray square instead of hard black.
            ImageDraw.Draw(img).rectangle(
                [0, 0, self.battle_w - 1, self.battle_h - 1],
                fill=OOB_COLOR,
            )
            self._draw_battlefield(img)
        self._draw_debug_panel(img)
        return img

    def render_frame_png(self):
        """Encode the current frame as a PNG byte string."""
        from io import BytesIO
        buf = BytesIO()
        self.render_frame().save(buf, format='PNG', optimize=False)
        return buf.getvalue()

    # ----------------------------------------------------------------
    # Battlefield
    # ----------------------------------------------------------------

    def _draw_battlefield(self, canvas):
        tank = self.state.tanks[self.state.tracked_tank]
        cam_x = tank.get_var('TANKX') - VIEW_TILES_X // 2
        cam_y = tank.get_var('TANKY') - VIEW_TILES_Y // 2

        s = self.scale
        ts = TILE_SIZE
        draw = ImageDraw.Draw(canvas)

        # Terrain
        for dy in range(VIEW_TILES_Y + 1):
            for dx in range(VIEW_TILES_X + 1):
                gx = cam_x + dx
                gy = cam_y + dy
                if not (0 <= gx < BATTLEFIELD_SIZE and 0 <= gy < BATTLEFIELD_SIZE):
                    continue
                tile_idx = self.state.battlefield.get_tile_index(gy, gx)
                self._paste_tile(
                    canvas, draw, 'TERRAIN.TLB', tile_idx,
                    dx * ts * s, dy * ts * s,
                    fallback_type=self.state.battlefield.get_type(gy, gx),
                )

        # Tanks (body + turret) with team tinting.
        for i, t in enumerate(self.state.tanks):
            sx = (t.get_var('TANKX') - cam_x) * ts * s
            sy = (t.get_var('TANKY') - cam_y) * ts * s
            if not (0 <= sx < self.battle_w and 0 <= sy < self.battle_h):
                continue

            tank_dir = t.get_var('TANKDIR') & 7
            scan_dir = t.get_var('SCANDIR') & 7
            body_idx = (tank_dir - 1) & 7
            turret_idx = ((scan_dir - 1) & 7) + 8

            tint = team_tint(t.team, t.is_dead)
            self._paste_tank_sprite(canvas, draw, body_idx, sx, sy, tint, fallback=12)
            self._paste_tank_sprite(canvas, draw, turret_idx, sx, sy, tint, fallback=8)

            # Ring around the tracked tank — TAB cycles which chassis
            # gets the full panel readout and the ring shows that at
            # a glance on the main view. TANKS.TLB body sprites carry
            # ``yoff=16``, so the drawn body visually occupies the
            # tile ABOVE ``(sx, sy)`` (see ``_paste_tank_sprite``). The
            # ring has to match or it lands one tile below the tank.
            if i == self.state.tracked_tank and not t.is_dead:
                draw.rectangle(
                    [sx - 2, sy - ts * s - 2,
                     sx + ts * s + 1, sy + 1],
                    outline=TRACKED_RING_COLOR,
                )

        # Visual events. Trail events (``ev['path']`` non-None) get
        # beam or interpolated-head treatment; point events (explosions,
        # legacy callers) fall back to the classic sprite-at-point
        # grow-and-fade render.
        for ev in self.state.visual_events:
            self._paste_visual_event(canvas, draw, ev, cam_x, cam_y)

    def _paste_tile(self, canvas, draw, tlb, idx, x, y, fallback_type=None):
        tile = self._lookup_tile(tlb, idx)
        if tile is None:
            color = FALLBACK_TILE_COLORS.get(fallback_type or 0, (40, 40, 40))
            draw.rectangle(
                [x, y, x + TILE_SIZE * self.scale - 1,
                 y + TILE_SIZE * self.scale - 1],
                fill=color,
            )
            return
        img = self._scaled_image(tile.image)
        canvas.paste(
            img,
            (x - tile.x_offset * self.scale, y - tile.y_offset * self.scale),
            img,
        )

    def _paste_tank_sprite(self, canvas, draw, idx, sx, sy, tint, fallback):
        tile = self._lookup_tile('TANKS.TLB', idx)
        if tile is None:
            offset = (TILE_SIZE - fallback) // 2 * self.scale
            draw.rectangle(
                [sx + offset, sy + offset,
                 sx + offset + fallback * self.scale - 1,
                 sy + offset + fallback * self.scale - 1],
                fill=tint,
            )
            return
        sprite = self._get_tank_sprite(idx, tint)
        canvas.paste(
            sprite,
            (sx - tile.x_offset * self.scale, sy - tile.y_offset * self.scale),
            sprite,
        )

    _TRAIL_COLORS = {
        'explosion': (255, 200, 0),
        'projectile': (240, 240, 200),
        'laser': (255, 40, 40),
        'plasma': (220, 80, 255),
    }

    def _paste_visual_event(self, canvas, draw, ev, cam_x, cam_y):
        kind = ev['type']
        max_frames = max(1, ev['max_frames'])
        phase = ev['frame'] / max_frames

        path = ev.get('path')
        if path:
            if kind == 'projectile':
                self._paste_projectile_head(draw, path, phase, cam_x, cam_y)
            else:
                self._paste_beam(draw, kind, path, phase, cam_x, cam_y)
            return

        # Legacy point event — render at (ev['x'], ev['y']).
        s = self.scale
        ts = TILE_SIZE
        ex = (ev['x'] - cam_x) * ts * s
        ey = (ev['y'] - cam_y) * ts * s
        if not (0 <= ex < self.battle_w and 0 <= ey < self.battle_h):
            return
        self._paste_point_event(canvas, draw, kind, phase, ex, ey)

    def _tile_px(self, y, x, cam_x, cam_y):
        """Convert a battlefield ``(y, x)`` to the visual cell center.

        Mirrors the tank sprite anchor convention: TANKS.TLB body
        sprites have ``yoff=16`` and are drawn with their bottom edge
        at ``sy = y * ts * s``, so the visible cell is
        ``[sy - ts*s, sy]`` in y and ``[sx, sx + ts*s]`` in x.
        Projectile trails and beams have to pass through here to line
        up with the tanks they're fired between.
        """
        ts = TILE_SIZE
        s = self.scale
        return ((x - cam_x) * ts * s + (ts * s) // 2,
                (y - cam_y) * ts * s - (ts * s) // 2)

    def _paste_projectile_head(self, draw, path, phase, cam_x, cam_y):
        """Bright head sliding along ``path`` with a short dim tail."""
        idx = min(len(path) - 1, max(0, int(phase * len(path))))
        color = self._TRAIL_COLORS['projectile']

        # Tail: 4 cells behind, alpha-fading.
        for k in range(1, 5):
            t = idx - k
            if t < 0:
                break
            py, px = path[t]
            vx, vy = self._tile_px(py, px, cam_x, cam_y)
            if not (0 <= vx < self.battle_w and 0 <= vy < self.battle_h):
                continue
            size = max(1, (TILE_SIZE * self.scale) // 3 - k)
            shade = max(30, 180 - k * 40)
            tail = tuple(c * shade // 255 for c in color)
            draw.rectangle(
                [vx - size // 2, vy - size // 2,
                 vx - size // 2 + size - 1, vy - size // 2 + size - 1],
                fill=tail,
            )

        # Head.
        hy, hx = path[idx]
        hxp, hyp = self._tile_px(hy, hx, cam_x, cam_y)
        if 0 <= hxp < self.battle_w and 0 <= hyp < self.battle_h:
            size = max(2, (TILE_SIZE * self.scale) // 2)
            draw.rectangle(
                [hxp - size // 2, hyp - size // 2,
                 hxp - size // 2 + size - 1, hyp - size // 2 + size - 1],
                fill=color,
            )

    def _paste_beam(self, draw, kind, path, phase, cam_x, cam_y):
        """Draw a full laser/plasma beam from ``path[0]`` to ``path[-1]``.

        PIL has no alpha on ``draw.line`` directly, but we can
        approximate a fade by darkening the color toward background as
        ``phase`` rises. Good enough for the web preview; the SDL2
        renderer uses real alpha blending.
        """
        color = self._TRAIL_COLORS.get(kind, (255, 255, 255))
        # Fade: at phase 0 full bright, at phase 1 we're at ~25% brightness.
        fade = max(0.25, 1.0 - phase)
        shaded = tuple(int(c * fade) for c in color)

        points = [self._tile_px(py, px, cam_x, cam_y) for (py, px) in path]
        if len(points) < 2:
            return
        draw.line(points, fill=shaded, width=max(2, self.scale))

    def _paste_point_event(self, canvas, draw, kind, phase, ex, ey):
        """Classic sprite-at-point render for explosions."""
        tile = self._lookup_tile('TANKS.TLB', SPRITE_EXPLOSION)
        if tile is None:
            color = self._TRAIL_COLORS.get(kind, (255, 255, 255))
            size = TILE_SIZE * self.scale
            draw.rectangle([ex, ey, ex + size - 1, ey + size - 1], fill=color)
            return

        sprite = self._scaled_image(tile.image)
        if kind == 'explosion':
            grow = 0.6 + 0.6 * phase
            tw, th = sprite.size
            new_w = max(1, int(tw * grow))
            new_h = max(1, int(th * grow))
            scaled = sprite.resize((new_w, new_h), Image.NEAREST)
            alpha = max(0, int(255 * (1.0 - phase)))
            scaled = self._apply_alpha(scaled, alpha)
            offset_x = (tw - new_w) // 2
            offset_y = (th - new_h) // 2
            canvas.paste(
                scaled,
                (ex - tile.x_offset * self.scale + offset_x,
                 ey - tile.y_offset * self.scale + offset_y),
                scaled,
            )
        else:
            alpha = max(0, int(255 * (1.0 - phase * 0.5)))
            faded = self._apply_alpha(sprite, alpha)
            canvas.paste(
                faded,
                (ex - tile.x_offset * self.scale,
                 ey - tile.y_offset * self.scale),
                faded,
            )

    # ----------------------------------------------------------------
    # Satellite (full minimap)
    # ----------------------------------------------------------------

    def _draw_satellite(self, canvas):
        draw = ImageDraw.Draw(canvas)
        cell = max(1, min(self.battle_w, self.battle_h) // BATTLEFIELD_SIZE)
        for gy in range(BATTLEFIELD_SIZE):
            for gx in range(BATTLEFIELD_SIZE):
                tile_type = self.state.battlefield.get_type(gy, gx)
                color = FALLBACK_TILE_COLORS.get(tile_type, (40, 40, 40))
                draw.rectangle(
                    [gx * cell, gy * cell,
                     gx * cell + cell - 1, gy * cell + cell - 1],
                    fill=color,
                )

        for t in self.state.tanks:
            if t.is_dead:
                continue
            tx = t.get_var('TANKX') * cell
            ty = t.get_var('TANKY') * cell
            tint = team_tint(t.team, False)
            draw.rectangle(
                [tx, ty, tx + cell * 2 - 1, ty + cell * 2 - 1],
                fill=tint,
            )

    # ----------------------------------------------------------------
    # Debug panel
    # ----------------------------------------------------------------

    def _draw_debug_panel(self, canvas):
        y0 = self.battle_h
        draw = ImageDraw.Draw(canvas)
        draw.rectangle([0, y0, self.win_w - 1, self.win_h - 1],
                       fill=(20, 20, 30))

        compact_others = len(self.state.tanks) > 2
        compact_y = y0 + 8 + 14
        compact_col_x = None

        col_index = 0
        for i, tank in enumerate(self.state.tanks):
            if compact_others and i != self.state.tracked_tank:
                if compact_col_x is None:
                    compact_col_x = col_index * PANEL_W
                    col_index += 1
                    self._text(draw, 'OTHER TANKS',
                               compact_col_x + 8, y0 + 8, (200, 200, 200))
                self._draw_tank_compact(draw, tank, compact_col_x, compact_y)
                compact_y += 18
                continue

            x0 = col_index * PANEL_W
            col_index += 1
            y = y0 + 8

            if i == self.state.tracked_tank:
                draw.rectangle(
                    [x0, y0, x0 + PANEL_W - 1, self.win_h - 1],
                    fill=(40, 40, 60),
                )

            color = (0, 255, 0) if tank.team <= 1 else (255, 80, 80)
            status = 'DEAD' if tank.is_dead else 'ALIVE'

            self._text(draw, f'{tank.name} [{status}]', x0 + 8, y, color)
            y += 14
            self._text(draw,
                       f'Class: {TANK_CLASS_NAMES[tank.tank_class]}  '
                       f'Weapon: {WEAPON_NAMES[tank.weapon]}',
                       x0 + 8, y, (180, 180, 180))
            y += 12
            self._text(draw,
                       f'Drive: {DRIVE_NAMES[tank.drive_system]}  '
                       f'Scanner: {SCANNER_NAMES[tank.scanner]}',
                       x0 + 8, y, (180, 180, 180))
            y += 14

            fuel = tank.get_var('FUELLEVEL')
            self._text(draw, f'Fuel: {fuel}', x0 + 8, y, (180, 180, 180))
            self._bar(draw, x0 + 80, y, 120, fuel, (0, 180, 255))
            y += 14

            tx = tank.get_var('TANKX')
            ty = tank.get_var('TANKY')
            td = tank.get_var('TANKDIR') & 7
            sd = tank.get_var('SCANDIR') & 7
            self._text(draw,
                       f'Pos:({tx},{ty}) Dir:{DIR_NAMES[td]} Scan:{DIR_NAMES[sd]}',
                       x0 + 8, y, (180, 180, 180))
            y += 14

            for label, var_name, bar_color in DAMAGE_VARS:
                val = tank.get_var(var_name)
                # Destroyed subsystems (damage pegged at 100) flip the
                # label + bar to a loud red so the panel makes it obvious
                # which subsystem is offline without having to read the
                # number.
                if val >= 100:
                    label_color = DESTROYED_LABEL_COLOR
                    fill_color = DESTROYED_BAR_COLOR
                else:
                    label_color = (180, 180, 180)
                    fill_color = bar_color
                self._text(draw, f'{label}:{val:3d}',
                           x0 + 8, y, label_color)
                self._bar(draw, x0 + 70, y, 100, val, fill_color)
                y += 12

            if tank.shield_up:
                self._text(draw, 'SHIELD UP', x0 + 180, y - 24, (0, 255, 255))

            specials = [SPECIAL_SHORT[si] for si in range(9)
                        if tank.special_items[si]]
            if specials:
                self._text(draw, f'Items: {",".join(specials)}',
                           x0 + 8, y, (150, 150, 150))
            y += 14

            enemy_dist = tank.get_var('ENEMYDIST')
            if enemy_dist > 0:
                ex = tank.get_var('ENEMYX')
                ey = tank.get_var('ENEMYY')
                self._text(draw,
                           f'Enemy: ({ex},{ey}) dist={enemy_dist}',
                           x0 + 8, y, (255, 255, 100))

        alive = self.state.alive_teams()
        self._text(draw,
                   f'Tick: {self.state.tick_count}  '
                   f'Active: {self.state.active_count}/{len(self.state.tanks)}  '
                   f'Teams alive: {len(alive)}  Idle: {self.state.idle_counter}',
                   8, self.win_h - 14, (150, 150, 150))

        # Minimap OR live code trace — the 'toggle_code' control swaps
        # them. Mirrors the SDL2 renderer's 'C' key behavior.
        mm_x = self.win_w - MINIMAP_SIZE - MINIMAP_MARGIN
        mm_y = y0 + (PANEL_H - MINIMAP_SIZE) // 2
        if self.show_code and self.code_trace is not None:
            self._draw_code_panel(draw, mm_x, mm_y)
        else:
            self._draw_minimap(draw, mm_x, mm_y)

    def _draw_minimap(self, draw, x0, y0):
        """64×64 battlefield overview with team-colored tank dots."""
        cell = MINIMAP_CELL
        # Border
        draw.rectangle(
            [x0 - 1, y0 - 1, x0 + MINIMAP_SIZE, y0 + MINIMAP_SIZE],
            outline=(80, 80, 100),
        )
        for gy in range(BATTLEFIELD_SIZE):
            for gx in range(BATTLEFIELD_SIZE):
                tile_type = self.state.battlefield.get_type(gy, gx)
                color = FALLBACK_TILE_COLORS.get(tile_type, (40, 40, 40))
                draw.rectangle(
                    [x0 + gx * cell, y0 + gy * cell,
                     x0 + gx * cell + cell - 1, y0 + gy * cell + cell - 1],
                    fill=color,
                )

        # Headquarters markers: each HQ tile gets a larger team-colored
        # square (with a dark outline so it doesn't bleed into bright
        # terrain) before the tank dots are drawn, so the minimap
        # doubles as a "who holds what" readout. Mirrors the SDL2
        # renderer's HQ overlay block.
        hq_size = cell + 2
        for (hy, hx), team in self.state.hq_owners.items():
            tint = team_tint(team, False) if team > 0 else (200, 200, 200)
            hx0 = x0 + hx * cell - 1
            hy0 = y0 + hy * cell - 1
            draw.rectangle(
                [hx0, hy0, hx0 + hq_size - 1, hy0 + hq_size - 1],
                fill=tint, outline=(20, 20, 20),
            )

        dot = cell + 1
        for i, t in enumerate(self.state.tanks):
            if t.is_dead:
                continue
            tx = x0 + t.get_var('TANKX') * cell - 1
            ty = y0 + t.get_var('TANKY') * cell - 1
            tint = team_tint(t.team, False)
            draw.rectangle([tx, ty, tx + dot - 1, ty + dot - 1], fill=tint)
            if i == self.state.tracked_tank:
                draw.rectangle(
                    [tx - 1, ty - 1, tx + dot, ty + dot],
                    outline=(255, 255, 255),
                )

    def _draw_code_panel(self, draw, x0, y0):
        """Live P-code view of the tracked tank (swaps for the minimap).

        Layout matches the SDL2 renderer's ``_draw_code_panel``: header
        line with tank name and current PC, then a bottom-anchored list
        of the most recent opcode dispatches (PC + disassembly).
        """
        tank = self.state.tanks[self.state.tracked_tank]
        lines = self.code_trace.get_lines(tank.name)

        # Panel background + border so the region reads as a distinct
        # block even before any trace lines have arrived.
        draw.rectangle(
            [x0 - 1, y0 - 1, x0 + MINIMAP_SIZE, y0 + MINIMAP_SIZE],
            fill=(15, 15, 25), outline=(80, 80, 100),
        )

        pc = tank.pc
        self._text(draw, f'{tank.name}  PC=0x{pc:04x}',
                   x0 + 4, y0 + 2, (255, 220, 120))

        if not lines:
            self._text(draw, '(no opcodes yet)', x0 + 4, y0 + 14,
                       (150, 150, 150))
            return

        row_h = 10
        available = (MINIMAP_SIZE - 14) // row_h
        visible = lines[-available:]
        y = y0 + 14 + max(0, available - len(visible)) * row_h
        for _tick, line_pc, text in visible:
            max_text_chars = (MINIMAP_SIZE - 8) // 7 - 7
            if len(text) > max_text_chars:
                text = text[:max_text_chars - 1] + '…'
            self._text(draw, f'{line_pc:04x} {text}',
                       x0 + 4, y, (180, 220, 180))
            y += row_h

    def _draw_tank_compact(self, draw, tank, x0, y):
        if tank.is_dead:
            color = COMPACT_DEAD_COLOR
            label = f'{tank.name} [t{tank.team}] DEAD'
        else:
            color = COMPACT_TEAM_COLORS.get(tank.team, COMPACT_OTHER_TEAM_COLOR)
            label = f'{tank.name} [t{tank.team}]'

        self._text(draw, label, x0 + 8, y, color)
        if tank.is_dead:
            return

        fuel = tank.get_var('FUELLEVEL')
        total_dmg = (
            tank.get_var('ARMORDAMAGE') + tank.get_var('INTDAMAGE')
            + tank.get_var('TREADDAMAGE') + tank.get_var('SCANDAMAGE')
            + tank.get_var('WEAPDAMAGE')
        )
        avg_dmg = total_dmg // 5
        self._bar(draw, x0 + 170, y, 70, fuel, (0, 180, 255))
        self._bar(draw, x0 + 250, y, 70, avg_dmg, (255, 80, 80))

    # ----------------------------------------------------------------
    # Helpers
    # ----------------------------------------------------------------

    def _lookup_tile(self, tlb, idx):
        tiles = self.game_data.tiles.get(tlb)
        if not tiles or idx < 0 or idx >= len(tiles):
            return None
        tile = tiles[idx]
        if not isinstance(tile, OmegaTile):
            return None
        if not isinstance(tile.image, Image.Image):
            return None
        return tile

    def _scaled_image(self, img):
        """Return ``img`` scaled by ``self.scale`` (cached on the source)."""
        cache = getattr(img, '_omega_scaled_cache', None)
        if cache is None:
            cache = {}
            try:
                img._omega_scaled_cache = cache
            except AttributeError:
                pass
        if self.scale not in cache:
            w, h = img.size
            cache[self.scale] = img.resize(
                (w * self.scale, h * self.scale), Image.NEAREST,
            )
        return cache[self.scale]

    def _get_tank_sprite(self, idx, tint):
        """Return a tinted + scaled copy of TANKS.TLB[idx] for ``tint``.

        Mirrors SDL2's SetTextureColorMod behavior, which is a per-pixel
        RGB multiply (``out = src * tint / 255``) leaving alpha alone.
        An earlier version of this method built a flat solid-color
        silhouette via ``Image.new(...) + putalpha``, which dropped all
        of the sprite's internal shading — the original Atari ST tank
        artwork has multiple shades inside the body and turret outline,
        and a 1-bit silhouette renders as an unrecognizable blob.

        We use ``ImageChops.multiply`` against a solid-color RGBA image,
        then re-attach the source alpha so anti-aliased edges are
        preserved.
        """
        cache_key = (idx, tint, self.scale)
        cached = self._tinted_cache.get(cache_key)
        if cached is not None:
            return cached
        tile = self._lookup_tile('TANKS.TLB', idx)
        if tile is None:
            return None
        scaled = self._scaled_image(tile.image)
        if scaled.mode != 'RGBA':
            scaled = scaled.convert('RGBA')
        src_alpha = scaled.split()[-1]
        solid = Image.new('RGBA', scaled.size, tint + (255,))
        tinted = ImageChops.multiply(scaled, solid)
        tinted.putalpha(src_alpha)
        self._tinted_cache[cache_key] = tinted
        return tinted

    def _apply_alpha(self, img, alpha):
        if img.mode != 'RGBA':
            img = img.convert('RGBA')
        if alpha >= 255:
            return img
        a = img.split()[-1].point(lambda v: v * alpha // 255)
        out = img.copy()
        out.putalpha(a)
        return out

    def _text(self, draw, text, x, y, color):
        """Draw an 8×8 OMEGA.FON string at ``(x, y)`` in ``color``.

        When OMEGA.FON is available, this walks the string one char at
        a time and calls ``ImageDraw.bitmap`` for each glyph — the
        bitmap call takes an L-mode mask and a fill color, which is
        exactly how the canonical SDL2 renderer's
        ``SDL_SetTextureColorMod`` approach works and keeps colored
        text cheap without allocating per-color RGBA copies. Characters
        missing from the font table (anything outside 0x00–0x7F, or
        not loaded by ``load_font``) simply advance the cursor without
        drawing, so the layout stays stable even for unusual input.

        Character cell is 8×8 px advancing 7 px per character, matching
        the SDL2 renderer's ``_draw_text`` spacing.

        Falls back to the PIL default font (or the ``draw.text``
        baseline) when no OMEGA.FON was loaded; primarily a
        convenience for tests and for running against a partial disk.
        """
        if self._glyphs is None:
            if self._default_font is not None:
                draw.text((x, y), text, fill=color, font=self._default_font)
            else:
                draw.text((x, y), text, fill=color)
            return

        for ch in text:
            code = ord(ch)
            mask = self._glyph_mask(code)
            if mask is not None:
                draw.bitmap((x, y), mask, fill=color)
            x += 7

    def _glyph_mask(self, code):
        """Return an L-mode alpha mask for glyph ``code``, cached.

        The raw ``load_font`` glyphs are 8×8 RGBA with white pixels on
        transparent. ``ImageDraw.bitmap`` wants an L-mode bitmap, so
        we pre-extract the alpha channel once per codepoint and cache
        it — subsequent draws are a cheap dict lookup. Missing glyphs
        cache as ``None`` so repeated misses don't re-hit the dict.
        """
        cached = self._glyph_cache.get(code, _UNCACHED)
        if cached is not _UNCACHED:
            return cached
        glyph = self._glyphs.get(code)
        if glyph is None:
            self._glyph_cache[code] = None
            return None
        mask = glyph.getchannel('A')
        self._glyph_cache[code] = mask
        return mask

    def _bar(self, draw, x, y, width, value, color):
        draw.rectangle([x, y + 1, x + width - 1, y + 9], fill=(30, 30, 30))
        fill_w = max(0, min(width, int(value * width / 100)))
        if fill_w > 0:
            draw.rectangle([x, y + 1, x + fill_w - 1, y + 9], fill=color)
