"""Movement and turning opcodes, plus the per-tick movement processor.

Mirrors SIM_tank_process_move and the move/turn opcode handlers in OMEGA.PRG.
"""

import random

from omega_sim.config import (
    DIR_DY, DIR_DX,
    OBJECT_TYPE_TREE, OBJECT_TYPE_HOUSES_HQ, OBJECT_TYPE_BUILDINGS,
    OBJECT_TYPE_WATER, OBJECT_TYPE_CRATER,
    TANK_CLASS_CAN_SWIM, TANK_CLASS_CPU_CYCLES,
)
from omega_sim.sim.opcodes._helpers import (
    apply_damage, burn_fuel, calc_direction_to, clamp,
    read_var_or_value,
)


def step_toward(cur_y, cur_x, dest_y, dest_x):
    """Move one step toward destination using the 8-direction step.

    Mirrors ``SIM_tank_calc_movement`` from OMEGA.PRG (decomp line 13741).
    Used by per-tick movement only. Projectile tracing uses
    ``calc_line_to_destination`` instead.
    """
    new_y = cur_y
    new_x = cur_x
    if cur_y < dest_y:
        new_y += 1
    elif dest_y < cur_y:
        new_y -= 1
    if cur_x < dest_x:
        new_x += 1
    elif dest_x < cur_x:
        new_x -= 1
    return clamp(new_y, 0, 63), clamp(new_x, 0, 63)


# ================================================================
# PER-TICK MOVEMENT
# ================================================================

def process_movement(state, tank, tank_index):
    """Process one step of tank movement toward destination.

    Direct translation of SIM_tank_process_move from Ghidra.
    Returns True if position changed.
    """
    cur_y = tank.get_var('TANKY')
    cur_x = tank.get_var('TANKX')
    dest_y = tank.get_var('TANKDESTY')
    dest_x = tank.get_var('TANKDESTX')

    if cur_y == dest_y and cur_x == dest_x:
        return False

    # Can't move with destroyed treads or no drive system
    if tank.get_var('TREADDAMAGE') >= 100 or tank.drive_system == 0:
        tank.set_var('TANKDESTX', cur_x)
        tank.set_var('TANKDESTY', cur_y)
        return False

    new_y, new_x = step_toward(cur_y, cur_x, dest_y, dest_x)

    burn_fuel(tank)
    burn_fuel(tank)
    state.idle_counter = 0

    # Movement CPU cost = 40 + class modifier + drive weight
    tank.needed_cycles = 40 + TANK_CLASS_CPU_CYCLES[tank.tank_class]

    # Tank-tank collision
    if state.battlefield.is_occupied_by_tank(new_y, new_x):
        apply_damage(state, tank_index, 'ARMORDAMAGE', 3)
        apply_damage(state, tank_index, 'INTDAMAGE', 2)
        apply_damage(state, tank_index, 'TREADDAMAGE', 1)
        other_idx = state.find_tank_at(new_y, new_x)
        if other_idx >= 0:
            apply_damage(state, other_idx, 'ARMORDAMAGE', 7)
            apply_damage(state, other_idx, 'INTDAMAGE', 4)
            apply_damage(state, other_idx, 'TREADDAMAGE', 2)
        tank.set_var('TANKDESTX', cur_x)
        tank.set_var('TANKDESTY', cur_y)
        return False

    tile_type = state.battlefield.get_type(new_y, new_x)

    if tile_type == OBJECT_TYPE_WATER:
        if not TANK_CLASS_CAN_SWIM[tank.tank_class]:
            apply_damage(state, tank_index, 'ARMORDAMAGE', 2)
            apply_damage(state, tank_index, 'INTDAMAGE', 25)
            apply_damage(state, tank_index, 'TREADDAMAGE', 4)
    elif tile_type == OBJECT_TYPE_CRATER:
        pass  # collision sound only
    elif tile_type == OBJECT_TYPE_TREE:
        apply_damage(state, tank_index, 'ARMORDAMAGE', 5)
        apply_damage(state, tank_index, 'INTDAMAGE', 2)
        apply_damage(state, tank_index, 'TREADDAMAGE', 3)
        if random.randint(0, 3) == 0:  # 25% chance of stopping
            tank.set_var('TANKDESTX', cur_x)
            tank.set_var('TANKDESTY', cur_y)
            return False
        state.battlefield.crush_tree(new_y, new_x)
    elif tile_type == OBJECT_TYPE_HOUSES_HQ:
        apply_damage(state, tank_index, 'ARMORDAMAGE', 3)
        apply_damage(state, tank_index, 'INTDAMAGE', 2)
        apply_damage(state, tank_index, 'TREADDAMAGE', 2)
        if random.randint(0, 3) == 0:
            tank.set_var('TANKDESTX', cur_x)
            tank.set_var('TANKDESTY', cur_y)
            return False
        state.battlefield.destroy_tile(new_y, new_x)
    elif tile_type == OBJECT_TYPE_BUILDINGS:
        apply_damage(state, tank_index, 'ARMORDAMAGE', 9)
        apply_damage(state, tank_index, 'INTDAMAGE', 7)
        apply_damage(state, tank_index, 'TREADDAMAGE', 6)
        apply_damage(state, tank_index, 'SCANDAMAGE', 3)
        apply_damage(state, tank_index, 'WEAPDAMAGE', 3)
        tank.set_var('TANKDESTX', cur_x)
        tank.set_var('TANKDESTY', cur_y)
        return False

    state.battlefield.clear_tank_flag(cur_y, cur_x)
    state.battlefield.set_tank_flag(new_y, new_x)
    tank.set_var('TANKX', new_x)
    tank.set_var('TANKY', new_y)
    return True


