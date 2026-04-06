# OMEGA Graphics System

## Overview

OMEGA implements a complete custom graphics engine for the Atari ST, supporting all three native screen resolutions. The rendering system handles tile-based sprite compositing, text rendering with multiple font styles, rectangle fills with XOR blending, screen clipping, double buffering, and a virtual coordinate system that abstracts away resolution differences.

## Atari ST Display Modes

The Atari ST supports three screen resolutions, all backed by a 32,000-byte framebuffer at a hardware-determined base address:

| Mode | Resolution | Colors | Bitplanes | Bytes/Line | Constant |
|------|-----------|--------|-----------|------------|----------|
| Low | 320×200 | 16 | 4 | 160 | `gResIsColor = true` |
| Medium | 640×200 | 4 | 2 | 160 | neither flag |
| High (Mono) | 640×400 | 2 | 1 | 80 | `gResIsMonochrome = true` |

The function `blt_get_plane_count()` returns 4, 2, or 1 accordingly. `blt_get_screen_height()` returns 400 for mono, 200 for color modes.

### Bitplane Layout

The Atari ST uses interleaved bitplanes in 16-pixel (1-word) chunks. For low-res (4 planes), each 16-pixel column is stored as 4 consecutive words (8 bytes). For medium-res (2 planes), it's 2 consecutive words (4 bytes). Mono uses 1 word per 16 pixels.

The `blt_select_bitplane(plane)` function adjusts the write pointer to target a specific plane within the interleaved layout, used by the per-plane RLE alpha renderer.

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
| 1001–3000 | N/A | (unused) |
| 2001–3000 | Full-scale from top | `pixel = (value - 2000) × scale` |
| 4001–5000 | From bottom | `pixel = screenHeight + (value - 4000) × scale` |
| 6001–7000 | From center | `pixel = screenHeight/2 + (value - 6000) × scale` |
| 8001–9000 | Half-scale from top | `pixel = (value - 8000) × (scale/2)` |
| 10001–11000 | Half-scale from bottom | `pixel = screenHeight + (value - 10000) × (scale/2)` |
| 12001–13000 | Half-scale from center | `pixel = screenHeight/2 + (value - 12000) × (scale/2)` |

The `scale` factor is 8 for mono (640-wide), 4 for color (320-wide). Half-scale zones (8000+) use `scale/2`. The same encoding applies to both X and Y axes.

`Screen_scale_coordinates(y, x, &outY, &outX)` converts virtual coordinates to pixel coordinates. `Screen_pixel_to_logical(originY, originX, pixelY, pixelX, &outY, &outX)` converts back from pixel to virtual, relative to a given origin.

For example, `blt_render_tile(8004, 8008, group, tile)` renders a tile at half-scale virtual position (row 4, column 8), which translates to different pixel positions depending on resolution.

## Tile Library (TLB) System

### Group Management

Graphics assets are organized into numbered groups (up to 30), each loaded from a `.TLB` file. The group system (`group_*` functions) provides an LRU-cached loader:

- `group_reserve_group(filename, groupIndex)` — Allocates a slot, returns true if data needs loading
- `group_load_file(diskType, pathname, groupIndex)` — High-level loader for raw files
- `group_alloc_chunked(size)` — Allocates memory in chunks of up to 32,766 bytes (68000 16-bit limit)
- `group_evict_unused_slot()` — Frees one unreferenced slot using randomized eviction (50% LRU vs. reverse-order scan)
- `group_get_data(groupNumber, groupOffset, &groupInfo)` — Returns pointer to element data within a loaded group

Each group has an offset table (`gGroupOffsetTable`) with entries for up to 97 elements (`0x184 / 4 = 97`). Each entry is a 4-byte offset from the group's base pointer to the element's header.

### TLB Element Structure

Each element in a TLB group starts with an 8-byte header (`TLB_GROUP_INFO`):

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 2 | height | Height in pixels |
| 0x02 | 2 | width | Width in bytes (multiply by 8 for pixels) |
| 0x04 | 2 | xOffset | Horizontal rendering offset |
| 0x06 | 1 | format | Rendering format (see below) |
| 0x07 | 1 | (reserved) | |

The pixel data immediately follows the header.

### Rendering Formats (`TLB_BLOCK_FORMAT`)

