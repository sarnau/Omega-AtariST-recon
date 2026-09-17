"""PySDL2 renderer for the OMEGA battle simulator."""

import ctypes
import sdl2
import sdl2.ext
from PIL import Image

from omega_sim.config import (
    PALETTE_RGB, TILE_SIZE, BATTLEFIELD_SIZE,
    SPRITE_EXPLOSION, DIR_NAMES,
    TANK_CLASS_NAMES, WEAPON_NAMES, DRIVE_NAMES, SCANNER_NAMES,
)
from omega_sim.data.file_readers import OmegaTile
from omega_sim.render._layout import (
    VIEW_TILES_X, VIEW_TILES_Y, PANEL_W, PANEL_H,
    MINIMAP_CELL, MINIMAP_SIZE, MINIMAP_MARGIN,
    FALLBACK_TILE_COLORS, DAMAGE_VARS, SPECIAL_SHORT,
    COMPACT_TEAM_COLORS, COMPACT_OTHER_TEAM_COLOR, COMPACT_DEAD_COLOR,
    OOB_COLOR, TRACKED_RING_COLOR,
    DESTROYED_LABEL_COLOR, DESTROYED_BAR_COLOR,
    team_tint,
)


class Renderer:
    """SDL2 renderer for the battle simulator."""

    def __init__(self, game_data, state, scale=3, *, code_trace=None):
        self.game_data = game_data
        self.state = state
        self.scale = scale
        self.show_satellite = False
        # When ``code_trace`` is supplied the 'C' key (or the on-screen
        # button) toggles a panel that replaces the minimap with the
        # tracked tank's most recent P-code dispatches. None disables
        # the feature entirely — no button is drawn and clicks on its
        # usual position are ignored.
        self.code_trace = code_trace
        self.show_code = False
        # Populated by ``_draw_code_button`` each frame so
        # ``handle_click`` knows where the button is. ``None`` means
        # no button is currently on screen (feature disabled).
        self._code_btn_rect = None

        # Calculate window size
        self.battle_w = VIEW_TILES_X * TILE_SIZE * scale
        self.battle_h = VIEW_TILES_Y * TILE_SIZE * scale
        self.win_w = self.battle_w
        self.win_h = self.battle_h + PANEL_H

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
        element header. The C subtracts these from the requested draw
        position before blitting: Tdrawp takes off the column hot spot
        (tdraw.c:63, ``x -= h.th_x``) and Tdrawn the row hot spot before
        handing the body to Trender (tdrawn.c). So each tile sprite is
        positioned relative to a notional anchor point — without this,
        tank turrets and other multi-element sprites don't sit on top of
        their bodies correctly.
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

    def toggle_code(self):
        """Toggle the live P-code view. No-op when ``code_trace`` is None.

        When on, the minimap region of the debug panel is replaced by a
        text panel listing the tracked tank's most recent opcode
        dispatches. Press 'C' again to restore the minimap.
        """
        if self.code_trace is not None:
            self.show_code = not self.show_code

    def handle_click(self, x, y):
        """Dispatch a left-click at window-pixel ``(x, y)``.

        Returns True if the click hit one of the on-screen UI buttons
        (currently just the code-view toggle). Returns False otherwise
        so callers can process the click for something else — e.g. a
        future "click tank on minimap to track" feature.
        """
        rect = self._code_btn_rect
        if rect is not None:
            bx, by, bw, bh = rect
            if bx <= x < bx + bw and by <= y < by + bh:
                self.toggle_code()
                return True
        return False

    def poll_events(self):
        """Poll SDL2 events, yield ``(type, data)`` tuples.

        Emitted event types:

        * ``('QUIT', None)`` — window close button / system quit.
        * ``('KEY', name)`` — keyboard shortcut pressed.
        * ``('CLICK', (x, y))`` — left mouse click at window-pixel
          coordinates ``(x, y)``. Consumed by ``handle_click`` so the
          UI buttons (currently just the code-view toggle) work with
          the mouse in addition to the keyboard shortcuts.
        """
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
                    sdl2.SDLK_c: 'C',
                }
                if sym in key_map:
                    yield ('KEY', key_map[sym])
            elif event.type == sdl2.SDL_MOUSEBUTTONDOWN:
                if event.button.button == sdl2.SDL_BUTTON_LEFT:
                    yield ('CLICK', (event.button.x, event.button.y))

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

        # Fill the whole viewport with the off-map color first so any
        # cell outside [0, BATTLEFIELD_SIZE) leaves a subtle dark-gray
        # square instead of hard black. Makes the battlefield edges
        # visible when the camera is near a corner.
        sdl2.SDL_SetRenderDrawColor(self.renderer, *OOB_COLOR, 255)
        dst = sdl2.SDL_Rect(0, 0, self.battle_w, self.battle_h)
        sdl2.SDL_RenderFillRect(self.renderer, dst)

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
                        r, g, b = FALLBACK_TILE_COLORS.get(tile_type, (40, 40, 40))
                        sdl2.SDL_SetRenderDrawColor(self.renderer, r, g, b, 255)
                        dst = sdl2.SDL_Rect(dx * ts * s, dy * ts * s, ts * s, ts * s)
                        sdl2.SDL_RenderFillRect(self.renderer, dst)

        # Draw tanks. drwtank() (drwtank.c:84-88) does NOT have separate
        # team sprites in TANKS.TLB:
        #   body sprites are TNK_BODY + 0..7 (one per direction; the C
        #     writes ``face ? face - 1 : TNK_BODY + 7``, so N maps to
        #     slot 7, NE to 0, E to 1, ..., NW to 6 — ``(dir - 1) & 7``)
        #   turret/gun sprites are TNK_TURRET (8) + the same remapping
        #   indices 16-23 are TNK_SCAN, the eight step arrows drwstep()
        #     flashes on the square a tank is moving into
        #     (drwstep.c:70-71) — not team-2 tanks. Drawing them as tank
        #     bodies is what produced the "transmission wave" bug.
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

            tint = team_tint(t.team, t.is_dead)
            self._draw_tank_sprite_or_fallback(
                'TANKS.TLB', body_idx, sx, sy, ts, s, tint,
                fallback_size=12,
            )
            self._draw_tank_sprite_or_fallback(
                'TANKS.TLB', turret_idx, sx, sy, ts, s, tint,
                fallback_size=8,
            )

            # Ring around the tracked tank so the operator can tell at
            # a glance which chassis the debug panel is reporting on —
            # TAB cycles this in multi-tank battles. TANKS.TLB body
            # sprites carry ``yoff=16``, which means the body visually
            # occupies the tile ABOVE ``(sx, sy)`` (the draw routine
            # subtracts yoff*s from the paste y so the sprite extends
            # upward from ``sy``). The ring has to match that same
            # offset or it ends up below the tank.
            if i == self.state.tracked_tank and not t.is_dead:
                sdl2.SDL_SetRenderDrawColor(
                    self.renderer, *TRACKED_RING_COLOR, 255,
                )
                ring = sdl2.SDL_Rect(
                    sx - 2, sy - ts * s - 2, ts * s + 4, ts * s + 4,
                )
                sdl2.SDL_RenderDrawRect(self.renderer, ring)

        # Draw visual events (projectiles, lasers, plasma, explosions).
        # Each event has a frame counter; the renderer derives an animation
        # phase in [0, 1] from frame / max_frames and uses it to fade or
        # scale the sprite. Trail events (``ev['path']`` non-None) carry
        # the full flight path so projectiles can be interpolated along
        # their route and beams can be drawn as a single bright line.
        for ev in self.state.visual_events:
            self._draw_visual_event(ev, cam_x, cam_y, ts, s)

    def _draw_tank_sprite_or_fallback(self, tlb, idx, sx, sy, ts, s,
                                      tint, fallback_size):
        """Draw a tank-related sprite (body, turret) with a tint, or
        a fallback colored rectangle if the texture isn't loaded.

        Per-tile xOffset/yOffset from the TLB element header are
        SUBTRACTED from the draw position, mirroring Tdrawp/Tdrawn
        (tdraw.c:63, tdrawn.c). This is what positions tank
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
        screen position. drwshot() (drwshot.c:59-67) computes the glyph
        as ``TNK_SHOT + shotpic[kind] + 5 * (x & 3)``, plus one on the
        odd steps of kinds 1 and 2: four copies of the five shapes, each
        pre-shifted by one unit, with ``x & 3`` choosing the copy while
        the x handed to Tdraw is rounded down to a multiple of four.
        There's no direction-indexed sprite layout to match here; the
        original game animates the projectile pixel by pixel.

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

    _TRAIL_COLORS = {
        'explosion': (255, 200, 0),
        'projectile': (240, 240, 200),
        'laser': (255, 40, 40),
        'plasma': (220, 80, 255),
    }

    def _tile_visual_center(self, y, x, cam_x, cam_y, ts, s):
        """Pixel center of the visual cell at battlefield ``(y, x)``.

        Mirrors the anchor convention that tank sprites use: a body
        with ``yoff=16`` is drawn so its bottom edge lines up with
        ``sy = y * ts * s``, meaning the visible cell spans
        ``[sy - ts*s, sy]`` in y and ``[sx, sx + ts*s]`` in x.
        Projectiles, beams, and selection rings all have to use this
        same box or they drift one tile vertically away from the tanks.
        """
        sx = (x - cam_x) * ts * s
        sy = (y - cam_y) * ts * s
        return sx + (ts * s) // 2, sy - (ts * s) // 2

    def _draw_visual_event(self, ev, cam_x, cam_y, ts, s):
        """Render one queued visual effect.

        Dispatches on ``ev['path']``: trail events (projectile /
        laser / plasma with a recorded flight path) get beam or
        head-sprite treatment; point events (explosions and any
        legacy event without a path) get the classic grow-and-fade
        sprite at ``(ev['x'], ev['y'])``.
        """
        kind = ev['type']
        max_frames = ev['max_frames'] or 1
        phase = ev['frame'] / max_frames

        path = ev.get('path')
        if path:
            if kind == 'projectile':
                self._draw_projectile_head(path, phase, cam_x, cam_y, ts, s)
            else:
                self._draw_beam(kind, path, phase, cam_x, cam_y, ts, s)
            return

        # Legacy point event (explosion, or any pre-trail caller).
        ex = (ev['x'] - cam_x) * ts * s
        ey = (ev['y'] - cam_y) * ts * s
        if not (0 <= ex < self.battle_w and 0 <= ey < self.battle_h):
            return
        self._draw_point_event(kind, phase, ex, ey, ts, s)

    def _draw_projectile_head(self, path, phase, cam_x, cam_y, ts, s):
        """Slide a bright head sprite along ``path`` by ``phase``.

        One path cell per frame: at phase 0 we're at ``path[0]``, at
        phase 1 at ``path[-1]``. A faint dimmer trail is drawn at a
        handful of previous cells so the head has a visible tail and
        single-pixel movement doesn't look like a teleport.

        All pixel coords go through ``_tile_visual_center`` so the
        head sits inside the same visual cell the tank sprite occupies
        (one tile above the grid row — see the helper docstring).
        """
        idx = min(len(path) - 1, max(0, int(phase * len(path))))
        color = self._TRAIL_COLORS['projectile']

        # Dim trailing tail — 4 cells behind the head, fading out.
        sdl2.SDL_SetRenderDrawBlendMode(
            self.renderer, sdl2.SDL_BLENDMODE_BLEND,
        )
        for k in range(1, 5):
            t = idx - k
            if t < 0:
                break
            ty, tx = path[t]
            cx, cy = self._tile_visual_center(ty, tx, cam_x, cam_y, ts, s)
            if not (0 <= cx < self.battle_w and 0 <= cy < self.battle_h):
                continue
            alpha = max(0, 180 - k * 40)
            sdl2.SDL_SetRenderDrawColor(self.renderer, *color, alpha)
            size = max(1, (ts * s) // 3 - k)
            dst = sdl2.SDL_Rect(cx - size // 2, cy - size // 2, size, size)
            sdl2.SDL_RenderFillRect(self.renderer, dst)

        # Bright head on top.
        hy, hx = path[idx]
        hx_px, hy_px = self._tile_visual_center(hy, hx, cam_x, cam_y, ts, s)
        if 0 <= hx_px < self.battle_w and 0 <= hy_px < self.battle_h:
            sdl2.SDL_SetRenderDrawColor(self.renderer, *color, 255)
            size = max(2, (ts * s) // 2)
            dst = sdl2.SDL_Rect(hx_px - size // 2, hy_px - size // 2, size, size)
            sdl2.SDL_RenderFillRect(self.renderer, dst)
        sdl2.SDL_SetRenderDrawBlendMode(
            self.renderer, sdl2.SDL_BLENDMODE_NONE,
        )

    def _draw_beam(self, kind, path, phase, cam_x, cam_y, ts, s):
        """Draw a laser/plasma beam as a single line that fades out.

        The entire line from ``path[0]`` to ``path[-1]`` is drawn every
        frame until the event expires, with alpha ramping down by
        ``phase``. Uses SDL's line primitive so beams render as one
        crisp stroke regardless of slope.
        """
        color = self._TRAIL_COLORS.get(kind, (255, 255, 255))
        alpha = max(0, int(255 * (1.0 - phase)))
        sdl2.SDL_SetRenderDrawBlendMode(
            self.renderer, sdl2.SDL_BLENDMODE_BLEND,
        )
        sdl2.SDL_SetRenderDrawColor(self.renderer, *color, alpha)

        def to_px(y, x):
            return self._tile_visual_center(y, x, cam_x, cam_y, ts, s)

        prev = None
        for (py, px) in path:
            cur = to_px(py, px)
            if prev is not None:
                sdl2.SDL_RenderDrawLine(
                    self.renderer, prev[0], prev[1], cur[0], cur[1],
                )
            prev = cur

        # Thicken plasma/laser beams by drawing two parallel lines
        # offset by 1 pixel on each side. Costs almost nothing and
        # makes fast beams readable at scale=1.
        if len(path) >= 2:
            prev = None
            for (py, px) in path:
                cur = to_px(py, px)
                if prev is not None:
                    sdl2.SDL_RenderDrawLine(
                        self.renderer,
                        prev[0] + 1, prev[1], cur[0] + 1, cur[1],
                    )
                    sdl2.SDL_RenderDrawLine(
                        self.renderer,
                        prev[0], prev[1] + 1, cur[0], cur[1] + 1,
                    )
                prev = cur
        sdl2.SDL_SetRenderDrawBlendMode(
            self.renderer, sdl2.SDL_BLENDMODE_NONE,
        )

    def _draw_point_event(self, kind, phase, ex, ey, ts, s):
        """Grow-and-fade sprite for explosions (and any legacy caller)."""
        sprite_idx = self._visual_sprite_index(kind, 0)
        key = ('TANKS.TLB', sprite_idx)
        if key in self.textures:
            tex, _, (tw, th), (xoff, yoff) = self.textures[key]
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
            r, g, b = self._TRAIL_COLORS.get(kind, (255, 255, 255))
            alpha = max(0, int(255 * (1.0 - phase)))
            sdl2.SDL_SetRenderDrawBlendMode(
                self.renderer, sdl2.SDL_BLENDMODE_BLEND,
            )
            sdl2.SDL_SetRenderDrawColor(self.renderer, r, g, b, alpha)
            dst = sdl2.SDL_Rect(ex, ey, ts * s, ts * s)
            sdl2.SDL_RenderFillRect(self.renderer, dst)
            sdl2.SDL_SetRenderDrawBlendMode(
                self.renderer, sdl2.SDL_BLENDMODE_NONE,
            )

    def _draw_satellite(self):
        """Draw full 64×64 minimap."""
        s = min(self.battle_w, self.battle_h) // BATTLEFIELD_SIZE
        for gy in range(BATTLEFIELD_SIZE):
            for gx in range(BATTLEFIELD_SIZE):
                tile_type = self.state.battlefield.get_type(gy, gx)
                r, g, b = FALLBACK_TILE_COLORS.get(tile_type, (40, 40, 40))
                sdl2.SDL_SetRenderDrawColor(self.renderer, r, g, b, 255)
                dst = sdl2.SDL_Rect(gx * s, gy * s, s, s)
                sdl2.SDL_RenderFillRect(self.renderer, dst)

        # Draw tanks as bright dots, color-coded by team
        for t in self.state.tanks:
            if t.is_dead:
                continue
            tx = t.get_var('TANKX') * s
            ty = t.get_var('TANKY') * s
            color = team_tint(t.team, False) if t.team > 0 else (200, 200, 200)
            sdl2.SDL_SetRenderDrawColor(self.renderer, *color, 255)
            dst = sdl2.SDL_Rect(tx, ty, s * 2, s * 2)
            sdl2.SDL_RenderFillRect(self.renderer, dst)

    def _draw_debug_panel(self):
        """Draw the debug information panel BELOW the battlefield.

        Layout: a horizontal strip of height ``PANEL_H`` along the
        bottom of the window. Each tank gets a column of width
        ``PANEL_W`` starting from the left; the minimap is pinned to
        the right edge of the strip. With more than two tanks the
        currently tracked tank gets the full readout column and every
        other tank collapses to one compact row inside a shared second
        column. Press TAB in-game to cycle the tracked tank.
        """
        y0 = self.battle_h
        sdl2.SDL_SetRenderDrawColor(self.renderer, 20, 20, 30, 255)
        dst = sdl2.SDL_Rect(0, y0, self.win_w, PANEL_H)
        sdl2.SDL_RenderFillRect(self.renderer, dst)

        compact_others = len(self.state.tanks) > 2
        compact_y = y0 + 8 + 14  # leaves room above for the column header
        compact_col_x = None

        col_index = 0
        for i, tank in enumerate(self.state.tanks):
            if compact_others and i != self.state.tracked_tank:
                # First compact tank reserves the next column slot.
                if compact_col_x is None:
                    compact_col_x = col_index * PANEL_W
                    col_index += 1
                    self._draw_text('OTHER TANKS', compact_col_x + 8,
                                    y0 + 8, (200, 200, 200))
                self._draw_tank_compact(tank, compact_col_x, compact_y)
                compact_y += 18
                continue

            x0 = col_index * PANEL_W
            col_index += 1
            y = y0 + 8

            # Highlight tracked tank's column.
            if i == self.state.tracked_tank:
                sdl2.SDL_SetRenderDrawColor(self.renderer, 40, 40, 60, 255)
                dst = sdl2.SDL_Rect(x0, y0, PANEL_W, PANEL_H)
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

            # Damage bars. A subsystem at 100 is "destroyed" — the
            # label and bar switch to red so a glance at the panel
            # tells you which parts of the chassis are gone without
            # reading the numbers.
            for label, var_name, bar_color in DAMAGE_VARS:
                val = tank.get_var(var_name)
                if val >= 100:
                    label_color = DESTROYED_LABEL_COLOR
                    fill_color = DESTROYED_BAR_COLOR
                else:
                    label_color = (180, 180, 180)
                    fill_color = bar_color
                self._draw_text(f'{label}:{val:3d}', x0 + 8, y, label_color)
                self._draw_bar(x0 + 70, y, 100, val, fill_color)
                y += 12

            # Shield status
            if tank.shield_up:
                self._draw_text('SHIELD UP', x0 + 180, y - 24, (0, 255, 255))

            # Special items
            specials = [SPECIAL_SHORT[si] for si in range(9)
                        if tank.special_items[si]]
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

        # Status line along the bottom of the strip: tick counter first,
        # then active-tank and team accounting. The tick counter is the
        # single most useful number when debugging a frozen battle.
        alive = self.state.alive_teams()
        self._draw_text(
            f'Tick: {self.state.tick_count}  '
            f'Active: {self.state.active_count}/{len(self.state.tanks)}  '
            f'Teams alive: {len(alive)}  Idle: {self.state.idle_counter}',
            8, self.win_h - 14, (150, 150, 150),
        )

        # Minimap pinned to the right edge of the bottom strip —
        # unless the 'C' toggle has swapped it for the live P-code
        # view of the tracked tank.
        if self.show_code and self.code_trace is not None:
            code_x = self.win_w - MINIMAP_SIZE - MINIMAP_MARGIN
            code_y = y0 + (PANEL_H - MINIMAP_SIZE) // 2
            self._draw_code_panel(code_x, code_y)
        else:
            mm_x = self.win_w - MINIMAP_SIZE - MINIMAP_MARGIN
            mm_y = y0 + (PANEL_H - MINIMAP_SIZE) // 2
            self._draw_minimap(mm_x, mm_y)

        # Code-view toggle button. Sits in the sliver of panel above
        # the minimap / code area so the same location serves both
        # modes and the button stays clickable with either view on
        # screen. Only drawn when the feature is enabled.
        self._draw_code_button(y0)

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
                r, g, b = FALLBACK_TILE_COLORS.get(tile_type, (40, 40, 40))
                sdl2.SDL_SetRenderDrawColor(self.renderer, r, g, b, 255)
                rect = sdl2.SDL_Rect(x0 + gx * cell, y0 + gy * cell, cell, cell)
                sdl2.SDL_RenderFillRect(self.renderer, rect)

        # Headquarters markers: each HQ tile gets a larger square in
        # the owning team's color so the minimap doubles as a "who
        # holds what" readout. Drawn before tank dots so a tank
        # sitting on top of its own HQ still highlights the tank.
        hq_size = cell + 2
        for (hy, hx), team in self.state.hq_owners.items():
            tint = team_tint(team, False) if team > 0 else (200, 200, 200)
            sdl2.SDL_SetRenderDrawColor(self.renderer, *tint, 255)
            hq_rect = sdl2.SDL_Rect(
                x0 + hx * cell - 1, y0 + hy * cell - 1, hq_size, hq_size,
            )
            sdl2.SDL_RenderFillRect(self.renderer, hq_rect)
            # Dark outline so a bright HQ dot doesn't bleed into
            # adjacent light terrain.
            sdl2.SDL_SetRenderDrawColor(self.renderer, 20, 20, 20, 255)
            sdl2.SDL_RenderDrawRect(self.renderer, hq_rect)

        # Tank dots — slightly larger than a cell so they're visible.
        dot = cell + 1
        for i, t in enumerate(self.state.tanks):
            if t.is_dead:
                continue
            tx = x0 + t.get_var('TANKX') * cell - 1
            ty = y0 + t.get_var('TANKY') * cell - 1
            tint = team_tint(t.team, False)
            sdl2.SDL_SetRenderDrawColor(self.renderer, *tint, 255)
            rect = sdl2.SDL_Rect(tx, ty, dot, dot)
            sdl2.SDL_RenderFillRect(self.renderer, rect)
            # Highlight the tracked tank with a white outline.
            if i == self.state.tracked_tank:
                sdl2.SDL_SetRenderDrawColor(self.renderer, 255, 255, 255, 255)
                ring = sdl2.SDL_Rect(tx - 1, ty - 1, dot + 2, dot + 2)
                sdl2.SDL_RenderDrawRect(self.renderer, ring)

    def _draw_code_button(self, panel_y):
        """Draw the code-view toggle button and record its hit region.

        Sits in the thin band of debug-panel space above the minimap
        region (between the panel top edge and where the minimap / code
        area starts). The button's foreground color flips when the
        view is active so the state is legible at a glance.
        """
        if self.code_trace is None:
            # Feature not available — make sure the hit region is
            # cleared so a stale rect from a previous toggle doesn't
            # keep consuming clicks.
            self._code_btn_rect = None
            return

        btn_w = 72
        btn_h = 18
        # Horizontally centered over the minimap column.
        btn_x = self.win_w - MINIMAP_SIZE - MINIMAP_MARGIN \
            + (MINIMAP_SIZE - btn_w) // 2
        # Pinned to the top of the panel strip with a small gap.
        btn_y = panel_y + 4

        # Two visual states: active (filled green) vs. inactive
        # (dark fill with green outline). This matches the usual
        # "toggle button" affordance.
        if self.show_code:
            bg = (60, 120, 60)
            fg = (240, 255, 240)
        else:
            bg = (30, 40, 30)
            fg = (180, 220, 180)

        sdl2.SDL_SetRenderDrawColor(self.renderer, *bg, 255)
        dst = sdl2.SDL_Rect(btn_x, btn_y, btn_w, btn_h)
        sdl2.SDL_RenderFillRect(self.renderer, dst)
        sdl2.SDL_SetRenderDrawColor(self.renderer, *fg, 255)
        sdl2.SDL_RenderDrawRect(self.renderer, dst)

        # Label: "CODE: ON" / "CODE: OFF". 8 px glyph, 7 px advance,
        # center within the button box.
        label = 'CODE: ON' if self.show_code else 'CODE: OFF'
        text_w = len(label) * 7
        text_x = btn_x + (btn_w - text_w) // 2
        text_y = btn_y + (btn_h - 8) // 2
        self._draw_text(label, text_x, text_y, fg)

        self._code_btn_rect = (btn_x, btn_y, btn_w, btn_h)

    def _draw_code_panel(self, x0, y0):
        """Draw a live P-code execution panel for the tracked tank.

        Replaces the minimap when the 'C' toggle is on. Shows the
        tank's name at the top and a bottom-anchored list of its most
        recent opcode dispatches (PC address + disassembled mnemonic).
        The newest line sits at the bottom so the eye can follow the
        trace without scanning back up.
        """
        tank = self.state.tanks[self.state.tracked_tank]
        lines = self.code_trace.get_lines(tank.name)

        # Border + background so the panel reads as a distinct region
        # even when no trace lines have arrived yet.
        sdl2.SDL_SetRenderDrawColor(self.renderer, 15, 15, 25, 255)
        bg = sdl2.SDL_Rect(x0 - 1, y0 - 1, MINIMAP_SIZE + 2, MINIMAP_SIZE + 2)
        sdl2.SDL_RenderFillRect(self.renderer, bg)
        sdl2.SDL_SetRenderDrawColor(self.renderer, 80, 80, 100, 255)
        sdl2.SDL_RenderDrawRect(self.renderer, bg)

        # Header: tank name and current PC.
        pc = tank.pc
        header = f'{tank.name}  PC=0x{pc:04x}'
        self._draw_text(header, x0 + 4, y0 + 2, (255, 220, 120))

        if not lines:
            self._draw_text('(no opcodes yet)', x0 + 4, y0 + 14,
                            (150, 150, 150))
            return

        # Each row is 10 px tall (8 px glyph + 2 px gap). Header eats
        # the top 12 px, so the body starts at y0 + 14 and fits
        # ``(MINIMAP_SIZE - 14) // 10`` rows.
        row_h = 10
        available = (MINIMAP_SIZE - 14) // row_h
        visible = lines[-available:]
        y = y0 + 14
        # Anchor the list so the newest entry stays at the bottom when
        # the buffer has filled up; while it's still filling, older
        # entries appear at the top (y is pre-advanced by empty rows).
        y += max(0, available - len(visible)) * row_h
        for tick, line_pc, text in visible:
            # Truncate long disassembly text so it doesn't bleed past
            # the panel's right edge. The panel is MINIMAP_SIZE wide
            # (192 px by default), 7 px per char, minus the PC prefix.
            max_text_chars = (MINIMAP_SIZE - 8) // 7 - 7
            if len(text) > max_text_chars:
                text = text[:max_text_chars - 1] + '…'
            self._draw_text(f'{line_pc:04x} {text}', x0 + 4, y,
                            (180, 220, 180))
            y += row_h

    def _draw_tank_compact(self, tank, x0, y):
        """One-row compact summary used when there are more than two tanks."""
        if tank.is_dead:
            color = COMPACT_DEAD_COLOR
            label = f'{tank.name} [t{tank.team}] DEAD'
        else:
            color = COMPACT_TEAM_COLORS.get(tank.team, COMPACT_OTHER_TEAM_COLOR)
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
        for entry in self.textures.values():
            sdl2.SDL_DestroyTexture(entry[0])
        for code, (tex, raw) in self.font_textures.items():
            sdl2.SDL_DestroyTexture(tex)
        sdl2.SDL_DestroyRenderer(self.renderer)
        sdl2.SDL_DestroyWindow(self.window)
        sdl2.SDL_Quit()
