# OMEGA Graphics System

## Overview

OMEGA implements a complete custom graphics engine for the Atari ST, supporting all three native screen resolutions. The rendering system handles tile-based sprite compositing, text rendering with multiple font styles, rectangle fills with XOR blending, screen clipping, double buffering, and a virtual coordinate system that abstracts away resolution differences.

## Atari ST Display Modes

The Atari ST supports three screen resolutions, all backed by a 32,000-byte framebuffer:

| Mode | Resolution | Colors | Bitplanes | Bytes/Line | Constant |
|------|-----------|--------|-----------|------------|----------|
| Low | 320×200 | 16 | 4 | 160 | `gResIsColor = true` |
| Medium | 640×200 | 4 | 2 | 160 | neither flag |
| High (Mono) | 640×400 | 2 | 1 | 80 | `gResIsMonochrome = true` |

`blt_get_plane_count()` returns 4, 2, or 1 accordingly. `blt_get_screen_height()` returns 400 for mono, 200 for color modes.

### Bitplane Layout

The Atari ST uses interleaved bitplanes in 16-pixel (1-word) chunks. For low-res (4 planes), each 16-pixel column is stored as 4 consecutive words (8 bytes). For medium-res (2 planes), it's 2 consecutive words (4 bytes). Mono uses 1 word per 16 pixels.

However, TLB tile data uses a **non-interleaved planar** layout: each bitplane is stored contiguously as `height × widthInBytes` bytes, with planes following one after another. The renderer converts from this format to the screen's interleaved layout during blitting.

## Color Palette

The default 16-color palette is stored at binary address `0x0352e0` in Atari ST 0x0RGB format (3 bits per channel, values 0–7):

| Index | ST Value | RGB | Color | Usage |
|-------|----------|-----|-------|-------|
| 0 | 0x777 | (255, 255, 255) | White | Background, UI panels |
| 1 | 0x131 | (36, 109, 36) | Dark green | Trees, foliage |
| 2 | 0x053 | (0, 182, 109) | Teal green | Water, UI accents |
| 3 | 0x361 | (109, 218, 36) | Bright green | Grass, tank sprites |
| 4 | 0x006 | (0, 0, 218) | Blue | Water, UI elements |
| 5 | 0x347 | (109, 145, 255) | Light blue | Sky, UI highlights |
| 6 | 0x700 | (255, 0, 0) | Red | Damage, warnings |
| 7 | 0x740 | (255, 145, 0) | Orange | Fire, UI accents |
| 8 | 0x761 | (255, 218, 36) | Yellow | Text highlights, status |
| 9 | 0x333 | (109, 109, 109) | Dark grey | Shadows, disabled UI |
| 10 | 0x555 | (182, 182, 182) | Light grey | UI borders, panel backgrounds |
| 11 | 0x321 | (109, 72, 36) | Dark brown | Buildings, terrain |
| 12 | 0x532 | (182, 109, 72) | Light brown | Roads, walls |
| 13 | 0x505 | (182, 0, 182) | Purple | Special effects |
| 14 | 0x643 | (218, 145, 109) | Tan/sand | Terrain, UI panels |
| 15 | 0x000 | (0, 0, 0) | Black | Text, outlines |

Some TLB files (SPLASH.TLB, CREDITS.TLB) contain version 10 palette entries that override the default palette with screen-specific colors. The palette is loaded from the first tile entry (index 0) of these files before rendering the remaining tiles.

## Double Buffering

OMEGA uses two 32,000-byte screen buffers (`gLogbase1` and `gLogbase2`) for flicker-free rendering:

- `blt_set_draw_target(bool)` — Selects which buffer is the active draw target by swapping the two pointers
- `blt_save_screen()` — Copies the active buffer to the inactive one (used before overlaying dialogs)
- `blt_restore_screen()` — Copies back to undo overlays
- `gScreenIndex` — Tracks which buffer is currently active

## Virtual Coordinate System

To support all three resolutions from a single set of layout constants, OMEGA uses a "virtual coordinate" encoding where screen positions are 4–5 digit integers with embedded zone codes:

