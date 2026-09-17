"""The cybertank CPU's round-robin: simexec.c, simkill.c, scnlock.c, tnkdist.c.

The opcode handlers themselves live in :mod:`omega_sim.sim.opcodes`.
"""

from omega_sim.config import SPECIAL_ACCELERATOR, SPECIAL_SCANNER_LOCK
from omega_sim.sim.opcodes._helpers import (
    CY_LOCK, DEAD_GONE, DEAD_NO, FT_TANK, FT_WHO, LK_ENEMY, LK_SHIFT,
    burn_fuel, calcdir, cansee, read_byte,
)
from omega_sim.sim.opcodes.movement import process_movement
from omega_sim.sim.opcodes.table import OPCODE_TABLE


__all__ = ['OPCODE_TABLE', 'run_one_tick']

R_OBJTYPE = 8
R_ENEMYTYPE = 12
CY_FASTPASS = 10    # tnkrec.h

# Bound on the passes of one ``run_one_tick``. simexec() has none: a
# pass without any tank acting can only follow a pass where every tank
# still owes cycles, and tr_wait is a BYTE, so a real battle needs at
# most 128 idle passes. The bound only protects against a roster in
# which every tank is dead, which simover() ends before.
_MAX_PASSES = 4096


# operand.c distreg[]: the DIST registers tnkdist() refreshes, in
# order. Each DIST register sits two above its X and one above its Y.
_DISTREG = (7, 11, 15, 31, 35, 50, 54, 44)
_R_TANKX = 22
_R_TANKY = 23


def update_scanner_distances(tank):
    """tnkdist() (tnkdist.c): recompute the eight tracked distances.

        for (i = 0; distreg[i]; i++) {
            if (INVGet(t, distreg[i] - 2) != 0)
                d = max(abs(TANKX - X), abs(TANKY - Y));
            else
                d = 0;
            INVSet(t, distreg[i], d);
        }

    The "nothing recorded" test is on the X register.
    """
    tx = tank.reg(_R_TANKX)
    ty = tank.reg(_R_TANKY)
    for dist in _DISTREG:
        x = tank.reg(dist - 2)
        if x != 0:
            d = max(abs(tx - x), abs(ty - tank.reg(dist - 1)))
        else:
            d = 0
        tank.set_var(dist, max(0, min(d, 100)))


def unlock_scanner(tank):
    """unlscn() (trnface.c): drop the lock, if the tank has the item.

    Also OP_UNLOCK. The CY_LOCK wait overwrites whatever the opcode of
    this pass left in tr_wait.
    """
    if tank.special_items[SPECIAL_SCANNER_LOCK]:
        tank.set_var('LOCKEDSTATE', 0)
        tank.needed_cycles = CY_LOCK


def scanner_lock_calculation(state, tank):
    """scnlock() (scnlock.c): follow the tank the scanner is locked on.

    R_SCANLOCK holds ``tank | LK_OBJECT`` or ``tank | LK_ENEMY`` for a
    locked tank and ``type | FT_TANK`` for anything else (lokscan.c).
    A non-tank lock is dropped at once. For a tank lock the found-type
    register of the scan it came from (ENEMYTYPE for LK_ENEMY, OBJTYPE
    otherwise) must still be set, the target's R_ISDEAD clear and the
    line to it clear (cansee); then its square goes into ENEMYX/Y (or
    OBJX/Y) and the scanner turns to it (calcdir). Otherwise unlscn().
    Returns True when the lock was followed.
    """
    lock = tank.get_var('LOCKEDSTATE')
    if not lock:
        return False
    if lock & FT_TANK:
        unlock_scanner(tank)
        return False
    target_idx = lock & FT_WHO
    slot = R_ENEMYTYPE if (lock >> LK_SHIFT) == (LK_ENEMY >> LK_SHIFT) \
        else R_OBJTYPE
    if target_idx >= len(state.tanks):
        # INVGet() would report the bad tank number through Error()
        # and read past tnkptr[]; treat it as a lost lock.
        unlock_scanner(tank)
        return False
    target = state.tanks[target_idx]
    if not tank.get_var(slot) or target.get_var('ISDEAD'):
        unlock_scanner(tank)
        return False
    x = target.get_var('TANKX')
    y = target.get_var('TANKY')
    ty = tank.get_var('TANKY')
    tx = tank.get_var('TANKX')
    if not cansee(state, ty, tx, y, x):
        unlock_scanner(tank)
        return False
    tank.set_var(slot - 3, x)
    tank.set_var(slot - 2, y)
    tank.set_var('SCANDIR', calcdir(ty, tx, y, x))
    return True


