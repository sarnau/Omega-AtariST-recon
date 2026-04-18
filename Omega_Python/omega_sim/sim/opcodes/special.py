"""Special-item opcodes: shield, repair, launcher, jammer, CommLink, key.

Several of these are intentionally simplified — see the per-opcode notes.
"""

import random

from omega_sim.config import (
    SPECIAL_COMMLINK, SPECIAL_JAMMER, SPECIAL_SHIELD,
)
from omega_sim.sim.opcodes._helpers import (
    burn_fuel, calc_direction_to, calc_distance, do_branch, read_byte,
    read_var_or_value,
)


# ================================================================
# SHIELD
# ================================================================

def op_raise_shield(state, tank):
    """0x4D: Raise defense shield.

    Mirrors SIM_OPCODE_4D_RAISE_SHIELD (decomp ~line 14600):
        burn_fuel_cycle()
        if (Shield && FUELLEVEL > 0):
            SHIELDUP = true
            neededCPUCycles = 10

    Fuel always burns; the cycle cost and shield raise only apply
    when the special item is equipped and there's fuel left.
    """
    burn_fuel(tank)
    if tank.special_items[SPECIAL_SHIELD] and tank.get_var('FUELLEVEL') > 0:
        tank.shield_up = True
        tank.needed_cycles = 10


def op_lower_shield(state, tank):
    """0x4E: Lower defense shield.

    Mirrors SIM_OPCODE_4E_LOWER_SHIELD (decomp ~line 14620):
        burn_fuel_cycle()
        if (Shield):
            SHIELDUP = false
            neededCPUCycles = 5

    Fuel always burns; lowering and the 5-cycle cost only apply when
    the Shield special is equipped (no FUELLEVEL gate).
    """
    burn_fuel(tank)
    if tank.special_items[SPECIAL_SHIELD]:
        tank.shield_up = False
        tank.needed_cycles = 5


# ================================================================
# REPAIR
# ================================================================

def _repair(tank, var_name):
    """Apply one repair charge to a subsystem.

    Mirrors SIM_tank_repair (decomp ~line 13800):
        if (KITSLEFT == 0): return
        KITSLEFT -= 1                # decremented BEFORE the damage check
        cur = vars[varIndex]
        if (cur != 0):
            v = cur - rand_value(16) - rand_value(16) - 5
            vars[varIndex] = max(0, v)
            neededCPUCycles = 60
            burn_fuel_cycle()        # 2 fuel
            burn_fuel_cycle()

    Two random rolls in [0, 15] plus a constant -5 give a damage
    reduction in [5, 35] with a triangular-ish distribution. The
    cycle cost and 2-fuel-burn only apply when an actual repair
    happened (kit available AND subsystem damaged).
    """
    if tank.get_var('KITSLEFT') == 0:
        return
    # Decrement the kit count even if the subsystem is at 0 — that
    # matches the binary: KITSLEFT goes down on every attempt, the
    # repair just no-ops if there's nothing to fix.
    tank.set_var('KITSLEFT', tank.get_var('KITSLEFT') - 1)
    current = tank.get_var(var_name)
    if current == 0:
        return
    reduction = random.randint(0, 15) + random.randint(0, 15) + 5
    tank.set_var(var_name, max(0, current - reduction))
    tank.needed_cycles = 60
    burn_fuel(tank)
    burn_fuel(tank)


def op_repair_treads(state, tank):
    """0x16: Repair treads."""
    _repair(tank, 'TREADDAMAGE')


def op_repair_scanner(state, tank):
    """0x4C: Repair scanner."""
    _repair(tank, 'SCANDAMAGE')


def op_repair_internal(state, tank):
    """0x4D: Repair internal damage."""
    _repair(tank, 'INTDAMAGE')


def op_repair_armor(state, tank):
    """0x4E: Repair armor damage."""
    _repair(tank, 'ARMORDAMAGE')


def op_repair_weapon(state, tank):
    """0x4F: Repair weapon damage."""
    _repair(tank, 'WEAPDAMAGE')


# ================================================================
# REMOTE LAUNCHER
# ================================================================

def op_launch_remote(state, tank):
    """0x19: Launch remote scanner."""
    if tank.get_var('REMOTESLEFT') > 0:
        tank.set_var('REMOTESLEFT', tank.get_var('REMOTESLEFT') - 1)
        tank_y = tank.get_var('TANKY')
        tank_x = tank.get_var('TANKX')
        best_dist = 999
        for other in state.tanks:
            if other.is_dead or other.team == tank.team:
                continue
            d = calc_distance(tank_y, tank_x, other.get_var('TANKY'), other.get_var('TANKX'))
            if d < best_dist:
                best_dist = d
                tank.set_var('ENEMYX', other.get_var('TANKX'))
                tank.set_var('ENEMYY', other.get_var('TANKY'))
                tank.set_var('ENEMYDIST', d)
    tank.needed_cycles = 15


# ================================================================
# JAMMER
# ================================================================