| Range | Zone | Pixel Conversion |
|-------|------|------------------|
| 0–1000 | Raw pixel | `pixel = value` |
| 2001–3000 | Full-scale from top | `pixel = (value - 2000) × scale` |
| 4001–5000 | From bottom | `pixel = screenHeight + (value - 4000) × scale` |
| 6001–7000 | From center | `pixel = screenHeight/2 + (value - 6000) × scale` |
| 8001–9000 | Half-scale from top | `pixel = (value - 8000) × (scale/2)` |
| 10001–11000 | Half-scale from bottom | `pixel = screenHeight + (value - 10000) × (scale/2)` |
| 12001–13000 | Half-scale from center | `pixel = screenHeight/2 + (value - 12000) × (scale/2)` |

The `scale` factor is 8 for mono (640-wide), 4 for color (320-wide). Half-scale zones (8000+) use `scale/2`. The same encoding applies to both X and Y axes.

`Screen_scale_coordinates(y, x, &outY, &outX)` converts virtual coordinates to pixel coordinates. `Screen_pixel_to_logical(originY, originX, pixelY, pixelX, &outY, &outX)` converts back.

## Tile Library (TLB) System

### Group Management

Graphics assets are organized into numbered groups (up to 30), each loaded from a `.TLB` file. The group system (`group_*` functions) provides an LRU-cached loader:

- `group_reserve_group(filename, groupIndex)` — Allocates a slot or reuses an already-loaded one
- `group_load_file(diskType, pathname, groupIndex)` — High-level loader for raw files
- `group_alloc_chunked(size)` — Allocates memory in chunks of up to 32,766 bytes (68000 16-bit limit)
- `group_evict_unused_slot()` — Frees one unreferenced slot using randomized eviction (50% LRU vs. reverse-order scan)
- `group_get_data(groupNumber, groupOffset, &groupInfo)` — Returns pointer to element data within a loaded group

Each group has an offset table (`gGroupOffsetTable`) with entries for up to 97 elements. Each entry is a 4-byte offset from the group's base pointer to the element's header.

### TLB File Format

The TLB file header is 10 bytes:

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 4 | magic | `TLBR` (0x544C4252) |
| 0x04 | 4 | fileSize | Total file size in bytes (must match actual size) |
| 0x08 | 2 | entryCount | Number of entries. Bit 15 set = Huffman compressed. |

Following the header: `(entryCount + 1)` big-endian 32-bit offset values. Only the lower 16 bits of each offset are significant (upper word is ignored). These offsets are relative to the end of the offset table.

### TLB Element Header (8 bytes)

Each tile element begins with an 8-byte header:

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 2 | height | Height in pixels (signed short, big-endian) |
| 0x02 | 2 | yOffset | Y rendering offset (signed short). For version 9, high byte = sub-element count. |
| 0x04 | 2 | xOffset | X rendering offset (signed short) |
| 0x06 | 1 | widthInBytes | Width of pixel data in bytes (×8 for pixel width) |
| 0x07 | 1 | version | Rendering format version number |

The pixel data immediately follows the header. The `xOffset` and `yOffset` specify how the tile is positioned relative to the draw origin — tiles are drawn at `(drawX - xOffset, drawY - yOffset)`.

### Tile Rendering Versions

**Version 0, 1 — Direct Planar 4-bit**

Uncompressed pixel data with 4 bitplanes stored contiguously (non-interleaved). Each plane is `height × widthInBytes` bytes. Byte bit order: MSB = leftmost pixel. Color index = bit from each plane combined: `(plane3 << 3) | (plane2 << 2) | (plane1 << 1) | plane0`.

Data layout: `plane0_data[height * widthInBytes] + plane1_data[...] + plane2_data[...] + plane3_data[...]`

**Version 2, 3 — Masked Planar 5-bit**

Same as version 0/1 but with 5 planes. The first 4 planes are color data; the 5th plane is a transparency mask. When the low bit of the 5-bit value is set, the pixel is transparent (alpha = 0). The color index is the upper 4 bits.

**Version 5 — RLE Packed 4-bit**

RLE-compressed data that decompresses to nibble-packed pixels (2 pixels per byte: high nibble = left pixel, low nibble = right pixel). Decompressed size = `height × widthInBytes × 4`.

RLE encoding:
- Byte with bit 7 set: repeat next byte `(256 - byte) + 1` times
- Byte with bit 7 clear: copy next `byte + 1` literal bytes