def _run_tank_step(state, tank, i):
    """One tank's turn in a simexec() pass (simexec.c:136-172).

    Returns True if the tank acted (its tr_wait was 0), which is what
    ends the ``while (!flag)`` loop.
    """
    if tank.get_var('ISDEAD') or (
            state.toggle_flag
            and (not tank.special_items[SPECIAL_ACCELERATOR]
                 or tank.needed_cycles > CY_FASTPASS)):
        return False
    if tank.needed_cycles > 0:
        tank.needed_cycles -= 1
        return False

    if (tank.get_var('TANKY') == tank.get_var('TANKDESTY') and
            tank.get_var('TANKX') == tank.get_var('TANKDESTX')):
        pc_before = tank.pc
        opcode = read_byte(tank)
        # op is a signed BYTE: 0x80..0xFF are negative and, with
        # 108..127, fail ``op < 0 || op >= NOPCODE``. The game reports
        # them through Error() and goes on at the next byte.
        if opcode < len(OPCODE_TABLE):
            hook = getattr(state, 'trace_hook', None)
            if hook is not None:
                hook(state, tank, pc_before, opcode)
            try:
                OPCODE_TABLE[opcode](state, tank)
            except Exception as e:
                print(f'VM error: tank={tank.name} '
                      f'opcode=0x{opcode:02x} pc={tank.pc}: {e}')
        else:
            print(f'Opcode {opcode - 256 if opcode > 127 else opcode} '
                  f'tnk {i + 1} off 0x{tank.pc:x}')

    if tank.get_var('SHIELDUP'):
        burn_fuel(tank, state)

    if tank.get_var('FUELLEVEL'):
        scanner_ok = (tank.get_var('SCANDAMAGE') < 100
                      and tank.get_var('SCANANGLE'))
        chg = False
        if scanner_ok:
            chg = scanner_lock_calculation(state, tank)
        moved = process_movement(state, tank, i)
        # ``chg`` is stale when the scanner test fails (an original
        # bug, simexec.c:33-37), but so is the test below, so the stale
        # value never decides anything.
        if (chg or moved) and scanner_ok:
            update_scanner_distances(tank)

    return True


def _process_deaths(state):
    """simkill() (simkill.c): blow up every tank marked DEAD_HIT.

        for (simcur = 0; simcur < simcpu.numtank; simcur++) {
            curtnk = tnkptr[simcur];
            if (curtnk->tr_reg[R_ISDEAD] > DEAD_NO) {
                curtnk->tr_reg[R_ISDEAD] = DEAD_GONE;
                explode(simcur, (BYTE) -1);
                if (curtnk->tr_reg[R_FUELLEVEL]) {
                    ...book the tank out of the live counts...
                }
            }
        }

    A tank that already ran dry was booked out by usefuel and is not
    counted twice.
    """
    for tank in state.tanks:
        if tank.dead_state > DEAD_NO:
            tank.set_var('ISDEAD', DEAD_GONE)
            state.explode(tank, crater=True)
            if tank.get_var('FUELLEVEL'):
                state.book_out(tank)


def _advance_visual_events(state):
    """Decay queued visual events by one frame, dropping expired ones.

    Done once per ``run_one_tick`` call (not per spin) so the visual
    frame rate is consistent regardless of how many round-robin spins
    the inner loop took to find an active tank.
    """
    state.visual_events = [
        e for e in state.visual_events if e['frame'] < e['max_frames']
    ]
    for e in state.visual_events:
        e['frame'] += 1


def run_one_tick(state):
    """simexec() (simexec.c): run passes until some tank acted.

    Each pass bumps the stall timer, gives every tank its turn and
    flips simflip; after a pass in which a tank acted, simkill() sweeps
    the dead and the call returns. One call is one simidle() step of
    the game, after which the caller asks ``state.simover()``.
    """
    state.tick_count += 1
    for _ in range(_MAX_PASSES):
        state.stalltm += 1
        flag = False
        for i, tank in enumerate(state.tanks):
            if _run_tank_step(state, tank, i):
                flag = True
        if flag:
            _process_deaths(state)
        state.toggle_flag = not state.toggle_flag
        if flag:
            break

    _advance_visual_events(state)
