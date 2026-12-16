# OMEGA p-code reference (Macintosh)

**What this covers.** The compiled cybertank language — what the repository's
Atari ST reconstruction calls the p-code and what this document originally
called "CCL bytecode" — as it appears in the Macintosh release's `.TNK` / `.TN`
files, plus the `.TNK` and `.DSN` file headers.

**What it is based on.**

1. `recon/omega/`, the byte-identical C reconstruction of the Atari ST
   `OMEGA.PRG` (`make -C recon omega-prg` rebuilds the original exactly).
   `opcodes.h`, `operand.c`, `tnkrec.h`, `branch.c`, `ldtnk.c` and the opcode
   modules are the authority for the ST.
2. Direct 68000 disassembly of `OMEGA_flat.bin`, the flattened Macintosh CODE
   resources in this directory (`m68k-elf-objdump -b binary -m m68k:68000`).
3. Decoding every tank file shipped on the Macintosh disk with
   `Scripts/Tank_reader.py`, the reader written against the ST C.

**How much is verified.** The opcode numbering, the operand encoding, the
label encoding, the comparison-operator codes, the `.TNK` header layout and the
`DO`/`RESUME` stack are all verified *for the Macintosh itself* — either by
reading the Mac's own 68k code or by decoding the Mac's own shipped data. The
per-opcode cycle costs are taken from the ST C; the four that were checked
against the Mac binary (`MOVE`, `TURN`, `ROTATE SCANNER`, and the 108-entry
dispatch bound) agree exactly, and the rest are marked as carried over.

**The earlier revision of this document was wrong in several places** and those
errors are called out inline below: the `.TNK` header had drive and fuel
swapped, `ROTATE SCANNER` was given the wrong cost, `FIRE` was given a single
flat cost, the opcode space was estimated at "50-60" when it is exactly 108,
and the operand byte `0x80` was described as a prefix when it is itself user
variable 0.

---

## The Macintosh release is the same C program as the Atari ST release

This is established, not assumed, and it is what licenses using the ST C as
evidence about the Mac:

