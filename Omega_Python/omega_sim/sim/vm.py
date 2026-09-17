"""P-code virtual machine for the CCL bytecode interpreter.

Top-level shell that wires together the per-tick simulation loop. The
opcode handlers themselves live in :mod:`omega_sim.sim.opcodes`.

Direct translation of SIM_opcode_processing() and related functions
from the Ghidra decompilation of OMEGA.PRG.
"""

from omega_sim.config import OBJECT_TYPE_TREE, SPECIAL_ACCELERATOR
from omega_sim.sim.opcodes._helpers import (
    DEAD_GONE, DEAD_NO, burn_fuel, calc_line_to_destination, calcdir,
    read_byte,
)
from omega_sim.sim.opcodes.movement import process_movement
from omega_sim.sim.opcodes.table import OPCODE_TABLE


__all__ = ['OPCODE_TABLE', 'run_one_tick']


# (X_var, Y_var, DIST_var) triples that the original game's
# SIM_tank_update_scanner_vars refreshes every tick. For each entry,
# if Y is non-zero (meaning the tank has actually scanned something
# of this kind) the DIST var is recomputed live as the Chebyshev
# distance from the current tank position to the stored (X, Y). This
# is what makes tank scripts that wait for ENEMYDIST to change actually
# work — without it, ENEMYDIST is the value at the time of the last
# scan opcode and never updates as the tank moves.
_SCANNER_TRACKED_VARS = (
    ('OBJX',     'OBJY',     'OBJDIST'),
    ('ENEMYX',   'ENEMYY',   'ENEMYDIST'),
    ('OBSTACLEX','OBSTACLEY','OBSTACLEDIST'),
    ('ALLYX',    'ALLYY',    'ALLYDIST'),
    ('ENEMYHQX', 'ENEMYHQY', 'ENEMYHQDIST'),
    ('COPYX',    'COPYY',    'COPYDIST'),
)


def update_scanner_distances(tank):
    """Refresh all scanner-tracked DIST variables for ``tank``.

    Mirrors ``SIM_tank_update_scanner_vars`` from OMEGA.PRG (decomp
    line 16063). Called every tick once per alive tank, after movement
    has been processed. Without this, ENEMYDIST and friends only get
    set at scan time, so any CCL script that loops waiting for the
    distance to change (the OGRE 'wait for closer enemy' inner loop is
    a representative example) will hang because the value never moves.
    """
    tx = tank.get_var('TANKX')
    ty = tank.get_var('TANKY')
    for x_var, y_var, dist_var in _SCANNER_TRACKED_VARS:
        y = tank.get_var(y_var)
        if y == 0:
            tank.set_var(dist_var, 0)
            continue
        x = tank.get_var(x_var)
        tank.set_var(dist_var, max(abs(ty - y), abs(tx - x)))