The `blt_render_by_format` dispatcher examines the format byte and routes to the appropriate renderer:

| Format | Name | Description |
|--------|------|-------------|
| `TLB_FORMAT_PLANAR_4BIT` (0x00) | Direct 4-bit | Uncompressed planar pixel data, word-aligned. Each bitplane stored contiguously. |
| `TLB_FORMAT_FLAG_MULTIPLANE` (0x80) | Direct 4-bit variant | Byte-aligned variant of direct rendering. |
| `TLB_FORMAT_PLANAR_4BIT_MASK` (0x02) | 4-bit with mask | Direct pixel data with a transparency mask plane. Mask determines which pixels are opaque. |
| `TLB_FORMAT_RLE_PACKED` (0x04) | RLE compressed | Run-length encoded data decompressed to a temporary buffer before rendering. All planes interleaved. |
| `TLB_FORMAT_RLE_PLANAR_ALPHA` (0x07) | RLE alpha/mask | Per-plane RLE with alpha masking. Each bitplane is rendered separately via `blt_render_rle_alpha_plane`. Used for complex sprites with transparency. |
| `TLB_FORMAT_SPLIT_A` (0x0E) | Split A | Large element split into two halves: top portion rendered with mask format, bottom with direct. Height split at 36 pixels. |
| `TLB_FORMAT_SPLIT_B` (0x0F) | Split B | Alternative split: height split depends on plane count (42 for mono, 24 for 4-plane). |
| `TLB_FORMAT_COMPOSITE` (0x0D) | Composite | Multi-part element rendered via `blt_render_composite_element`. |
| `TLB_FORMAT_MULTI_ELEMENT_A` | Multi-sprite | Element composed of multiple sub-sprites, rendered via `blt_render_multi_sprite`. |

### Rendering Pipeline

The standard rendering path for a tile is:

1. `blt_render_tile(y, x, groupIdx, tileIdx)` — Entry point with virtual coordinates
2. `Screen_scale_coordinates(y, x, &py, &px)` — Convert to pixel coordinates
3. `blt_render_group_element(py, px, groupIdx, tileIdx)` — Look up group data
4. `group_get_data(groupIdx, tileIdx, &info)` — Get element header and data pointer
5. Format dispatch: composite → `blt_render_composite_element`, multi-sprite → `blt_render_multi_sprite`, standard → `blt_render_standard_element`
6. `blt_render_by_format(data, height, width, y, x, format)` — Clips to screen region and calls format-specific renderer

### Clipping

All rendering is clipped to a global clip region defined by `gScrClipRegionTop`, `gScrClipRegionBottom`, `gScrClipRegionLeft`, `gScrClipRegionRight`. The clipping is done at the byte boundary level (8-pixel granularity) for performance, with separate left/right/top clipping calculations.

## Rectangle Drawing

`blt_fill_rect(y1, x1, y2, x2, color)` fills a rectangle with a solid color or XOR pattern:

- Converts virtual coordinates to pixels
- Clips to the global clip region
- Calculates word-aligned bitmasks for left and right edges
- For each bitplane: checks the color bit to determine fill/erase, then calls the appropriate primitive:
  - `blt_rect_erase` — Clear to zero
  - `blt_rect_fill` — Fill with solid color
  - `blt_rect_xor_and_mask` — XOR mode (when bit 7 of `BLT_COLORS` is set)
- Hides/shows mouse cursor around drawing

The `BLT_COLORS` enum encodes color indices (0–15) with an optional XOR flag in bit 7 (`BLT_COLORS_XOR`). Common values include `BLT_COLORS_0_BLACK`, `BLT_COLORS_1_WHITE`, `BLT_COLORS_8_DK_GREY`, and `BLT_COLORS_XOR|BLT_COLORS_1_WHITE` for highlight bars.

## Text Rendering

### Font System

Text rendering uses a bitmap font system with three resolution-specific glyph sets:

| Resolution | Glyph Size | Rendering |
|-----------|-----------|-----------|
| Mono (640×400) | 8×16 pixels | 1 bitplane, 80 bytes/line stride |
| Medium (640×200) | 8×8 pixels | 2 bitplanes, every-other-byte addressing |
| Low (320×200) | 8×8 pixels | 4 bitplanes |