* The Mac `STRS` resource (the program's C string pool, 13250 bytes) contains
  695 of the ST `OMEGA.PRG` data segment's 903 literals verbatim, including the
  two p-code interpreter diagnostics `Opcode %d tnk %d off 0x%x` and
  `Lab 0x%x/0x%x tnk %d off 0x%x`, in the same neighbourhood order.
* Mac `MAG% 0` reads `OMEGA Version 1.4 for the MAC 11/15/89`; the Mac `STRS`
  credits read `Adapted for the / Macintosh / by / MicroMagic`, where the ST
  binary reads `Adapted for the / Atari ST / by / MicroMagic`.
* The Mac tank record has exactly the ST's `struct tnkrec` offsets: parts at 9,
  special items at 14, `tr_pc` at 32, the `DO` stack at 36, the cooldown byte
  at 68, the call depth at 69, the register file at 70 and the program image at
  168. Every routine disassembled below reads those offsets.
* Routine for routine, the Mac interpreter is `recon/omega`'s: `opval`,
  `opset`, `oplab`, `oprel`, `opcall`, `opdo`, `branch`, `simthen`, `opret`,
  `opresum`, `oprot`, `opturn`, `setdest`, `calcdir` and `simexec` all match,
  including the original's off-by-one in the `DO`-stack shift and the
  uninitialised read of `chg` in the scheduler.

What is *not* shared: the tile libraries, the screen geometry, the sound and
the Toolbox front end. See `OMEGA_Extraction_Report.md`.

---

## `.TNK` / `.TN` file format — corrected

The Macintosh names authorised tanks `.TNK` in `Resource/` and `OMEGA_USER/`
and `.TN` in `OMEGA_DATA/`; both are the same format, and every one of them on
the Mac disk is byte-identical to the Atari ST file of the same name.

```
Offset  Size  Field
0x00    2     checksum bytes, excluded from the sum (see below)
0x02    1     chassis class   (index into the Tank Class list)
0x03    1     FUEL CELLS      <- the earlier revision said "drive system"
0x04    1     DRIVE SYSTEM    <- the earlier revision said "fuel cells"
0x05    1     weapon type
0x06    1     scanner
0x07    9     the nine special-item flags, in order: Energy Miser, Comm-Link,
              Repair Kit, Scanner Lock, Listener, Jammer, Launcher, Shield,
              Accelerator
0x10    2     total file length, LITTLE-endian  <- not "bytecode flags"
0x12    1     checksum byte
0x13    1     format version; the loader refuses anything but 1
0x14    108   zero padding     <- not "user variable storage"
0x80    ...   the p-code program
```

Evidence for the order of bytes 3 and 4, which is the correction that matters:

* `recon/omega/ldtnk.c` copies `hdr[2..6]` into `tr_part[5]`, and
  `recon/omega/tnkrec.h` fixes that array's order as `PART_CLASS`, `PART_FUEL`,
  `PART_DRIVE`, `PART_WEAPON`, `PART_SCANNER`.
* `Resource/TEAMTANK.TNK` on the Mac disk has `0A 07 0A 08 0A` at bytes 2..6.
  The fuel list has only 8 entries, so a 10 cannot be a fuel index; read in the
  corrected order this is the all-maximum template it obviously is (Bentley,
  700 units, Ion, Nuke, 50 Hm - 90°).
* `OMEGA_USER/ALPHA.TNK` has `02 03 01 02 05`, which the ST reader renders as
  Sherman M7 / 300 units / Light / Explosive / 35 Hm - 45°. The earlier
  revision's "0x02 = Sherman M1", "0x03 = Light" and "0x01 = 300 units" were
  all back-fitted from that one file under the swapped layout.

The length word is confirmed in the files: `VIPER.TNK` is 269 bytes and carries
`0D 01` at 0x10; `ALPHA.TNK` is 192 bytes and carries `C0 00`. Bytes 0x14-0x7F
are zero in both, and in every other shipped tank.

Checksum: the loader zeroes bytes 0 and 1, sums every byte of the file up to
the length in the header modulo 256, and refuses a non-zero total
(`recon/omega/ldtnk.c`; `Scripts/Tank_reader.py` implements the same check and
accepts all 22 Macintosh tank files).

## `.DSN` (design) file format — corrected

The earlier revision had the name field six bytes long, invented a "security
level / flags" word at 0x06, made the class a two-byte field at 0x08, repeated
the drive/fuel swap, and gave the special-item run 14 bytes. The real layout is
`struct cybdsgn` in `recon/omega/commons.h`, written field by field by
`recon/omega/wrtdsn.c`:

```
Offset  Size  Field
0x00    9     cybname  -- design name, NUL-terminated inside a 9-byte field
              (bytes past the NUL are stale; ALPHA.DSN and VIPER.DSN both
              carry a leftover 'S' at 0x06, which is what the earlier
              revision read as a "security" byte)
0x09    5     cybpart  -- class, FUEL, DRIVE, weapon, scanner: the same five
              bytes, in the same order, as .TNK bytes 0x02..0x06
0x0E    9     cybspcl  -- the nine special-item flags
0x17    9     cybpass  -- the design's access code: the author's own
              password, copied out of the employee record (user.h ur_pass) by
              ednew() when the design is created and compared by edopen() when
              it is loaded.  A design whose first byte is non-zero opens only
              for an employee whose password matches; the mismatch raises the
              "Illegal Cybertank" box in cyberr.c.  dupgo.c clears the field
              as it duplicates a design, so a copy carries no access code.
0x20    ...   OCPL source text, CR+LF line endings, '*' comments in column 1,
              labels unindented and statements tab-indented
```

Checked against the Mac disk: `Resource/ALPHA.DSN` bytes 9..13 are
`02 03 01 02 05`, the same five bytes as `ALPHA.TNK`;
`Resource/TEAMTANK.DSN` bytes 9..13 are `0A 07 0A 08 0A` and bytes 14..22 are
`01 02 03 04 05 06 07 08 09`, all nine special items set.

## `.CAP` (capsule) format

Plain ASCII source, as the earlier revision said — but the line ending is a
bare LF (0x0A), not the CR+LF the `.DSN` text area uses. Verified on
`OMEGA_USER/SEARCH.CAP`, `AVOIDOBS.CAP` and `ABORTIFD.CAP`. All capsules on the
Mac disk except `ABORTIFD.CAP` are byte-identical to the ST ones.

---

## Operand encoding — verified on the Macintosh binary

`ccl_read_operand` at flat `0x2A1E8` disassembles to exactly
`recon/omega/operand.c`'s `opval()`:

```
    v = *pc++;
    if (v & 0x80) {
        v &= 0x7F;
        if (v >= 48)  v = tank->reg[v - 48];   /* tank+70+(v-48) */
        else          v = tank->reg[66 + v];   /* tank+136+v     */
    }
```

So one operand is **one byte**:

| Byte | Meaning |
|---|---|
| `0x00`-`0x7F` | a literal 0..127 |
| `0x80`-`0xAF` | user variable 0..47 (the parser allocates at most 32, and an assignment can only reach 0..31) |
| `0xB0`-`0xFF` | system register 0..79, i.e. `byte - 0xB0` |

The earlier revision's "`0x80` = user variable (index follows in assignment
context)" is wrong: `0x80` *is* user variable 0; there is no following index
byte. Its two worked examples were right, and generalise: `0xC0` = `0x40` = 64,
`64 - 48 = 16` = `OBSTACLETYPE`; `0xC3` = 67, `67 - 48 = 19` = `TANKDIR`.