def scanner_lock_calculation(state, tank):
    """Auto-track a held scanner lock toward its target.

    Direct port of ``SIM_tank_scanner_calculation`` from OMEGA.PRG
    (decomp line 15871). Called every tick once per alive tank, before
    ``process_movement``. Returns True if the lock was actively updated
    this tick (which gates the scanner-distance refresh below, mirroring
    the canonical ``movementFlag | scannerDetectionFlag`` test at
    decomp line 16254).

    LOCKEDSTATE encoding (see ``op_lock_scanner`` for the full table):

      0x00         no lock — return False
      bit 4 set    LOST_LOCK marker — clear and return False
      0x20..0x2F   enemy tank lock; low nibble = target tank index
      else         object lock; we treat as no-op (the canonical
                   refreshes OBJTYPE in place but we don't track tile
                   ownership precisely enough for that to be useful)

    For an enemy tank lock with a live target that is still in line
    of sight, this updates ENEMYX/ENEMYY to the target's CURRENT
    position and rotates SCANDIR to face it. This is what makes a
    tank that fired ``Scan; Lock; Loop { FireAtEnemy }`` actually
    track the enemy as it moves — without the auto-tracker, the
    enemy position is whatever it was at the time of the last
    explicit Scan, so the tank shoots at thin air.
    """
    locked = tank.get_var('LOCKEDSTATE')
    if locked == 0:
        return False
    if locked & 0x10:
        # LOST_LOCK marker — drop the lock unconditionally.
        tank.set_var('LOCKEDSTATE', 0)
        return False
    if (locked >> 4) != 2:
        # Object lock or unknown high nibble. Object locks would
        # auto-refresh OBJTYPE/OBJX/OBJY in the canonical, but our
        # OBJTYPE storage doesn't carry the tile-ownership data the
        # canonical relies on, so we leave them in place.
        return False

    # Enemy tank lock — low nibble is the target tank index.
    target_idx = locked & 0x0F
    if target_idx >= len(state.tanks):
        tank.set_var('LOCKEDSTATE', 0)
        return False

    # The canonical (decomp line 15895) gates the update on
    # ``ENEMYTYPE != 0 && !ISDEAD`` — i.e. the locker still has a
    # valid scan record AND the target is alive. Either condition
    # failing drops the lock.
    target = state.tanks[target_idx]
    if target.is_dead or tank.get_var('ENEMYTYPE') == 0:
        tank.set_var('LOCKEDSTATE', 0)
        return False

    # Line-of-sight check: walk the line from this tank to the target
    # using the same Bresenham step the projectile path uses (so the
    # auto-tracker can never report LOS that the weapon couldn't
    # actually exploit). If anything blocks before reaching the target
    # tile we drop the lock.
    src_y = tank.get_var('TANKY')
    src_x = tank.get_var('TANKX')
    dst_y = target.get_var('TANKY')
    dst_x = target.get_var('TANKX')

    los_y, los_x = src_y, src_x
    blocked = False
    for _step in range(64):
        new_y, new_x = calc_line_to_destination(
            src_y, src_x, los_y, los_x, dst_y, dst_x,
        )
        if (new_y, new_x) == (los_y, los_x):
            break
        los_y, los_x = new_y, new_x
        if (los_y, los_x) == (dst_y, dst_x):
            break
        if state.battlefield.get_type(los_y, los_x) >= OBJECT_TYPE_TREE:
            # Battlefield.get_type already returns 7 (cybertank) for any
            # tank-flagged tile, so a separate is_occupied_by_tank check
            # would be unreachable here.
            blocked = True
            break

    if blocked:
        tank.set_var('LOCKEDSTATE', 0)
        return False

    # LOS clear — refresh enemy position and scanner facing.
    tank.set_var('ENEMYX', dst_x)
    tank.set_var('ENEMYY', dst_y)
    tank.set_var('SCANDIR', calcdir(src_y, src_x, dst_y, dst_x))  # scnlock.c:168
    return True


