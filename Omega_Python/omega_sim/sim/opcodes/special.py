"""Special-item opcodes: shield, repair, launcher, jammer, CommLink, key.

Several of these are intentionally simplified — see the per-opcode notes.
"""

import random

from omega_sim.config import (
    SPECIAL_SHIELD,
)
from omega_sim.sim.opcodes._helpers import (
    calc_distance, read_byte, read_var_or_value,
)


# ================================================================
# SHIELD
# ================================================================

def op_raise_shield(state, tank):
    """0x14: Raise defense shield."""
    if tank.special_items[SPECIAL_SHIELD]:
        tank.shield_up = True
    tank.needed_cycles = 10


def op_lower_shield(state, tank):
    """0x15: Lower defense shield."""
    tank.shield_up = False
    tank.needed_cycles = 5


# ================================================================
# REPAIR
# ================================================================

def _repair(tank, var_name):
    """Apply one repair charge to a subsystem."""
    if tank.get_var('KITSLEFT') > 0:
        current = tank.get_var(var_name)
        if current > 0:
            tank.set_var(var_name, max(0, current - random.randint(10, 30)))
            tank.set_var('KITSLEFT', tank.get_var('KITSLEFT') - 1)
    tank.needed_cycles = 60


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

    The jammer effect itself (preventing enemy scans) is deferred.
    """
    tank.needed_cycles = 8


# ================================================================
# COMMLINK (stubbed — multi-tank coordination is a follow-up slice)
# ================================================================

def op_commlink_on(state, tank):
    """0x46: Switch CommLink on."""
    pass


def op_commlink_off(state, tank):
    """0x47: Switch CommLink off."""
    pass


def op_transmit_code(state, tank):
    """0x48: Transmit code to team."""
    _ = read_var_or_value(tank)  # consume the code byte


def op_copy_commlink_data(state, tank):
    """0x49: Copy CommLink data from ally."""
    pass


def op_clear_commlink_data(state, tank):
    """0x4A: Clear CommLink data."""
    pass


# ================================================================
# KEYBOARD
# ================================================================

def op_key_pressed(state, tank):
    """0x4B: If key is pressed then branch (manual control).

    Always False in headless simulator mode.
    """
    _ = read_byte(tank)  # consume key code
    from omega_sim.sim.opcodes._helpers import do_branch
    do_branch(tank, False)