The full system-register numbering is `recon/omega/tnkrec.h`'s `R_*` table and
`Scripts/Tank_reader.py`'s `SYSTEM_VARIABLES`. Two entries are worth naming
here because a reconstruction in this repository had them swapped
(see `reconstruction/GHIDRA_TRUTH_AUDIT.md`):

* register 22 (`0x16`, operand byte `0xC6`) is **TANKX**, the column;
* register 23 (`0x17`, operand byte `0xC7`) is **TANKY**, the row.

Verified from Macintosh data alone: `Resource/TEAMTANK.TNK` contains
`40 C6 01 81 00 B1` then `40 C7 00 82 01 C7`, and its included source
`Resource/TEAMDEFE.CAP` reads `IF TANKX <> HomeX THEN Move:0` /
`IF TANKY = HomeY THEN Protect`, with `HomeX`/`HomeY` the first two user
variables. Verified again in the Mac binary: `set_move_destination`
(`0x2C2A8`) reads `tank+93` = register 23 for the row and `tank+92` = register
22 for the column.

## Label encoding

`oplab` reads two bytes big-endian. The top bit is a flag, not part of the
target:

* bit 15 set — the target is a subroutine; `branch` calls the `DO` helper
  instead of jumping (this is how a `THEN` clause performs a `DO`);
* the target is an offset from the start of the tank's program image, which is
  file offset `0x80`. So the earlier revision's "2-byte big-endian absolute
  offsets ... relative to 0x80 in the file" is correct, with the bit-15 caveat.

`0x2B53E` (branch-or-gosub) and `0x2B4BE` (the `DO` helper) confirm both on the
Mac: `0x2B53E` tests bit 7 of the high byte, and `0x2B4BE` masks the target
with `0x7FFF` before adding it to `tank+168`.

## The `DO` stack

Eight frames, at tank offset 36, with the depth in the byte at 69. On overflow
the Mac does what the ST does (`0x2B4BE` vs `recon/omega/branch.c`): shift the
array down by one long, **discarding the oldest frame and keeping the depth at
8**, then store the return PC in the last slot. Both copies move 32 bytes where
28 would do — an original off-by-one that reads one long past the array and is
harmless only because the next statement overwrites the last slot anyway.

There are two `RESUME` handlers, as on the ST: slot `0x33` (51) pops the stack
and does nothing when it is empty (`0x2C4EE`), while slot `0x00` pops it if it
can and otherwise restarts the program at offset 0 (`0x2C51C`). The editor emits
`0x33` for a `RESUME` inside a `DO` body and `0x00` for the end of the main
program.

## Comparison operators — now read directly, not inferred

The earlier note in `reconstruction/GHIDRA_TRUTH_AUDIT.md` said the comparison
switch was "an A5-relative switch thunk" that could not be read from the
flattened image, so the operator codes had to be correlated from `.DSN`/`.TNK`
pairs. That is no longer necessary: `oprel` at `0x2A336` masks both operands
with 255, calls the compiler's switch helper through A5, and is followed by an
inline jump table at `0x2A34E` (bounds `0x0000`/`0x0005`) whose six case bodies
are plainly visible:

