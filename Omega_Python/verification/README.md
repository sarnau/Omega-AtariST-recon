# Verification against the C reconstruction

`cfull.py` is a C-style model of the scan, detect, lock and conditional
handlers, written directly from `recon/omega/*.c` and independent of
`omega_sim`: signed BYTE registers, the raw table bytes (`terrtyp.py`,
the terrain table plus the bytes that follow it in the image), the fuel
clock, the call stack and the program counter.

`brute4.py` runs random scenarios through both `cfull` and `omega_sim`
and compares every register of every tank, the wait, stack, program
counter, live counts, key and map after each handler:

    python3 verification/brute4.py [trials] [seed] [opcodes]

`brute_lock.py` does the same for the per-pass scanner-lock step
(`scnlock.c`):

    python3 verification/brute_lock.py trials [seed]

`brute4.py` prints `bad 0` and `brute_lock.py` prints no `BAD` count
when the simulator matches the C; `C error` counts cases where the
lock names a tank the battle doesn't have, which the C reports as an
error and no program can produce.