Used for full-screen images (320×200) and large UI panels.

**Version 7 — RLE Per-Plane with Alpha**

Complex format for sprites with per-pixel transparency. Sub-header following the 8-byte element header: `imgOffset` (2 bytes, big-endian) + `planeSize` (2 bytes). The control stream is at offset 4, the plane image data starts at `4 + imgOffset`. The number of planes = `(totalDataSize - 4 - imgOffset) / planeSize`.

Each plane is decoded separately. The control stream uses opcodes:

| Opcode | Meaning |
|--------|---------|
| 0x00 | End of scanline — advance to next line |
| 0x01–0x3F | Zero-fill: output N zero bytes |
| 0x40–0x7F | Literal with mask: copy `N & 0x3F` bytes from plane data, with mask bytes from control stream |
| 0x80–0xBF | Repeat: output single plane byte `N & 0x3F` times (opaque) |
| 0xC0–0xFF | Literal opaque: copy `N & 0x3F` bytes from plane data (all opaque) |

Pixels where no plane data is written are transparent (alpha = 0). Pixels where any color bit is set are opaque.

**Version 9 — Multi-Element Composite**

Not a pixel tile — contains references to other tile entries in the same TLB file. The `yOffset` field's high byte encodes the number of sub-elements; the low byte is the actual Y offset. Each sub-element is 4 bytes: `subIndex` (1 byte), `yOffs` (1 byte), `xOffs` (2 bytes big-endian). The renderer recursively calls `processEntry` for each sub-element with adjusted coordinates.

**Version 10 — Color Palette**

Not a pixel tile — contains RGB palette data. Entries are 4 bytes each: `colorIndex` (1 byte), `R` (1 byte), `G` (1 byte), `B` (1 byte). Used by SPLASH.TLB and CREDITS.TLB as their first entry (index 0) to set custom screen palettes before rendering the remaining tiles.

### Rendering Pipeline

The standard rendering path for a tile:

1. `blt_render_tile(y, x, groupIdx, tileIdx)` — Entry point with virtual coordinates
2. `Screen_scale_coordinates(y, x, &py, &px)` — Convert to pixel coordinates
3. `blt_render_group_element(py, px, groupIdx, tileIdx)` — Look up group data
4. `group_get_data(groupIdx, tileIdx, &info)` — Get element header and data pointer
5. Format dispatch by version:
   - Version 9 → recursive sub-element rendering
   - Version 10 → palette loading (no rendering)
   - Others → `blt_render_by_format()` with screen clipping

### Screen Clipping

All rendering is clipped to a global clip region: `gScrClipRegionTop`, `gScrClipRegionBottom`, `gScrClipRegionLeft`, `gScrClipRegionRight`. Clipping operates at byte-boundary (8-pixel) granularity for performance.

## Rectangle Drawing

`blt_fill_rect(y1, x1, y2, x2, color)` fills a rectangle with a solid color or XOR pattern:

- Converts virtual coordinates to pixels
- Clips to the global clip region
- Calculates word-aligned bitmasks for left and right edges
- For each bitplane: checks the color bit to determine fill/erase, then calls the appropriate primitive (`blt_rect_erase`, `blt_rect_fill`, or `blt_rect_xor_and_mask`)
- Hides/shows mouse cursor around drawing

The `BLT_COLORS` enum encodes color indices (0–15) with an optional XOR flag in bit 7 (`BLT_COLORS_XOR`).

## Text Rendering

### Font System

The game font (OMEGA.FON) is a 128-character, 8×16 pixel monochrome bitmap. The renderer adapts to screen resolution:

| Resolution | Glyph Size | Method |
|-----------|-----------|--------|
| Mono (640×400) | 8×16 pixels | All 16 scanlines used, 1 bitplane |
| Medium (640×200) | 8×8 pixels | Every other scanline, 2 bitplanes |
| Low (320×200) | 8×8 pixels | Every other scanline, 4 bitplanes |

`blt_render_character(y, x, ch, color, disabled)` renders a single glyph. Characters 0–31 are mapped to special symbols. Disabled text uses a 0x5555 stipple pattern for a greyed-out appearance. Foreground/background colors are applied via precomputed mask tables.