| Code | Case body | Instruction | Operator |
|---|---|---|---|
| 0 | `0x2A360` | `seq` | `=` |
| 1 | `0x2A370` | `sne` | `<>` |
| 2 | `0x2A380` | `slt` | `<` |
| 3 | `0x2A390` | `sgt` | `>` |
| 4 | `0x2A3A0` | `sge` | `>=` |
| 5 | `0x2A3B0` | `sle` | `<=` |
| other | `0x2A3C0` | `moveq #0` | false |

Identical to `recon/omega/operand.c`'s `oprel()`. All six occur in the shipped
Macintosh tank files.

---

## The opcode table

There are exactly **108** opcodes, `0x00`-`0x6B`. The earlier revision's
"22 verified out of an estimated 50-60 total" underestimated the language by
half. The dispatcher at `0x2D33E` rejects a byte outside `0..107` with
`Error("Opcode %d tnk %d off 0x%x", ...)` and otherwise indexes a 108-entry
function table; the bound `cmpib #108` is in the Mac code at `0x2D410`, and
`recon/omega/operand.c`'s `optab[]` is the ST's copy of the same table.

The numbering below is `recon/omega/opcodes.h`. It is verified for the
Macintosh by decoding all 22 tank files on the Mac disk — `Resource/*.TNK`,
`OMEGA_DATA/*.TN`, `OMEGA_USER/*.TNK` — with `Scripts/Tank_reader.py`: 2317
statements, no unknown opcode, no operand that fails to decode, no checksum or
version failure. (That the Mac's copy of `NEW_SYN.DAT`, `SYNTAX.DAT` and
`BUTTONS.DAT` is byte-identical to the ST's is what makes the *statement text*
shared as well as the numbering.)

"Cycles" is the value loaded into the cooldown byte at tank offset 68; the
scheduler counts it down one per pass before the tank may fetch again. A blank
means the handler does not touch it, so the tank fetches again on the next
pass. Costs are from `recon/omega/tnkrec.h`'s `CY_*` constants unless a
Macintosh address is given.