`blt_render_character(y, x, ch, color, disabled)` renders a single glyph:
- Characters 0–31 are mapped to special symbols if a custom font is loaded
- Foreground/background colors are applied via precomputed mask tables
- Byte-boundary alignment handles even/odd pixel column positioning
- Disabled text uses a 0x5555 stipple pattern for a greyed-out appearance

### Font Configuration

The `FONT_CONFIG` enum selects predefined color/style combinations:
- `FONT_CONFIG_STANDARD_INVERTED` — Standard black text on white background
- `FONT_CONFIG_LT_GREY_INVERTED` — Light grey text (used for disabled menu items)
- `FONT_CONFIG_BLACK_INVERTED_DISABLED` — Black with disabled stipple

### Formatted Text Output

`printf_to_scr(y, x, fontConfig, format, ...)` is the main text output function:
1. Selects the font configuration
2. Converts virtual coordinates to pixel position
3. Passes to the custom `printf_with_options` formatter

The custom printf supports standard `%d`, `%s`, `%c` specifiers plus game-specific extensions:
- `%N` — Insert N spaces (e.g., `%26` = 26 spaces, used for columnar alignment)
- `%(` / `%)` — Padding directives
- `%r` — Reset/special mode flag

### UI Text Elements

`dialog_draw_bordered_textbox(y, x, width, text)` renders a bordered text box with corner tile decorations, used for labels and title bars throughout the UI.

## Mouse Cursor

The mouse cursor is software-rendered, requiring explicit hide/show calls around any screen writes:

- `mouse_hide(y1, x1, y2, x2)` — Saves background and hides cursor if it overlaps the given region. Passing `(-1, -1, -1, -1)` always hides.
- `mouse_draw_cursor()` — Restores cursor image
- `mouse_restore_background()` — Restores the background pixels under the cursor
- `mouse_image_restore(ptr)` — Low-level background restore
- `mouse_set_cursor_group(group, index)` — Changes cursor appearance (arrow, hand, hourglass, etc.)

All rendering functions that modify the screen (`blt_fill_rect`, `blt_render_by_format`, `blt_render_character`, etc.) bracket their writes with mouse hide/show calls.

## Screen Save/Restore

For modal dialogs and overlays, the engine saves and restores the full 32,000-byte screen buffer:

- `blt_save_screen()` — Copies active buffer to inactive buffer
- `blt_restore_screen()` — Copies back, undoing any overlay drawing
- `blt_set_draw_target(bool)` — Swaps which buffer is active for drawing

This is used by the file selector, confirmation dialogs, about box, and dropdown menus to preserve the background and restore it cleanly when dismissed.

## Satellite View

The satellite view renders a miniature overhead map of the entire 64×64 battlefield:

- `SIM_satellite_map_draw()` — Renders the full battlefield as a scaled-down overview
- Each terrain tile is represented by a single colored pixel or small block
- Tank positions are shown as colored dots
- Headquarters are marked distinctly

The satellite view can be toggled during simulations and is also used in the battlefield design module.

## Simulation Rendering

During combat simulations, the renderer maintains a scrolling viewport centered on the tracked cybertank:

- `SIM_simulation_render_all()` — Full redraw of the visible battlefield area
- `SIM_tank_select_tracked(tankIndex, redraw)` — Changes which tank the camera follows
- Status bars display fuel, armor, and damage indicators per visible tank
- The Cybertank Vision Indicator (CVI) uses green, pink, and white to show weapon range and enemy positions
- Weapon fire and explosions are animated using TLB sprite sequences

## Group Indices (`TLB_GROUPIDX`)

Named group indices identify which TLB file provides graphics for each part of the game:

| Index | Name | Contents |
|-------|------|----------|
| 0 | `GROUPIDX_ALWAYS_or_OMEGA_or_STARTUP_TLB` | Always-loaded UI elements: cursor shapes, scroll arrows, borders, font decorations |
| 1 | `GROUPIDX_IOBOX_TLB` | File selector dialog graphics |
| 2 | `GROUPIDX_START_or_DEBUG_TLB` | Startup screen, debugger UI, toolbar backgrounds |
| (others) | Various | Battlefield terrain tiles, cybertank sprites, explosion animations, menu bar art |

Multiple groups can be loaded simultaneously. The group cache manager handles memory pressure by evicting unused groups when new ones need loading.