# ================================================================
# MOVEMENT OPCODES
# ================================================================

def op_move_forward(state, tank):
    """0x01: Move tank forward N hectometers."""
    distance = read_var_or_value(tank)
    direction = tank.get_var('TANKDIR')
    dest_y = clamp(tank.get_var('TANKY') + DIR_DY[direction] * distance, 0, 63)
    dest_x = clamp(tank.get_var('TANKX') + DIR_DX[direction] * distance, 0, 63)
    tank.set_var('TANKDESTY', dest_y)
    tank.set_var('TANKDESTX', dest_x)
    tank.needed_cycles = 40


def op_move_backward(state, tank):
    """0x02: Move tank backward N hectometers."""
    distance = read_var_or_value(tank)
    direction = (tank.get_var('TANKDIR') + 4) % 8  # reverse direction
    dest_y = clamp(tank.get_var('TANKY') + DIR_DY[direction] * distance, 0, 63)
    dest_x = clamp(tank.get_var('TANKX') + DIR_DX[direction] * distance, 0, 63)
    tank.set_var('TANKDESTY', dest_y)
    tank.set_var('TANKDESTX', dest_x)
    tank.needed_cycles = 40


# ================================================================
# TURNING OPCODES
# ================================================================

def op_turn_tank_left(state, tank):
    """0x0A: Turn tank left N positions."""
    n = read_var_or_value(tank)
    tank.set_var('TANKDIR', (tank.get_var('TANKDIR') - n) % 8)
    tank.needed_cycles = 16


def op_turn_tank_right(state, tank):
    """0x24/variant: Turn tank right N positions."""
    n = read_var_or_value(tank)
    tank.set_var('TANKDIR', (tank.get_var('TANKDIR') + n) % 8)
    tank.needed_cycles = 16


def op_turn_to_direction(state, tank):
    """0x25/variant: Turn tank to specific direction."""
    direction = read_var_or_value(tank)
    tank.set_var('TANKDIR', direction % 8)
    tank.needed_cycles = 16


def op_turn_to_xy(state, tank):
    """0x26: Turn tank to face coordinates."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'), y, x)
    tank.set_var('TANKDIR', d)
    tank.needed_cycles = 16


def op_turn_to_face_enemy_hq(state, tank):
    """0x0B: Turn tank to face enemy HQ."""
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYHQY'), tank.get_var('ENEMYHQX'))
    tank.set_var('TANKDIR', d)
    tank.needed_cycles = 16


def op_turn_to_face_enemy_tank(state, tank):
    """0x0C: Turn tank to face last scanned enemy."""
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYY'), tank.get_var('ENEMYX'))
    tank.set_var('TANKDIR', d)
    tank.needed_cycles = 16


def op_align_tank_with_scanner(state, tank):
    """0x2E: Align tank direction with scanner direction."""
    tank.set_var('TANKDIR', tank.get_var('SCANDIR'))
    tank.needed_cycles = 16
