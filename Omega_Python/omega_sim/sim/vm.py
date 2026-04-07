"""P-code virtual machine for the CCL bytecode interpreter.

Top-level shell that wires together the per-tick simulation loop. The
opcode handlers themselves live in :mod:`omega_sim.sim.opcodes`.

Direct translation of SIM_opcode_processing() and related functions
from the Ghidra decompilation of OMEGA.PRG.
"""

from omega_sim.config import SPECIAL_ACCELERATOR
from omega_sim.sim.opcodes._helpers import burn_fuel, read_byte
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


def _update_scanner_distances(tank):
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

    # Spin until at least one tank executes an opcode this call.
    # Bound the loop generously so a hung simulation can't lock up
    # the whole renderer.
    for _spin in range(4096):
        any_action = False
        for i, tank in enumerate(state.tanks):
            if tank.is_dead:
                continue

            # Accelerator: skip alternating rounds unless cycle debt < 11
            if state.toggle_flag:
                if not (tank.special_items[SPECIAL_ACCELERATOR]
                        and tank.needed_cycles < 11):
                    continue

            if tank.needed_cycles > 0:
                tank.needed_cycles -= 1
                continue

            any_action = True

            # Only execute opcode if not still moving toward destination
            if (tank.get_var('TANKY') == tank.get_var('TANKDESTY') and
                    tank.get_var('TANKX') == tank.get_var('TANKDESTX')):
                opcode = read_byte(tank)
                if 0 <= opcode <= 0x6B:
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
                burn_fuel(tank)

            # Process movement. Refresh scanner distance vars ONLY if
            # the tank actually moved this tick. The canonical
            # SIM_opcode_processing (decomp line 16249-16257) only
            # calls SIM_tank_update_scanner_vars when
            # ``movementFlag | scanner_lock_flag`` is true — NOT
            # unconditionally. An earlier version of this loop
            # refreshed every tick, which stomped on OBSTACLEDIST=0
            # (freshly cleared by DETECT OBSTRUCTION) with a stale
            # distance to the obstacle's last-known (X, Y), causing
            # scripts that pair DETECT + IF OBSTRUCTED to loop
            # forever even when the path was actually clear. EIDOLON
            # got stuck at (46, 48) firing NW at a phantom obstacle
            # for exactly this reason.
            moved = False
            if tank.get_var('FUELLEVEL') > 0:
                moved = process_movement(state, tank, i)
            if (moved
                    and tank.get_var('SCANDAMAGE') < 100
                    and tank.get_var('SCANANGLE') != 0):
                _update_scanner_distances(tank)

        # Process deaths after each round
        for tank in state.tanks:
            if tank.get_var('ISDEAD') and not tank.is_dead:
                tank.is_dead = True
                state.active_count -= 1
                state.battlefield.clear_tank_flag(tank.get_var('TANKY'),
                                                  tank.get_var('TANKX'))
                state.add_visual_event('explosion',
                                       tank.get_var('TANKX'),
                                       tank.get_var('TANKY'))

        state.toggle_flag = not state.toggle_flag

        if any_action:
            break

    # Decay visual events. Done once per call (not per spin) so the
    # visual frame rate is consistent regardless of how many spins
    # the inner loop took to find an active tank.
    state.visual_events = [
        e for e in state.visual_events if e['frame'] < e['max_frames']
    ]
    for e in state.visual_events:
        e['frame'] += 1