### Font Configuration

The `FONT_CONFIG` enum selects predefined color/style combinations: `FONT_CONFIG_STANDARD_INVERTED` (black on white), `FONT_CONFIG_LT_GREY_INVERTED` (grey, for disabled menu items), `FONT_CONFIG_BLACK_INVERTED_DISABLED` (stippled).

### Formatted Text Output

`printf_to_scr(y, x, fontConfig, format, ...)` is the main text output function. The custom printf supports standard `%d`, `%s`, `%c` specifiers plus game-specific extensions: `%N` inserts N spaces for columnar alignment, `%(` / `%)` are padding directives.

## Mouse Cursor

The mouse cursor is software-rendered, requiring explicit hide/show calls around screen writes:

- `mouse_hide(y1, x1, y2, x2)` — Saves background and hides cursor if it overlaps the region
- `mouse_draw_cursor()` — Restores cursor
- `mouse_set_cursor_group(group, index)` — Changes cursor shape

All rendering functions bracket their screen writes with mouse hide/show calls.

## Screen Save/Restore

For modal dialogs and overlays:

- `blt_save_screen()` — Copies active 32KB buffer to inactive buffer
- `blt_restore_screen()` — Copies back, undoing any overlay
- Used by the file selector, confirmation dialogs, dropdown menus, and the about box

## Simulation Rendering

During combat simulations:

- `SIM_simulation_render_all()` — Full redraw of visible battlefield around the tracked cybertank
- `SIM_satellite_map_draw()` — Miniature overview of the entire 64×64 battlefield
- Status bars display fuel, armor, and damage per visible tank
- Cybertank Vision Indicator (CVI) shows weapon range and enemy positions using green, pink, and white
- Weapon fire and explosions are animated using TANKS.TLB sprite sequences (indices 24–43 for projectiles/lasers, index 44 for explosion)

## Game Disk TLB Inventory

| TLB File | Entries | Tile Sizes | Description |
|----------|---------|-----------|-------------|
| ALWAYS.TLB | 63 | 8×1 to 320×22 | Cursors, scrollbars, digits, status icons, menu bars, fuel gauges, borders |
| TERRAIN.TLB | 96 | 16×16 each | All battlefield terrain: ground, grass, trees, buildings, walls, water, rubble, roads, bridges, fences, HQs, craters |
| TANKS.TLB | 45 | 8×5 to 16×16 | Tank sprites (N/NE/E/SE/S/SW facing × 2 color variants), destroyed tanks, projectiles, lasers, plasma, explosion |
| OMEGA.TLB | 9 | 128×49 to 240×61 | OMEGA title letters and logo composed via version 9 multi-element |
| SPLASH.TLB | 79 | 8×1 to 320×200 | Palette (idx 0) + fullscreen title (idx 1) + 77 animation pieces |
| START.TLB | 4 | 88×46 to 320×200 | Login screen (idx 0) + 3 RLE-compressed button overlays |
| CREDITS.TLB | 1 | 320×200 | Credits screen (palette at idx 0) |
| PROMO.TLB | 2 | 128×29, 320×200 | Promotion/evaluation fullscreen + OSI badge |
| COMBAT.TLB | 3 | 32×13 to 144×168 | Combat simulation panel, status bar, direction indicator |
| SIMULAT.TLB | 1 | 304×148 | Simulation status panel |
| EDIT.TLB | 4 | 24×119 to 304×52 | AI editor scrollbar, toolbar, divider |
| DEBUG.TLB | 2 | 144×8, 168×167 | Debugger panel and status bar |
| POSIT.TLB | 13 | 8×1 to 152×167 | Positioning panel, minimap, 10 position digits |
| CHASSIS.TLB | 1 | 304×169 | Chassis Design Module panel |
| MAINSCR.TLB | 1 | 304×167 | Main ECM screen panel |
| TEAM.TLB | 1 | 296×153 | Team selection panel |
| TEREDIT.TLB | 7 | 16×1 to 120×94 | Terrain editor sidebar, palette bar, tile/block pickers, cursors |
| DUP.TLB | 1 | 304×173 | Data Duplication Module panel |
| IOBOX.TLB | 2 | 144×85, 248×85 | File selector dialog (save and open/load variants) |