| Hex | Dec | Statement | Cycles |
|---|---|---|---|
| 00 | 0 | `RESUME` (end of main program: restart) | |
| 01 | 1 | `MOVE TANK FORWARD <n>` | 40 at issue (`0x2C2A8`), then 40 + chassis + drive per step |
| 02 | 2 | `MOVE TANK BACKWARD <n>` | as above (`0x2C34A`) |
| 03 | 3 | `FIRE WEAPON AT CLOSEST OBJECT` | 50 / 30 / 40 |
| 04 | 4 | `SELF DESTRUCT` | |
| 05 | 5 | `TURN TANK LEFT <n>` | 16 (`0x2AAAE`) |
| 06 | 6 | `TURN TANK RIGHT <n>` | 16 |
| 07 | 7 | `TURN TANK TO <dir>` | 16 |
| 08 | 8 | `TURN TANK TO <x> <y>` | 16 |
| 09 | 9 | `IF TANK IS NOT BEING SCANNED THEN` | |
| 0A | 10 | `DETECT OBSTRUCTION AT <dir>` | 4 |
| 0B | 11 | `TURN TANK TO FACE ENEMY HQ` | 16 |
| 0C | 12 | `TURN TANK TO FACE ENEMY TANK` | 16 |
| 0D | 13 | `SCAN FOR ENEMY HQ` | 8 |
| 0E | 14 | `IF TANK TREADS ARE FUNCTIONAL THEN` | |
| 0F | 15 | `IF TANK TREADS ARE NOT FUNCTIONAL THEN` | |
| 10 | 16 | `IF FUEL IS REMAINING THEN` — **defective, see below** | |
| 11 | 17 | `IF FUEL IS EMPTY THEN` — **defective** | |
| 12 | 18 | `IF SHIELD IS UP THEN` | |
| 13 | 19 | `IF SHIELD IS DOWN THEN` | |
| 14 | 20 | `SCAN FOR CLOSEST OBJECT` | 8 |
| 15 | 21 | `ROTATE SCANNER LEFT <n>` | **16**, not 10 (`0x2AA5A`) |
| 16 | 22 | `ROTATE SCANNER RIGHT <n>` | 16 |
| 17 | 23 | `ROTATE SCANNER TO <dir>` | 16 |
| 18 | 24 | `LOCK SCANNER` | 5 |
| 19 | 25 | `UNLOCK SCANNER` | 5 |
| 1A | 26 | `IF SCANNER IS LOCKED THEN` | |
| 1B | 27 | `IF SCANNER IS UNLOCKED THEN` | |
| 1C | 28 | `IF SCANNER IS FUNCTIONAL THEN` | |
| 1D | 29 | `IF SCANNER IS NOT FUNCTIONAL THEN` | |
| 1E | 30 | `FIRE WEAPON AT ENEMY TANK` | 50 / 30 / 40 |
| 1F | 31 | `IF WEAPON IS FUNCTIONAL THEN` — **defective** | |
| 20 | 32 | `IF WEAPON IS NOT FUNCTIONAL THEN` — **defective** | |
| 21 | 33 | `JAM SCANNER SIGNAL` | 8 |
| 22 | 34 | `IF TANK IS BEING SCANNED THEN` | |
| 23 | 35 | `LAUNCH REMOTE SCANNER` | 15 |
| 24 | 36 | `DETECT OBSTRUCTION AT TANK DIRECTION` | 4 |
| 25 | 37 | `DETECT OBSTRUCTION AT SCANNER DIRECTION` | 4 |
| 26 | 38 | `ALIGN TANK WITH SCANNER` | 16 |
| 27 | 39 | `IF MOVEMENT IS OBSTRUCTED THEN` | |
| 28 | 40 | `IF MOVEMENT IS NOT OBSTRUCTED THEN` | |
| 29 | 41 | `IF TANK IS ALIGNED WITH SCANNER THEN` | |
| 2A | 42 | `IF TANK IS NOT ALIGNED WITH SCANNER THEN` | |
| 2B | 43 | `IF TANK IS FACING ENEMY TANK THEN` | |
| 2C | 44 | `IF TANK IS NOT FACING ENEMY TANK THEN` | |
| 2D | 45 | `IF REMOTE SCANNER IS AVAILABLE THEN` | |
| 2E | 46 | `IF REMOTE SCANNER IS UNAVAILABLE THEN` | |
| 2F | 47 | `IF TANK IS FACING ENEMY HQ THEN` | |
| 30 | 48 | `IF TANK IS NOT FACING ENEMY HQ THEN` | |
| 31 | 49 | `BRANCH TO <label>` | |
| 32 | 50 | `DO <label>` | |
| 33 | 51 | `RESUME` (return from `DO`) | |
| 34 | 52 | `<var> = <value>` | |
| 35 | 53 | `FIRE WEAPON AT <x> <y>` | 50 / 30 / 40 |
| 36 | 54 | `<var> = <value> + <value>` | |
| 37 | 55 | `<var> = <value> - <value>` | |
| 38 | 56 | `ROTATE SCANNER TO <x> <y>` | 16 |
| 39 | 57 | `ROTATE SCANNER TO FACE ENEMY TANK` | 16 |
| 3A | 58 | `SCAN FOR ENEMY TANK` | 8 |
| 3B | 59 | `IF ENEMY TANK WAS FOUND THEN` | |
| 3C | 60 | `IF ENEMY TANK WAS NOT FOUND THEN` | |
| 3D | 61 | `SWITCH COMMLINK OFF` | |
| 3E | 62 | `COPY COMMLINK DATA` | |
| 3F | 63 | `IF CLOSEST OBJECT WAS FOUND THEN` | |
| 40 | 64 | `IF <value> <rel> <value> THEN` | |
| 41 | 65 | `IF ENEMY HQ WAS FOUND THEN` | |
| 42 | 66 | `IF <value> <rel> <value> + <value> THEN` | |
| 43 | 67 | `IF <value> <rel> <value> - <value> THEN` | |
| 44 | 68 | `IF ENEMY HQ WAS NOT FOUND THEN` | |
| 45 | 69 | `IF TANK IS FACING <x> <y> THEN` | |
| 46 | 70 | `IF CLOSEST OBJECT WAS NOT FOUND THEN` | |
| 47 | 71 | `IF ENEMY TANK IS WITHIN WEAPON RANGE THEN` | |
| 48 | 72 | `IF ENEMY TANK IS BEYOND WEAPON RANGE THEN` | |
| 49 | 73 | `IF CLOSEST OBJECT IS WITHIN WEAPON RANGE THEN` | |
| 4A | 74 | `IF CLOSEST OBJECT IS BEYOND WEAPON RANGE THEN` | |
| 4B | 75 | `IF REPAIR KIT IS AVAILABLE THEN` | |
| 4C | 76 | `IF REPAIR KIT IS UNAVAILABLE THEN` | |
| 4D | 77 | `RAISE SHIELD` | 10 |
| 4E | 78 | `LOWER SHIELD` | 5 |
| 4F | 79 | `IF TANK IS NOT FACING <x> <y> THEN` | |
| 50 | 80 | `ALIGN SCANNER WITH TANK` | 16 |
| 51 | 81 | `REPAIR INTERNAL` | 60 |
| 52 | 82 | `REPAIR ARMOR` | 60 |
| 53 | 83 | `REPAIR TREADS` | 60 |
| 54 | 84 | `REPAIR SCANNER` | 60 |
| 55 | 85 | `REPAIR WEAPON` | 60 |
| 56 | 86 | `TRANSMIT CODE <value> TO TEAM` | |
| 57 | 87 | `SWITCH COMMLINK ON` | |
| 58 | 88 | `CLEAR COMMLINK DATA` — **defective** | |
| 59 | 89 | `GET DISTANCE TO <x> <y>` | |
| 5A | 90 | `FIRE WEAPON AT TANK DIRECTION` | 50 / 30 / 40 |
| 5B | 91 | `FIRE WEAPON AT SCANNER DIRECTION` | 50 / 30 / 40 |
| 5C | 92 | `FIRE WEAPON AT OBSTRUCTION` | 50 / 30 / 40 |
| 5D | 93 | `IF LAST KEY PRESSED THEN` | |
| 5E | 94 | `IF LAST KEY PRESSED = <key> THEN` | |
| 5F | 95 | `IF CLOSEST OBJECT IS ENEMY HQ THEN` | |
| 60 | 96 | `IF CLOSEST OBJECT IS ALLY HQ THEN` | |
| 61 | 97 | `IF OBSTRUCTION IS ENEMY HQ THEN` | |
| 62 | 98 | `IF OBSTRUCTION IS ALLY HQ THEN` | |
| 63 | 99 | `FIRE WEAPON AT ENEMY HQ` | 50 / 30 / 40 |
| 64 | 100 | `IF ENEMY HQ IS WITHIN WEAPON RANGE THEN` | |
| 65 | 101 | `IF ENEMY HQ IS BEYOND WEAPON RANGE THEN` | |
| 66 | 102 | `IF ALLY TANK <n> IS ACTIVE THEN` — **defective** | |
| 67 | 103 | `IF ALLY TANK <n> IS INACTIVE THEN` — **defective** | |
| 68 | 104 | `GET RANDOM` | |
| 69 | 105 | `GET RANDOM TO <value>` | |
| 6A | 106 | `BEEP` | |
| 6B | 107 | `BREAK` | |