def _run_tank_step(state, tank, i):
    """Run one round-robin step for ``tank``. Returns True if it acted.

    Encapsulates the per-tank body of the canonical
    ``SIM_opcode_processing`` round-robin (decomp line 16223 onward):
    accelerator gating, cycle countdown, opcode dispatch, shield burn,
    and movement+scanner refresh. Returning False means the tank either
    is dead, was skipped by the accelerator toggle, or just decremented
    its ``needed_cycles`` debt — none of which counts as "an opcode
    executed this round" for the outer ``run_one_tick`` spin loop.
    """
    # simexec.c:137 skips a tank whose R_ISDEAD is non-zero, so a tank
    # hit to death (DEAD_HIT) earlier in this pass does not run again.
    if tank.is_dead:
        return False

    # Accelerator: skip alternating rounds unless cycle debt < 11
    if state.toggle_flag:
        if not (tank.special_items[SPECIAL_ACCELERATOR]
                and tank.needed_cycles < 11):
            return False

    if tank.needed_cycles > 0:
        tank.needed_cycles -= 1
        return False

    # Only execute opcode if not still moving toward destination
    if (tank.get_var('TANKY') == tank.get_var('TANKDESTY') and
            tank.get_var('TANKX') == tank.get_var('TANKDESTX')):
        pc_before = tank.pc
        opcode = read_byte(tank)
        # ``read_byte`` always returns 0..255; bytes >= len(table)
        # are invalid p-code (the table covers 0x00..0x6B exactly,
        # validated at import time in opcodes/table.py).
        if opcode < len(OPCODE_TABLE):
            # Optional trace hook used by omega_sim.tools.trace.VmTracer.
            # Non-None only when a debugging tool has explicitly wired
            # it up, so the overhead on normal runs is one getattr per
            # dispatched opcode (cheaper than a dict lookup because
            # ``state`` does not usually carry the attribute).
            hook = getattr(state, 'trace_hook', None)
            if hook is not None:
                hook(state, tank, pc_before, opcode)
            try:
                OPCODE_TABLE[opcode](state, tank)
            except Exception as e:
                print(f'VM error: tank={tank.name} '
                      f'opcode=0x{opcode:02x} pc={tank.pc}: {e}')
        else:
            print(f'Invalid opcode 0x{opcode:02x} '
                  f'in {tank.name} at pc={tank.pc - 1}')
            tank.pc = 0  # reset

    # Shield fuel drain
    if tank.shield_up:
        burn_fuel(tank, state)

    # Process movement. Refresh scanner distance vars ONLY if the tank
    # actually moved this tick. The canonical SIM_opcode_processing
    # (decomp line 16249-16257) only calls SIM_tank_update_scanner_vars
    # when ``movementFlag | scanner_lock_flag`` is true — NOT
    # unconditionally. An earlier version of this loop refreshed every
    # tick, which stomped on OBSTACLEDIST=0 (freshly cleared by DETECT
    # OBSTRUCTION) with a stale distance to the obstacle's last-known
    # (X, Y), causing scripts that pair DETECT + IF OBSTRUCTED to loop
    # forever even when the path was actually clear. EIDOLON got stuck
    # at (46, 48) firing NW at a phantom obstacle for exactly this
    # reason.
    moved = False
    scanner_updated = False
    if tank.get_var('FUELLEVEL') > 0:
        # Auto-track any held scanner lock BEFORE process_movement, so
        # the locked enemy's position is fresh by the time the tank
        # reads ENEMYX/ENEMYY for its next opcode. Mirrors
        # SIM_opcode_processing decomp line 16251.
        if (tank.get_var('SCANDAMAGE') < 100
                and tank.get_var('SCANANGLE') != 0):
            scanner_updated = scanner_lock_calculation(state, tank)
        moved = process_movement(state, tank, i)
    if ((moved or scanner_updated)
            and tank.get_var('SCANDAMAGE') < 100
            and tank.get_var('SCANANGLE') != 0):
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
    """Process opcodes until at least one tank actually does something.

    Direct translation of SIM_opcode_processing() from OMEGA.PRG
    (decomp line 16212). The canonical function is:

        exitFlag = false
        while !exitFlag:
            for each tank:
                if dead OR (toggleFlag AND not accelerator-eligible): skip
                if neededCPUCycles < 1:
                    exitFlag = true     # at least one opcode this round
                    if at destination:
                        execute opcode at currentPC
                    if shield up: burn_fuel
                    if fuel > 0:
                        process_movement
                        update_scanner_vars (per-tick distance refresh)
                else:
                    neededCPUCycles -= 1
            toggleFlag = !toggleFlag

    The outer ``while !exitFlag`` means a single ``run_one_tick`` call
    keeps spinning the round-robin (decrementing every tank's
    ``needed_cycles``) until at least one tank executes an opcode.
    Without this, when every tank had ``needed_cycles > 0`` (which is
    most of the time during multi-cycle actions like turn or move) we
    consumed a wall-clock tick without anything happening, so each
    visible frame skipped over many idle cycles instead of advancing
    the simulation.
    """
    state.idle_counter += 1
    state.tick_count += 1

    # Spin until at least one tank executes an opcode this call.
    # Bound the loop generously so a hung simulation can't lock up
    # the whole renderer.
    for _spin in range(4096):
        any_action = False
        for i, tank in enumerate(state.tanks):
            if _run_tank_step(state, tank, i):
                any_action = True

        # simexec.c calls simkill() only after a pass in which some
        # tank ran (``if (flag)``).
        if any_action:
            _process_deaths(state)
        state.toggle_flag = not state.toggle_flag

        if any_action:
            break

    _advance_visual_events(state)
