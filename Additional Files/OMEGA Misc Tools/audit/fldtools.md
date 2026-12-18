# Audit: `OMEGA Misc Tools/fldtools`

Third-party 1990s community C tools for OMEGA's `.TLB`, `.FLD` and `.FON` files,
audited against `recon/omega/*.c`/`*.h` (the reconstruction that rebuilds the
original binary byte-for-byte) and against the real data files.

Method: every tool's parsing logic was reimplemented in Python in a scratchpad
and run on the real files; nothing here was compiled. Scratch scripts live in
`/private/tmp/claude-501/s/484275606249/scratchpad/` (`tlb.py`,
`readtlb_sim.py`, `readterr_sim.py`, `fldbmp_sim.py`) and are not part of the
repository. `Scripts/*.py` was used only as a cross-check; `recon/omega` decided
every disagreement.

## Summary

**These tools were written against the MS-DOS release, and that single fact
explains almost everything.** `fldtools/terrain.tlb` is **byte-identical** to
`Other Files/omega.zip`'s `Terrain.tlb` (md5 `b78c3d50846b2afb96f2129d329492c0`)
and `fldtools/omega.fon` is **byte-identical** to its `Omega.fon` (md5
`0351de69816b48a2e6b6f0c65954c5e9`). `terrain.hex` reconstructs that same
`Terrain.tlb` byte-for-byte with no gaps. The DOS `.TLB` is the 68000 `.TLB`
with every multi-byte integer byte-swapped and **identical pixel bodies**, so
the tools read the layout correctly but with the wrong byte order for every
file on every disc in this repository.

Where the tools do decode, they are startlingly accurate:

* `fld2bmp.c`/`fld3bmp.c`/`fld4bmp.c`'s `Object_Types[]` is **element-for-element
  identical to `recon/omega/operand.c`'s `terrtyp[]`** — all 96 entries, seven
  classes.
* `readterr.c`'s pixel decoder reproduces **all 24 576 pixels** of all 96 ST
  terrain tiles exactly.
* `readterr.c` → `terrain.dat` → `fld3bmp.c` reproduces the reconstruction's
  own battlefield rendering **pixel-for-pixel, 1024×1024, on five real fields**.
* `fld3bmp.c`/`fld4bmp.c`'s 16-colour palette is correct in the **14 slots that
  TERRAIN.TLB actually uses** and wrong only in indices 10 and 14 — which are
  the only two indices no terrain tile contains.
* `banfld.c`'s 12→8 row extraction reproduces the Amiga's 8-row `OMEGA.FON`
  **exactly, for all 128 glyphs**.