Fire costs: 50 for a shell (Piercing, Explosive, HEAT) or the Nuke, 30 for a
laser (Laser, Turbo Laser), 40 for Gauss or Plasma — `recon/omega/dofire.c`.
Carried over from the ST; not re-checked in the Mac binary.

Instruction lengths follow from the operand rules and were not tabulated
correctly before: `07 TURN TANK TO <dir>` is **two** bytes, not three
(`07 81` in `VIPER.TNK` is `TURN TANK TO UserVar1`), an assignment `34` is
exactly three (`34 81 B1` is `UserVar1 = SCANDIR`), `36`/`37` are four, and a
`40` conditional is six with each of its two values being one operand byte —
`40 C3 00 81 00 78` in `VIPER.TNK` is `IF TANKDIR = UserVar1 THEN 0x0078`, so
the right-hand side is not restricted to a literal as the earlier revision
implied.

## Defects preserved in the shipped game

These are behaviours the original gets wrong. Both ports have them; the ST side
is byte-verified in `recon/omega`, and the Macintosh side is confirmed by the
same C shapes appearing at the Mac addresses.

* **`0x10`, `0x11`, `0x1F`, `0x20` never take their branch and never skip their
  label.** `IF FUEL IS REMAINING` and `IF FUEL IS EMPTY` compile to a function
  with an empty body; `IF WEAPON IS FUNCTIONAL` and `IF WEAPON IS NOT
  FUNCTIONAL` compile to a `char`-returning function that hands back the weapon
  part index and never calls the `THEN` helper. In all four the two label bytes
  are left in the stream and are executed as the next opcodes.
  (The fuel pair is `hasfuel`/`nofuel` in `recon/omega/simthen.c`; the weapon
  pair is `wpnok` in `recon/omega/ifops.c` and `nwpnok` in
  `recon/omega/ifnot.c`, both of which pin the reading to the byte.)