def op_jam_scanner(state, tank):
    """0x21: Jam enemy scanner signal.

    Requires the Jammer special item. Forces every alive enemy tank
    that currently holds a scanner lock on us to drop that lock by
    zeroing their ``LOCKEDSTATE``. Per the manual (ii-22):

        "The Jammer will automatically unlock all enemy cybertank
        scanners which have locked onto your cybertank. A Listener
        device need not be installed for the Jammer to function."

    Only enemy-tank locks (``LOCK_IS_ENEMY``, ``(state >> 4) == 2``)
    targeted at us are broken — object locks and locks on other
    tanks are left alone. Canonical cycle cost is 8.
    """
    tank.needed_cycles = 8
    if not tank.special_items[SPECIAL_JAMMER]:
        return
    self_idx = tank.get_var('TANKNUM')
    for other in state.tanks:
        if other is tank or other.is_dead:
            continue
        if other.team == tank.team:
            continue
        locked = other.get_var('LOCKEDSTATE')
        if (locked >> 4) == 2 and (locked & 0x0F) == self_idx:
            other.set_var('LOCKEDSTATE', 0)


# ================================================================
# COMMLINK
# ================================================================
#
# Ally coordination. The CommLink special item has to be equipped for
# any of these opcodes to have a visible effect; without it the tank
# still executes the opcode but nothing is read or written.
#
# State lives on ``SimState``:
#   - ``commlink_enabled``: set of tank indices with CommLink currently on
#   - ``broadcast_codes``:  dict tank_idx → last value passed to
#                          Transmit Code N
#
# Semantics (per the CCL manual):
#   Switch CommLink On / Off  — toggles broadcasting
#   Transmit Code N           — writes N to this tank's broadcast slot
#   Copy Data From Ally       — finds the nearest alive friendly tank
#                               with CommLink on and copies its position,
#                               last scanned enemy, and broadcast code
#                               into this tank's ALLY* system variables
#   Clear CommLink Data       — zeros this tank's ALLY* variables
#
# ``tank.get_var('TANKNUM')`` is this tank's index within
# ``state.tanks`` (set in ``TankState._init_vars``).


def _tank_index(tank):
    return tank.get_var('TANKNUM')


def op_commlink_on(state, tank):
    """0x46: Switch CommLink on."""
    if tank.special_items[SPECIAL_COMMLINK]:
        state.commlink_enabled.add(_tank_index(tank))
    tank.needed_cycles = 1


def op_commlink_off(state, tank):
    """0x47: Switch CommLink off."""
    state.commlink_enabled.discard(_tank_index(tank))
    tank.needed_cycles = 1


def op_transmit_code(state, tank):
    """0x48: Transmit code to team."""
    code = read_var_or_value(tank)
    if tank.special_items[SPECIAL_COMMLINK]:
        state.broadcast_codes[_tank_index(tank)] = code & 0xFF
    tank.needed_cycles = 1


def op_copy_commlink_data(state, tank):
    """0x49: Copy CommLink data from ally.

    Pulls the nearest alive friendly tank (same team, CommLink enabled,
    not self) and mirrors its position, last-scanned enemy, and
    broadcast code into this tank's ALLY* system variables. Does
    nothing if there is no eligible ally.
    """
    tank.needed_cycles = 1
    if not tank.special_items[SPECIAL_COMMLINK]:
        return
    ally_idx, ally = state.nearest_ally_with_commlink(tank)
    if ally is None:
        return

    ay = ally.get_var('TANKY')
    ax = ally.get_var('TANKX')
    tank_y = tank.get_var('TANKY')
    tank_x = tank.get_var('TANKX')

    tank.set_var('ALLYX', ax)
    tank.set_var('ALLYY', ay)
    tank.set_var('ALLYDIST', calc_distance(tank_y, tank_x, ay, ax))
    tank.set_var('ALLYDIR', calc_direction_to(tank_y, tank_x, ay, ax))
    tank.set_var('ALLYNUM', ally_idx & 0xFF)
    tank.set_var('ALLYCODE', state.broadcast_codes.get(ally_idx, 0) & 0xFF)

    # Mirror the ally's most recent scan target.
    ey = ally.get_var('ENEMYY')
    ex = ally.get_var('ENEMYX')
    edist = ally.get_var('ENEMYDIST')
    tank.set_var('ALLYENEMYX', ex)
    tank.set_var('ALLYENEMYY', ey)
    tank.set_var('ALLYENEMYDIST', edist)
    if edist > 0:
        tank.set_var('ALLYENEMYDIR', calc_direction_to(ay, ax, ey, ex))
    else:
        tank.set_var('ALLYENEMYDIR', 0)


def op_clear_commlink_data(state, tank):
    """0x4A: Clear CommLink data.

    Zeros all ALLY* system variables for this tank. This does not
    affect other tanks or disable this tank's own broadcast — use
    op_commlink_off for that.
    """
    for var in ('ALLYX', 'ALLYY', 'ALLYDIST', 'ALLYDIR',
                'ALLYENEMYX', 'ALLYENEMYY', 'ALLYENEMYDIST', 'ALLYENEMYDIR',
                'ALLYCODE', 'ALLYNUM'):
        tank.set_var(var, 0)
    tank.needed_cycles = 1


# ================================================================
# KEYBOARD
# ================================================================

def op_key_pressed(state, tank):
    """0x4B: If key is pressed then branch (manual control).

    Always False in headless simulator mode.
    """
    _ = read_byte(tank)  # consume key code
    do_branch(tank, False)