Where they fail, they fail hard: `readtlb.c` can correctly decode **96 of the
343 tiles** in the DOS release (all of them TERRAIN.TLB's), and **none at all**
on any ST, Amiga or Macintosh file.

### Claim counts

One row of the tables below is one claim. Rows 3.1-3.3 are shared by all three
`fld*bmp` generations and are counted for each; `readterr.c` shares
`readtlb.c`'s whole header parse (row 2.1) and those are counted once, under
`readtlb.c`.

| tool | AGREES | DIFFERS | mixed | UNVERIFIABLE | rows |
|---|---|---|---|---|---|
| `readtlb.c` | 5 | 10 | — | 1 | 1.1-1.16 |
| `readterr.c` (beyond the shared header parse) | 4 | 1 | — | 0 | 2.2-2.4, 2.7, 2.8 |
| `terrain.tlb` / `terrain.hex` / `terrain.dat` | 2 | — | — | 0 | 2.5, 2.6 |
| `fld2bmp.c` | 3 | 3 | — | 0 | 3.1-3.6 |
| `fld3bmp.c` | 5 | 1 | — | 0 | 3.1-3.3, 3.7-3.9 |
| `fld4bmp.c` | 6 | 3 | — | 0 | 3.1-3.3, 3.9-3.14 |
| `banfld.c` | 6 | 1 | 1 | 0 | 4.1-4.8 |
| `mkfld.c` | 2 | 2 | — | 0 | 4.1, 4.9-4.11 |
| `defs.h` | 2 | — | 1 | 0 | 4.12-4.14 |
| cross-release (§5) | 4 | 3 | — | 0 | 5.1-5.7 |

### The shipped data files are **not** empty

The brief said `ofon.txt`, `omega.fon` and `terrain.dat` were empty. **They are
not.** Confirmed sizes and content:

| file | bytes | content |
|---|---|---|
| `fldtools/ofon.txt` | 128 | the bytes `0x20`..`0x9F`, one per font slot (97 distinct values) |
| `fldtools/omega.fon` | 1536 | 128 glyphs × 12 rows; 1086 non-zero bytes; byte-identical to the MS-DOS `Omega.fon` |
| `fldtools/terrain.dat` | 12288 | 96 tiles × 128 bytes of 4bpp pixels; 6140 non-zero bytes; byte-identical to `readterr.c`'s output |
| `fldtools/terrain.hex` | 48058 | 916 lines; an annotated hex dump that reconstructs `terrain.tlb` exactly |
| `fldtools/terrain.tlb` | 13454 | the MS-DOS release's `Terrain.tlb`, verbatim |

### Origin's library traps

None of the eight tools calls `rand`, `memchr`, `memset` or `stricmp` in a way
the traps touch. `mkfld.c:37`'s `rand()%83` is the host libc's `rand()` in a
standalone DOS program, not Origin's `rand(n)`; `grep` finds no `memchr`,
`memset` or `stricmp` anywhere in `fldtools/`. No verdict below depends on them.

---

## 1. `readtlb.c` — the `.TLB` layout

Truth: `recon/omega/tile.h:7-19` (`TLBHDR`, `TILEHDR`),
`recon/omega/tlbread.c:62-89` (the reader),
`recon/omega/tlib.c:104-114` (`Tlocate`: an 8-byte tile header),
`recon/omega/trender.c:108,145,151` and `recon/omega/tplane.c:66-103` (the body).

| # | claim (`readtlb.c`) | verdict | evidence — tool / truth / real-file test |
|---|---|---|---|
| 1.1 | File starts with the ASCII magic `TLBR` | **AGREES** | `readtlb.c:186` / `tile.h:8` + `tlbread.c:63` (`tl_magic != 0x544c4252L`) / all 19 ST, 19 Amiga, 19 Mac and 19 DOS libraries begin `54 4c 42 52` |
| 1.2 | A 4-byte "length of file" follows the magic, and it equals the real file size | **AGREES** | `readtlb.c:196-198` / `tile.h:9` `LONG tl_size` + `tlbread.c:62` / verified: ST `TERRAIN.TLB` header says 13454, file is 13454; same for all 19 ST libraries and `CREDITS.TLB`'s 11564 |
| 1.3 | …read in **host (little-endian) order** | **DIFFERS** | `readtlb.c:196` casts `rdbuf` to `ULONG*` with no swap / `tlbread.c:62` `Fread`s the struct on a 68000, i.e. big-endian / **real-file test:** on ST `TERRAIN.TLB` the tool reads the length as **2 385 772 544** instead of 13454 |
| 1.4 | The bitmap count is a **4-byte** field at offset 8 | **DIFFERS** | `readtlb.c:204-206` / `tile.h:10` `WORD tl_count` — a **2-byte** field, immediately followed by the offset table; the header is **ten** bytes, not twelve (`tlbread.c:62` `sizeof(TLBHDR)`, and its note at `tlbread.c:11-14`) / **real-file test:** on the DOS file the extra two bytes are offset[0] = 0, so the 32-bit read happens to yield 96; on ST `TERRAIN.TLB` it yields **24576** instead of 96 |
| 1.5 | A negative count is not handled | **DIFFERS** | `readtlb.c:204-212` has no sign test; `bmcnt` is `ULONG` / `tile.h:10` "negative for a Huffman library" + `tlbread.c:67-72` (real count follows as a word, `Thuffrd` reads the body) / no shipped library on any of the four releases has a negative count, so this never fires in practice |
| 1.6 | The offset table starts at byte 12 and has `count` entries | **DIFFERS** | `readtlb.c:208-212` reads from byte 12 / `tlbread.c:74-75`: the table starts at byte **10** and has **count + 1** longs / **real-file test:** the skew is self-cancelling. Reading 4 bytes at `0x0C + 4i` and taking bytes 2-3 as a little-endian word yields exactly `offset[i+1]`, because the low word of a little-endian long at `0x0E + 4i` *is* `offset[i+1]`. `terrain.hex:7` shows the author's model explicitly ("End of bitmap (minus start offset)" at `000000C`), with the two leftover bytes parked at `000018C`. On every DOS library the resulting lengths are right |
| 1.7 | Offsets are measured from the end of the table and the last one is the end of the body | **AGREES** | `readtlb.c:213` `off = fsize - lens[bmcnt-1]` / `tlbread.c:11-15` "n + 1 longs of offsets measured from the end of that table, the last being the end of the file" / **real-file test:** DOS `Terrain.tlb` → `off = 13454 − 13056 = 398` = `10 + 97×4`, the true body start |
| 1.8 | Only the **low 16 bits** of each offset are kept | **DIFFERS** | `readtlb.c:211` `lens[i]=rdbuf[2]+(rdbuf[3]<<8)` / `tlbread.c:74-75` reads full longs / harmless on shipped data — the largest library is `OMEGA.TLB` at 29 034 bytes — but any library over 64 KiB would be misparsed |
| 1.9 | A tile begins with a 16-bit **width** then a 16-bit **height** | **DIFFERS** | `readtlb.c:222-223` / `tile.h:13-19`: the first word is `th_rows` (**height in pixels**), the second `th_y` (**hot-spot y**), the third `th_x`, then `BYTE th_width` (**bytes per row**) and `BYTE th_type`. So the tool's "width" is the real height and its "height" is the real hot spot; the real width and the type are never read at all / **real-file test:** on `TERRAIN.TLB` every tile is `rows=16, y=16, x=0, w=2, type=1`, so the two wrong fields both read 16 and the result is right **by coincidence**. On DOS `Tanks.tlb` tile 1 (`rows=14, y=15`) the tool reads width 14 / height 15; on `Omega.tlb` tile 0 (`rows=49, y=23`) it reads 49×23 for a 128×49 tile |
| 1.10 | The pixel body starts 8 bytes into the tile | **AGREES** | `readtlb.c:237` (`rdbuf[8+…]`) / `tlib.c:112-113` `memmove_src2dest(p, hdr, 8); return (p + 8)` |
| 1.11 | The body is **plane-sequential**: four planes, each `height × 2` bytes, plane 0 = bit 0 of the colour, bit 7 = leftmost pixel | **AGREES** | `readtlb.c:237-254` / `trender.c:108` `size = rows * width` is the per-plane stride and `tplane.c:71-72` advances `data += rowsz` once per plane; `Scripts/Map_reader.py:96-111` agrees (`planeOffset = widthInBytes * height`) / **real-file test:** the decode of all 96 DOS terrain tiles matches the reconstruction's decode of ST `TERRAIN.TLB` in **0 of 24 576 pixels wrong** |
| 1.12 | …but the row stride is hard-coded to **2 bytes** and the plane count to **4** | **DIFFERS** | `readtlb.c:237-240` (`8+height*2*p + j*2`) / `trender.c:76` takes `numplan()` or one plane for `TY_MONO`, and the stride is `th_width`, which is 1..40 across the shipped libraries / **real-file test:** `START.TLB` tile 0 is `rows=200, w=40`; `Omega.tlb` tiles are `w=16..26`; the Macintosh terrain is `w=3`, one plane |
| 1.13 | Every tile is uncompressed | **DIFFERS** | `readtlb.c:235-255` has no type dispatch / `tile.h:28-40` and `trender.c:78-144`: `TY_MASK`/`TY_MASKB` (2/3) put a **mask plane first**, `TY_RLE` (5) is run-length, `TY_PACKED` (7) has a two-word header then `rleplot` per plane, 14/15 split the body, `0x0A` is a palette record, `0x80` means one plane / **real-file test:** the DOS release holds 343 tiles of types {0:27, 1:147, 2:33, 3:75, 5:42, 7:8, 9:8, 10:3}. On `Tanks.tlb` tile 0 (type 2) the tool gets **222 of 256 pixels wrong** — it reads the mask plane as colour bit 0, never reads colour plane 3, and ignores the last 32 of the 160 body bytes. Truth row 8 is `9 8 8 9 9 9 9 9 9 9 9 9 9 9 8 0`; the tool produces `2 0 0 2 2 2 2 2 2 2 2 2 2 2 0 0` |
| 1.14 | A `.TLB` carries no palette, so the tool supplies its own 16 colours | **DIFFERS** (the file *can* carry one) | `readtlb.c:155-165` / `tile.h` has no palette, but tile 0 of `ALWAYS.TLB` and `CREDITS.TLB` is type `0x0A`, 64 bytes of `index,R,G,B` records (`Scripts/Map_reader.py:242-246`) — the game's real palette. Decoded from ST `ALWAYS.TLB`: `000000 FFFFFF AA0000 FF5555 FFFF55 55FF55 5555FF 0000AA 555555 AAAAAA FF55FF AA8800 00AA00 00AAAA AA00AA 55FFFF`, exactly `recon/omega/colours.h:10-25`. `readtlb.c`'s palette (black, green, green, red, dark green, green, yellow, white, …) bears no relation to it. The tool does skip the palette record safely, because its bogus width×height is 0 (`readtlb.c:229`) |
| 1.15 | `swap32`/`swap16` would fix the byte order | **UNVERIFIABLE** (dead code) | `readtlb.c:119-138` defines both; `grep` finds **no call site** in any of the eight `.c` files. The author anticipated byte order and never needed it on DOS data |
| 1.16 | `bmwidth`, the 4bpp BMP row stride | **DIFFERS** (secondary) | `readtlb.c:224` `(((width/2)&0xFFFC)+(((width/2)&3)?4:0))*2` / correct for 16 and 200, but it truncates for odd widths whose half is a multiple of 4: width 49 → 48, one pixel column short of the image. Moot anyway, since the field it is applied to is not the width |

**Net on real data:** `readtlb.c` decodes correctly exactly the tiles where
`th_rows == th_y`, `th_width == 2` and the type is 0 or 1. Across the whole
MS-DOS release that is **96 of 343 tiles — `Terrain.tlb`'s, and nothing else**
(every other library scores 0). On the ST, Amiga and Macintosh it reads a
nonsense file length and count and the `fseek` lands past end-of-file, so it
decodes nothing at all.

## 2. `readterr.c`, `terrain.tlb`, `terrain.hex`, `terrain.dat`

| # | claim | verdict | evidence — tool / truth / real-file test |
|---|---|---|---|
| 2.1 | The header/offset parse (claims 1.1-1.8 above) | **as §1** | `readterr.c:160-195` is `readtlb.c:181-216` verbatim, including the 12-byte header, the 16-bit offsets and the dead `swap32`/`swap16` at `readterr.c:119-138` |
| 2.2 | A terrain tile is 16×16 pixels in 4 planes, 136 bytes (8 header + 128 body) | **AGREES** | `readterr.c:204-214` / `tile.h:13-19` + `trender.c:108` / **real-file test:** all 96 tiles of ST, Amiga and DOS `TERRAIN.TLB` are exactly `rows=16, y=16, x=0, w=2, type=1`, 136 bytes, offsets stepping 0x88 |
| 2.3 | The pixel decoder (plane-sequential, plane 0 = LSB, bit 7 leftmost) | **AGREES** | `readterr.c:211-228` / `tplane.c:66-83`, `trender.c:108`, `Scripts/Map_reader.py:96-111` / **real-file test:** 0 mismatches in 24 576 pixels against the reconstruction's decode of ST `TERRAIN.TLB` |
| 2.4 | `terrain.dat` is 96 × 128 bytes, 4bpp, 2 pixels per byte, **rows bottom-up** | **AGREES** | `readterr.c:219-231` writes row `j` at buffer offset `(height-j-1)*bmwidth` / consistent with `fld3bmp.c:187`'s `128*code + j*8` / **real-file test:** my reimplementation of `readterr.c` run on `terrain.tlb` produces output **byte-identical** to the shipped `terrain.dat` (12 288 bytes). So `terrain.dat` is exactly this program's output, and the reimplementation is faithful |
| 2.5 | `terrain.tlb` is OMEGA's terrain library | **AGREES, and identified** | `readterr.c:152` opens it by name / **real-file test:** md5 `b78c3d50846b2afb96f2129d329492c0` = `Other Files/omega.zip`'s `Terrain.tlb`, the **MS-DOS release**. Against ST `TERRAIN.TLB` it differs in **766 of 13 454 bytes**: 382 in the 398-byte header and offset table, and 384 = 96 × 4 in the tile headers (`th_rows` and `th_y` byte-swapped; `th_x` is 0 either way and `th_width`/`th_type` are bytes). **All 96 × 128 = 12 288 pixel-body bytes are byte-identical.** The offset table decoded little-endian equals the ST's decoded big-endian, entry for entry (0, 136, 272, 408, …) |
| 2.6 | `terrain.hex` documents that file | **AGREES** | **real-file test:** parsing all 842 data lines (allowing the continuation lines that carry no offset) covers bytes `0x0000000`..`0x000348D` with **no gaps and no conflicts** and reconstructs `terrain.tlb` **byte-for-byte**. Its only non-data line is the word "Bitmaps". Its four annotations (`terrain.hex:2-7`) record the author's header model, including the 12-byte header of claim 1.4. It does **not** match any file under `Disk Images/`: the closest, ST/Amiga `TERRAIN.TLB`, differs in the 766 endianness bytes above |
| 2.7 | A "terrain table" is a tile library (there is no separate terrain-code table in the data) | **AGREES** | `readterr.c:1-5` / correct: the per-code movement classes live in the **binary**, as `recon/omega/operand.c:253-278` `terrtyp[]` at 0x32f1e, not in any file. The tools carry their own copy — see §3.1 |
| 2.8 | Hot spots `th_y`/`th_x` are ignored | **DIFFERS** (benign) | `readterr.c:204-206` never reads bytes 4-5, and reads bytes 2-3 as the height / `tile.h:15-16`, and `Scripts/Map_reader.py:78,95` subtracts them when compositing. Harmless for a standalone tile dump; it is only because `th_y == th_rows == 16` here that the misread height is right |

## 3. The three `fld*bmp.c` generations

What changed, in order:

* **`fld2bmp.c`** — a 256×256 **class map**: one colour per square taken from
  `Object_Types[]`, scaled 4×4. Needs no tile data. Its own 7-entry legend
  palette. Renders the field **upside down**.
* **`fld3bmp.c`** — a 1024×1024 **true map**: real tile pixels out of
  `terrain.dat`, the game's own 16-colour palette, correct orientation.
  `Object_Types[]` survives at `fld3bmp.c:119-122` as **dead code**.
* **`fld4bmp.c`** — `fld3bmp` plus a 1280-wide canvas with a 256-pixel text
  strip on the right, rendering a text file in the DOS `OMEGA.FON`.
  `Object_Types[]` is dead here too (`fld4bmp.c:121-124`).

Truth: `recon/omega/rdfld.c:15-19` (a single 4096-byte `Fread`),
`recon/omega/commons.h:80-83,225` (`fldmap[64][64]`, `FM_TANK` 0x80,
`FM_CODE` 0x7f), `recon/omega/drwfld.c:99-100` (`Tdraw(…, c & FM_CODE)`),
`recon/omega/operand.c:253-278` (`terrtyp[]`).

| # | claim | verdict | evidence — tool / truth / real-file test |
|---|---|---|---|
| 3.1 | `Object_Types[]`: 96 terrain codes → 7 classes | **AGREES — exactly** | `fld2bmp.c:120-123`, `fld3bmp.c:119-122`, `fld4bmp.c:121-124` (all three tables identical) / `recon/omega/operand.c:253-278` `terrtyp[]` / **element-for-element identical, all 96 entries.** This is a table that lives only inside the binary at 0x32f1e; the community had it right, including every singleton (code 10, 14, 17, 20 and 53 as road inside a run of ground; 44-52 water; 69 road; 79 road) |
| 3.2 | A `.FLD` is exactly 4096 bytes, a 64×64 byte grid, row-major | **AGREES** | `defs.h:49-50,66`, `fld2bmp.c:160-165`, `fld3bmp.c:165-170`, `fld4bmp.c:210-215` / `rdfld.c:18` `Fread(fh, fldmap, sizeof(fldmap))` with `fldmap[64][64]` (`commons.h:225`), and the field is rejected unless the full 4096 arrive / **real-file test:** all 24 shipped fields (ST, Amiga, Mac, DOS) and all 12 community fields are exactly 4096 bytes, and `f[row][col]` matches `Scripts/Map_reader.py:309`'s `themap[x + y*64]` |
| 3.3 | A square's byte is a tile index straight into the terrain library | **DIFFERS** (bit 7) | `fld2bmp.c:184` `Object_Types[f[n][i]]` and `fld3bmp.c:187` / `fld4bmp.c:234` `128*f[n][i]` — all unmasked / `commons.h:82-83` + `drwfld.c:100` `c & FM_CODE`; bit 7 is `FM_TANK` (`fldclr.c:8-12,54-55` clears it on load; `tepalet.c:15-20` reuses it as the editor's block mark) / **real-file test:** no real field has bit 7 set — 0 of 4096 bytes in each of the 36 fields checked, and no code ≥ 96 either — so the omission never bites on a saved field. It would corrupt any dump of a live map (tanks placed) or an editor block selection: `fld2bmp` would index `Object_Types[128..255]` out of bounds, and `fld3bmp` would `fseek` past `terrain.dat`'s 12 288 bytes and silently reuse the previous tile's bytes |
| 3.4 | `fld2bmp`: the class colour fills a 4×4 pixel block per square, 256×256 | **AGREES** | `fld2bmp.c:132-133,182-189` / 64 × 4 = 256; BMP stride 128 bytes = 256 px at 4bpp; `bfSize 0x8076` = 14 + 40 + 64 + 32768 ✓, `bfOffBits 0x76` ✓ |
| 3.5 | `fld2bmp`: field row 0 is the top of the picture | **DIFFERS** | `fld2bmp.c:180` writes `n = 0..63` into a bottom-up BMP (`biHeight` positive, `fld2bmp.c:133`) / `drwfld.c:94` walks rows top-down from `vwtop()` / **real-file test:** on `Cave.fld`, field row 1 (`6 0 0 0 0 0 6 6 6 6 6 6`) comes out at BMP scanline 4, i.e. four scanlines from the **bottom**. The picture is vertically mirrored. `fld3bmp.c:181` (`n = 63 … 0`) fixes it |
| 3.6 | `fld2bmp`'s palette is the game's | **DIFFERS** (by design) | `fld2bmp.c:134-144`: white/green/blue/red/green/magenta/yellow for classes 0-6 / nothing like `colours.h:10-25`. It is a legend, not a reproduction, and reasonable as one — except that class 0 (`TT_ROAD`, open road) is painted white |
| 3.7 | `fld3bmp`: each square is a 16×16 tile, `terrain.dat` is 128 bytes/tile, 8 bytes/row | **AGREES** | `fld3bmp.c:187-188` / `tile.h:13-19` + `trender.c:108`, via `readterr.c:231`'s output format |
| 3.8 | `fld3bmp`: 1024×1024, correct orientation | **AGREES** | `fld3bmp.c:131-132,181-192`; `bfSize 0x80076` = 14+40+64+524288 ✓ / **real-file test:** `fld3bmp`'s output agrees with a truth renderer (recon tile decode of ST `TERRAIN.TLB`, cell masked with `FM_CODE`, bottom-up) in **0 of 1024 scanlines differing** on `AUSTIN.FLD`, `HOUSTON.FLD`, `NUORLINS.FLD`, `TGST.FLD` and `Cave.fld` — 524 288 bytes each, exact. The double row reversal (`terrain.dat` stores tiles bottom-up, the BMP is bottom-up) cancels correctly |
| 3.9 | `fld3bmp`/`fld4bmp`'s 16-colour palette is OMEGA's | **AGREES** (14/16, and the 2 misses are unobservable) | `fld3bmp.c:133-148` = `fld4bmp.c:146-161` / the real palette from `ALWAYS.TLB` tile 0 and `colours.h:10-25` / per-index: 0 black ✓, 1 white ✓, 2 dark red ✓, 3 light red ✓, 4 yellow ✓, 5 light green ✓, 6 light blue ✓, 7 dark blue ✓, 8 dark grey ✓, 9 grey ✓, **10 green vs magenta ✗**, 11 brown vs gold ≈, 12 green ✓, 13 spring-green vs teal ≈, **14 cyan vs purple ✗**, 15 cyan ✓. **Real-file test:** counting every pixel of all 96 ST terrain tiles, indices **10 and 14 are the only two that never occur** (0 of 24 576 pixels). The two errors are exactly the two colours a battlefield cannot show — the author could not have seen them, and `fld3bmp`'s output is colour-correct for every pixel a `.FLD` can produce. Index 14 is simply given index 15's value, which is what one writes when a slot was never observed |
| 3.10 | `fld4bmp`: the text strip is 32 characters of the 12-row Omega font, black on white | **AGREES** | `fld4bmp.c:127-132,239-251`; `(1280-1024)/8 = 32` chars × 4 bytes = 128 bytes = `linebuf[512..639]` (pre-filled to white at `fld4bmp.c:230-231`), ink/paper inverted at `fld4bmp.c:248-249` / `FONTSIZE 12` matches the DOS `Omega.fon` exactly (1536 / 128 = 12) |
| 3.11 | `fld4bmp`'s `fontspec[]` maps a character to its glyph slot | **AGREES for every printable character** | `fld4bmp.c:126` — 128 entries: `0x20`..`0x7E` at slots 0..94, then `0xFB`, `0xB1`, `'A'`..`'U'`, ten `'-'` / `recon/omega/ldfont.c:4-9`: "the 96 printable ones the character plotter reaches with `(c & 0x7f) - 32`, and a further 32 that only exist if the file carried them", i.e. slot `i` = char `i+0x20` for `i < 96` and char `i-0x60` above / slots 0-94 are **right**; slot 95 should be `0x7F` (it has `0xFB`) and slots 96-127 should be the control characters `0x00`..`0x1F` (they hold filler that is unreachable, since `'A'`..`'U'` already match at slots 33-53). Nothing printable is affected |
| 3.12 | `TEXTLINES = PICHEIGHT/FONTSIZE` indexes `textbuf` safely | **DIFFERS** | `fld4bmp.c:131,140,237`: `TEXTLINES` is `1024/12 = 85`, but `textline = (n*16+15-j)/12` reaches `1023/12 = 85` for the topmost four scanlines → `textbuf[85]` with valid indices 0..84, a read one row past the array |
| 3.13 | The tab expansion in `fld4bmp` stays inside a line | **DIFFERS** | `fld4bmp.c:190-191`: `strcpy` writes 8 characters at offset 0, then `strncpy(&textbuf[i][8], &inbuf[1], TEXTLINEWIDTH-7)` can write 25 bytes at offsets 8..32 of a 32-byte row — one byte into `textbuf[i+1]`. Should be `TEXTLINEWIDTH-8` |
| 3.14 | `fld4bmp` degrades safely on a character it has no glyph for | **AGREES** | `fld4bmp.c:243-245` uses `&` rather than `&&`, but both operands are 0/1 and `fontspec[128]` is the literal's own NUL, so the search ends at `l = 129`, the `l < sizeof(fontspec)` guard rejects it, and the cell keeps the 0x11 white pre-fill. The over-long `fontbuf[129*12]` (`fld4bmp.c:139`, only 1536 of 1548 bytes ever filled by `fld4bmp.c:209`) is therefore never read |