* **`0x66` / `0x67` (`IF ALLY TANK <n> IS ACTIVE/INACTIVE`) branch and then
  advance anyway.** The handler calls the branch helper inside its scan loop —
  once per matching ally — and then unconditionally adds 2 to the program
  counter, so a taken branch lands two bytes past its target. Its guard,
  `if (n != 0 || n < 8 || team)`, is also always true.
  (`recon/omega/simthen.c`.)
* **`0x58` (`CLEAR COMMLINK DATA`) clears ten registers where `COPY` copies
  eight.** Registers 37 and 38 are `KITSLEFT` and `REMOTESLEFT`, so clearing
  the mailbox also destroys the tank's repair kits and remote scanners.
  (`recon/omega/fireops.c`, which pins it to `cmpi.w #10` against `COPY`'s
  `cmpi.w #8`.)

---

## Cross-reference evidence (re-checked, unchanged)

The three worked examples in the earlier revision are correct. Re-derived here
by running `Scripts/Tank_reader.py` over the Macintosh copies of the files.

### `OMEGA_USER/ALPHA.TNK`, Seek at 0x09

```
L0009:  DO L001d                                       32 00 1D
L000c:  ROTATE SCANNER LEFT 1                          15 01
L000e:  SCAN FOR ENEMY TANK                            3A
L000f:  IF ENEMY TANK WAS NOT FOUND THEN L0009         3C 00 09
L0012:  IF ENEMY TANK IS BEYOND WEAPON RANGE THEN L0016 48 00 16
L0015:  RESUME                                         33
L0016:  ALIGN TANK WITH SCANNER                        26
L0017:  DO L001d                                       32 00 1D
L001a:  BRANCH TO L000e                                31 00 0E
```

### `OMEGA_USER/ALPHA.TNK`, Destroy at 0x34

```
L0034:  FIRE WEAPON AT ENEMY TANK                      1E
L0035:  FIRE WEAPON AT ENEMY TANK                      1E
L0036:  FIRE WEAPON AT ENEMY TANK                      1E
L0037:  SCAN FOR ENEMY TANK                            3A
L0038:  IF ENEMY TANK IS WITHIN WEAPON RANGE THEN L0034 47 00 34
L003b:  RESUME                                         33
```

### `OMEGA_USER/VIPER.TNK`, main loop and TANKSEARCH

```
L0000:  DO L0009                                       32 00 09
L0003:  DO L0034                                       32 00 34
L0006:  BRANCH TO L0000                                31 00 00
L0009:  DO L007b                                       32 00 7B
L000c:  SCAN FOR ENEMY TANK                            3A
L000d:  IF ENEMY TANK WAS FOUND THEN L0033             3B 00 33
L0010:  ROTATE SCANNER LEFT 1                          15 01
L0012:  DETECT OBSTRUCTION AT TANK DIRECTION           24
L0013:  IF MOVEMENT IS OBSTRUCTED THEN L001b           27 00 1B
L0016:  MOVE TANK FORWARD 1                            01 01
L0018:  BRANCH TO L0009                                31 00 09
```

## What is still open for the Macintosh

* The per-opcode cycle costs other than `MOVE`, `TURN TANK` and
  `ROTATE SCANNER` are carried over from the ST and have not been read out of
  the Mac binary.
* The p-code *compiler* (the editor's parser and code generator) has not been
  located in the Mac CODE resources; only the runtime, which lives in CODE 7.
* The Mac's own access-code check -- the counterpart of the ST's `edopen()`
  comparison of `cybpass` against the employee's password -- has not been
  located in the CODE resources.  That the Mac has one is only inferred: its
  three message strings sit adjacent in `STRS_0.bin` at 0x8b8, 0x8c8 and
  0x8da, in the order `cyberr.c` passes them to `msgbox`.
* Whether the Mac's editor enforces the ST's 32-user-variable limit is
  untested; the operand encoding leaves room for 48 and neither interpreter
  bounds-checks the read.
