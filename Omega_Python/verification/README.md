# Verification against the C reconstruction

`cfull.py` is a C-style model of the whole cybertank interpreter,
written directly from `recon/omega/*.c` and independent of `omega_sim`:
signed BYTE registers, the raw table bytes (`terrtyp.py`, the terrain
table plus the bytes that follow it in the image), the interpreter's
own tables from `operand.c`, the fuel clock, the call stack, the
program counter, `simstat` and rand.c's one 30-bit generator.

`brute4.py` runs random legal battles through both `cfull` and
`omega_sim` and compares, after every step, every register of every
tank, the wait, the call stack, the interpreter clock, the program
counter, `stalltm`, the live counts, the roll of the dead, the key,
the 64x64 map and the RNG seed:

    python3 verification/brute4.py [trials] [seed] [ops]

`ops` is a comma-separated list of opcode numbers and of the pseudo-op
names below; the default is all of them. `brute4.py` prints `bad 0`
when the simulator matches the C.

`brute_lock.py` does the same for the per-pass scanner-lock step
(`scnlock.c`):

    python3 verification/brute_lock.py trials [seed]

`brute_lock.py` prints no `BAD` count when the simulator matches the
C; `C error` counts cases where the lock names a tank the battle does
not have, which the C reports as an error and no program can produce.

`tests/test_verification_brute.py` is the same comparison as a short
seeded `pytest` case, so a change to either side is caught by the
normal test run.

## What is covered

`cfull.OPS` is all 108 opcodes -- every slot of `operand.c`'s
`optab[]`:

* scanning and detection -- `doscan.c`, `scnfor.c`, `fireops.c`'s
  three DETECT forms, `lokscan.c`, `jamscan.c`, `launscn.c`,
  `trnface.c` unlscn
* the conditionals -- `ifops.c`, `ifnot.c`, `ifobj.c`, `ifobstr.c`,
  `ifrange.c`, `ifscan.c`, `ifkey.c`, `shlddwn.c`, `simthen.c`
  (including `facing`/`nfacing` and the two ALLY TANK walks)
* movement and destinations -- `movshld.c` setdest, `movtank.c`
  movfwd/movback
* turning and scanner rotation -- `oprot.c`, `turntnk.c`, `rotscn.c`,
  `rotface.c`, `trnface.c`, and the register writes of `tnkrot.c` /
  `tnkturn.c`
* firing and hits -- `dofire.c`, all seven FIRE forms of `fireops.c`,
  `usefuel.c` hittnk/hitfld/tnkhurt
* shield and repair -- `movshld.c` lowshld, `movtank.c` raishld,
  `repair.c`, `repops.c`
* flow control -- `branch.c` opcall/opdo/branch, `repops.c` opret,
  `rotscn.c` opresum (opcode 0)
* assignments and arithmetic -- `asgops.c`, `operand.c`
  opval/opset/oplab/oprel
* the rest -- `comlink.c`, `fireops.c` comclr/comcpy/getdist/getrand/
  getrndt, `scnfor.c` selfdst

and `cfull.PSEUDO` adds the steps that are not opcodes:

| name    | C                                       | omega_sim                        |
| ------- | --------------------------------------- | -------------------------------- |
| `move`  | `tnkmove.c` (with `tnkmov.c`, stepto)   | `movement.process_movement`      |
| `kill`  | `simkill.c` and `explode.c`             | `vm._process_deaths`             |
| `dist`  | `tnkdist.c`                             | `vm.update_scanner_distances`    |
| `fldok` | `fldok.c`                               | `SimState.fldok`                 |

The side effects the comparison sees include `fldmap` edits (craters,
stumps, wrecks, bridges, the HQ ruin), `fldset.c`'s tank bit, the fuel
clock, `tmlive`/`numlive`/`killist`, `stalltm` and every draw from the
game RNG: both sides start each step from the same `rseed` and the
seed is part of the snapshot, so a model that draws a different number
of times is a mismatch.

Still outside the model: `opbeep` and `opbreak` (opcodes 106 and 107),
whose only effects are the sound, `simstep`/`simrun` and a menu tick;
everything under `drw*`/`mnu*`; `fldrnd.c`'s placement and
`tnkstep.c`'s keyboard mover; and `simexec.c`'s outer pass loop, whose
pieces are covered one at a time here and in `brute_lock.py`.

## What counts as a legal scenario

The brute force generates states a battle can actually reach, because
outside that range the two sides genuinely differ and the difference
means nothing:

* every register the engine writes goes through `INVSet` (invget.c),
  which clamps to 0..100, so damage, kits, the squares a scan leaves
  behind and the rest are 0..100 and never negative. `omega_sim` reads
  a register unsigned where the C reads the BYTE signed, so a register
  holding 0x80..0xFF would part the two -- no writer produces one.
* the destination pair (registers 20 and 21) is only ever written by
  `setdest` (clamped to 0..MAPLAST) or `clrdest`, so it is on the
  board. `omega_sim`'s `step_toward` clamps where the C's `stepto`
  does not, which only shows outside that range.
* the two heading registers (1 and 19) are only ever written masked to
  0..7; `omega_sim` masks them again on the way in.
* the chassis (`tr_part[0]`) is 1..10, because `usefuel.c` indexes
  `clsred[class - 1]` and a class of 0 reads the byte in front of the
  table. The other parts include 0, "not fitted", which `tnkmove`,
  `oprot`, `opturn` and `dofire` all test.