## 4. `banfld.c` and `mkfld.c`

`banfld.c` writes a 64×64 field whose squares spell a banner in the Omega font;
`mkfld.c` writes a field of random terrain.

| # | claim | verdict | evidence — tool / truth / real-file test |
|---|---|---|---|
| 4.1 | `banfld`/`mkfld` output: 4096 bytes, 64 rows of 64 | **AGREES** | `banfld.c:28,116-117`; `mkfld.c:35-39` / `rdfld.c:18` + `commons.h:225` — the game will load either |
| 4.2 | `brick = 0x52` is the map's wall tile | **AGREES — exactly** | `banfld.c:18` / `tile.h:91` `TR_EDGE 82` "the brick wall round the map", `temode.c:284` `fldmap[row][col] = notedge(row, col) ? 0 : TR_EDGE` / **real-file test:** the outer ring of 34 of the 36 real fields is **nothing but code 82** (the exceptions are the community maps `TGST.FLD` and `TST.FLD`). (The constant is declared and then never used by `banfld` — see 4.6) |
| 4.3 | `building = 0x53` — the tile the banner is drawn in | **AGREES, with a correction** | `banfld.c:17,43` / code 83 is `TR_HQ` (`tile.h:92`), "a team's headquarters", class `TT_HOUSE` (`operand.c:273`). Not a generic building: it is specifically the HQ square, which `simstrt.c:163-165` and `rstbatl.c:82-84` place for each team and `doscan.c:150` tests for. A banner drawn in it is visually a building and functionally a field full of headquarters |
| 4.4 | `grass = 0x35` is the background terrain | **AGREES visually, DIFFERS by class** | `banfld.c:16,99` / code 53's class is `TT_ROAD` (0), not ground: `operand.c:266` row 52 is `TT_WATER, TT_ROAD, TT_TREES, TT_ROAD` / **real-file test:** decoding tile 53 from ST `TERRAIN.TLB` gives 203 black, 33 green (index 12) and 20 light-green (index 5) pixels — grass specks on black, so "grass" is a fair name for the picture while the movement class is open road. `TST.FLD` uses 53 as its own border, so the community used it as a background too |
| 4.5 | `banfld`'s 12-row font holds the canonical 8-row glyph at rows 0,1,3,4,6,8,9,10 | **AGREES — exactly, and this is new information** | `banfld.c:79-90` (read 2, skip 1, read 2, skip 1, read 1, skip 1, read 3, skip 1) / **real-file test:** applying that pattern to all 128 glyphs of the DOS `Omega.fon` reproduces the Amiga `OMEGA.FON` **byte-for-byte, 0 of 128 glyphs differing** — and the Amiga font is itself exactly the odd rows of the ST's 16-row font (`Scripts/FON_Font_reader.py:12-16`, re-verified here: 0 of 128 differing). The reconstruction knows the ST↔Amiga relation; it does not know the DOS one. There is **no** fixed 12-of-16 row selection that turns the ST font into the DOS font (all 1820 combinations tested, none matches), so the DOS font's other four rows (2, 5, 7, 11) were drawn for the PC, not derived |
| 4.6 | `banfld` produces a field the game will accept as a battlefield | **DIFFERS** | `banfld.c:97-99,116-117` fills all 64×64 with code 53 and never writes the border / `commons.h:73-74` "the outer ring (row or column 0 or `MAPLAST`) its wall"; `temode.c:284` is how the editor builds a new map / **real-file test:** 34 of 36 real fields have an all-82 border. `banfld`'s output has none, so the map is open at the edges. The declared `brick` constant at `banfld.c:18` is never used — the border was evidently meant and forgotten |
| 4.7 | `banfld`'s glyph layout stays in bounds | **AGREES** | `banfld.c:101-115`: x runs 1, 9, …, 49 (last column written 56) and y runs 1, 9, …, 49 (last row written 56), both inside 0..63; 8 characters per line, 7 lines |
| 4.8 | `banfld` needs `ofon.txt` to map characters to glyph slots | **AGREES for slots 0-95** | `banfld.c:67-71,81` / `ldfont.c:4-9` / `ofon.txt` is the bytes `0x20+i`, so slots 0..95 → `0x20`..`0x7F`, exactly right (**better than `fld4bmp`'s `fontspec`, which gets slot 95 wrong**); slots 96..127 hold `0x80`..`0x9F` where the truth is `0x00`..`0x1F`, so the 32 control glyphs are unreachable — no printable character is affected |
| 4.9 | `mkfld` fills the field with valid terrain codes | **AGREES** | `mkfld.c:37` `rand()%83` → 0..82, all below the 96 tiles `TERRAIN.TLB` carries, so every square draws / but it never produces codes 83..95 (`TR_HQ`, `TR_HQRUIN` and the rest) |
| 4.10 | `mkfld` produces a *sensible* field | **DIFFERS** | `mkfld.c:34-39`: `srand(57)` makes it deterministic, and codes 0..82 include `TR_CRATER` 79, `TR_STUMPS` 80, `TR_BLAST` 81 and `TR_EDGE` 82 (`tile.h:88-91`) — squares the **simulation** writes, not ones a designer places. The result is a map littered with craters, explosions and loose wall segments, with a random border rather than a wall (cf. 4.6) |
| 4.11 | `mkfld`'s `<pat>` argument does something | **DIFFERS** | `mkfld.c:23,32-33` parse `argv[2]` into `v2`, then `mkfld.c:37` overwrites `v2` on the first loop iteration. The documented argument is read and discarded; the usage string is a lie |

### `defs.h`

| # | claim | verdict | evidence |
|---|---|---|---|
| 4.12 | `FIELDWIDTH`/`FIELDHEIGHT` 64, `field` = `byte[64][64]` | **AGREES** | `defs.h:49-50,66` / `commons.h:80,225` |
| 4.13 | The seven object classes and their aliases | **AGREES — 6 of 7 names, and the aliases are telling** | `defs.h:53-63` / `tile.h:99-105`: `OBJ_WATER 2`=`TT_WATER`, `OBJ_WRECK`/`OBJ_SQUASHED_TREE 3`=`TT_DEBRIS` (and `TR_STUMPS` 80, flattened trees, is indeed class 3), `OBJ_TREE 4`=`TT_TREES`, `OBJ_HOUSE`/`OBJ_HQ 5`=`TT_HOUSE` (and `TR_HQ` 83 is class 5), `OBJ_BUILDING`/`OBJ_BARRIER 6`=`TT_WALL` "walls and large buildings", `OBJ_GRASS 1`=`TT_GROUND` "grass, verges, rubble". Only class 0 is named differently: `OBJ_NONE` where the truth is `TT_ROAD`, "open road" |
| 4.14 | `DESTROYEDTANK 0x51` | **AGREES — exactly** | `defs.h:52` / `tile.h:90` `TR_BLAST 81` and `recon/omega/explode.c:76-80`: a destroyed tank leaves `TR_BLAST` on its square unless the square is water. 0x51 = 81 |

## 5. What differs between the Atari ST, Amiga, Macintosh and MS-DOS releases

The MS-DOS tree in `Other Files/omega.zip` is a fourth platform, and it is
almost certainly the one these tools were written against: `Omega.exe` and
`Init.ovl` exist on no disc here, `fldtools/terrain.tlb` and
`fldtools/omega.fon` are byte-identical to its copies, and every tool carries
`#ifdef MSDOS` and `O_BINARY` (`readtlb.c:172-176`, `readterr.c:151-155`,
`fld2bmp.c:151-155`, `mkfld.c:11-13`, `banfld.c:12-14`). Text files were read
from inside the archives or from the DOS tree, so the repository's CRLF→LF
conversion of extracted text does not affect anything below; all formats
compared here are binary in any case.

| # | format | ST | Amiga | Macintosh | MS-DOS | do the tools hold? |
|---|---|---|---|---|---|---|
| 5.1 | `.FLD` / `.FL` | 4096 B | identical | identical | identical | **AGREES everywhere.** `AUSTIN`, `HOUSTON` and `SMALL` are byte-identical on all four releases (md5 `454d713d…`, `e9ca28a1…`, `748c137d…`). A `.FLD` is a plain byte grid with no multi-byte field, so `fld2bmp`, `fld3bmp`, `fld4bmp`, `mkfld` and `banfld` are platform-independent — their only `.FLD` error is the unmasked bit 7 of §3.3 |
| 5.2 | `.TLB` header, offset table, tile headers | big-endian | big-endian | big-endian | **little-endian** | **DIFFERS.** `readtlb.c:196,204` and `readterr.c:175,183` read them in host order. **Real-file test:** on ST and Amiga `TERRAIN.TLB` they read the length as 2 385 772 544 and the count as 24 576 (Mac: 2 384 396 288 / 24 576) and the `fseek` lands past EOF. The tools decode **nothing** on any ST, Amiga or Macintosh library |
| 5.3 | `.TLB` pixel bodies, ST vs DOS | — | — | — | — | **AGREES.** For 15 of the 19 libraries the concatenated tile bodies are byte-identical between ST and DOS. The four exceptions (`IOBOX`, `OMEGA`, `POSIT`, `TEREDIT`) differ only in words embedded *inside* a body: `OMEGA.TLB`'s eight `TY_PACKED` tiles differ in exactly 4 bytes each — the two-word header `Tdim` reads (`trender.c:127`, `tlib.c:116-127`) — and the three `type 9` tiles in 2-4 bytes. So the pixels are release-independent and only integers swap |
| 5.4 | `TERRAIN.TLB` ST vs Amiga | 13454 B | identical | — | — | **AGREES.** Byte-identical, so the tools' pixel model is right for the Amiga's data too — only the byte order stops them reading it. (`ALWAYS.TLB` and `CREDITS.TLB` do differ between ST and Amiga; `TERRAIN`, `TANKS`, `OMEGA`, `START`, `SPLASH` and the other 17 do not) |
| 5.5 | `TERRAIN.TLB` on the Macintosh | 96 × 136 B, 16×16, 4 planes | same | **96 × 80 B, 24×24, 1 plane** (`rows=24, y=24, w=3, type=0x81`) | same as ST | **DIFFERS.** 8078 bytes, offsets stepping 0x50; 24 rows × 3 bytes × 1 plane = 72-byte bodies. `readterr.c:206,211-214`'s 16×16/4-plane/2-byte-stride model and `fld3bmp.c:187`'s 128-byte tile stride are both wrong for the Mac, and `fld3bmp`'s 16-colour palette is meaningless against a 1-bit tile. `tile.h:40` `TY_MONO` and `Scripts/Map_reader.py:74-77` describe this; no tool knows about it |
| 5.6 | `OMEGA.FON` | **2048 B** = 128 × 16 rows | **1024 B** = 128 × 8 (the ST's odd rows) | **none** — the font is in the application's resources | **1536 B** = 128 × 12 | **DIFFERS, and the tools are right for DOS only.** `fld4bmp.c:127` `FONTSIZE 12` and `banfld.c:20,79-90`'s 12-byte stride are exactly right for the DOS font and wrong by 4 and 8 bytes per glyph for the ST and Amiga. `ldfont.c:33-35` reads 1536 + 512 on the ST (96 printable glyphs, then 32 optional); `Scripts/FON_Font_reader.py:56-62` knows the 16- and 8-row forms but not the 12-row one |
| 5.7 | `ALWAYS.TLB` palette record (type `0x0A`) | present, 64 B | present | present | present, bodies identical to ST | **AGREES.** The record is `index,R,G,B` bytes with no multi-byte field, so it survives the endianness change intact. No tool reads it; `fld3bmp.c:133-148` hard-codes an approximation (§3.9) |

---

## What these tools know that the reconstruction does not

1. **A fourth data set.** `fldtools/terrain.tlb`, `fldtools/omega.fon` and
   `terrain.hex` are MS-DOS release files. `terrain.hex` is, in effect, a
   1990s annotated dump of `Terrain.tlb` that still reconstructs it exactly.
2. **The DOS 12-row font's internal structure.** `banfld.c:79-90` pins down
   that rows 0, 1, 3, 4, 6, 8, 9 and 10 of the DOS glyph are the canonical
   8-row form — verified here for all 128 glyphs against the Amiga font. The
   reconstruction and `Scripts/FON_Font_reader.py` know only the ST 16-row and
   Amiga 8-row forms.
3. **Independent confirmation of `terrtyp[]`.** `Object_Types[]` is identical
   to the table at 0x32f1e, all 96 entries, and `defs.h:52-63` names the classes
   and the destroyed-tank code correctly. That table is binary-only data; the
   community recovered it in the 1990s.
4. **A palette read off the screen.** `fld3bmp.c:133-148` gets 14 of 16 ST
   palette entries right, and errs only in the two indices no terrain tile
   contains.
