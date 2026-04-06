"""Low-level VM helpers shared by every opcode group.

These mirror the equivalent helpers in the original Ghidra-decompiled
SIM_opcode_processing() and adjacent functions in OMEGA.PRG.
"""

import random

from omega_sim.config import (
    DIR_DY, DIR_DX,
    SPECIAL_ENERGY_MISER,
    TANK_CLASS_DAMAGE_REDUCTION,
)


# ---------------------------------------------------------------- arithmetic

def clamp(val, lo, hi):
    return max(lo, min(hi, val))


# ---------------------------------------------------------------- p-code IO

def read_byte(tank):
    """Read next p-code byte and advance PC."""
    if tank.pc >= len(tank.pcode):
        tank.pc = 0  # wrap around
    b = tank.pcode[tank.pc]
    tank.pc += 1
    return b


def read_var_or_value(tank):
    """Read next operand: bit 7 set = variable reference, clear = literal value."""
    b = read_byte(tank)
    if b & 0x80:
        idx = b & 0x7F
        if idx >= 0x30:
            return tank.vars[idx - 0x30]
        return tank.vars[idx]  # user variable
    return b


def write_var(tank, value):
    """Read a variable index from p-code and write a value to it."""
    b = read_byte(tank)
    idx = b & 0x7F
    if idx >= 0x30:
        tank.vars[idx - 0x30] = clamp(value, 0, 100)
    else:
        tank.vars[idx] = clamp(value, 0, 100)


# ---------------------------------------------------------------- fuel

def burn_fuel(tank):
    """Consume one fuel cycle. Energy Miser halves consumption."""
    if tank.get_var('FUELLEVEL') <= 0:
        return
    if tank.special_items[SPECIAL_ENERGY_MISER]:
        if random.randint(0, 1) == 0:
            return
    fuel = tank.get_var('FUELLEVEL')
    if fuel > 0:
        tank.set_var('FUELLEVEL', fuel - 1)


# ---------------------------------------------------------------- branching

def do_branch(tank, condition):
    """Handle If...Then branching. Reads 2-byte target from p-code.

    Bit 15 of first byte: 1 = Branch To (jump), 0 = Do (gosub).
    Target = lower 14 bits.
    """
    hi = read_byte(tank)
    lo = read_byte(tank)
    target = ((hi & 0x3F) << 8) | lo
    is_branch = bool(hi & 0x80)

    if condition:
        if is_branch:
            tank.pc = target
        else:
            if len(tank.call_stack) < 8:
                tank.call_stack.append(tank.pc)
            tank.pc = target


# CCL comparison operators (used by op_if_var_cmp_*)
COMPARE_OPS = {
    0: lambda a, b: a == b,   # =
    1: lambda a, b: a != b,   # <>
    2: lambda a, b: a < b,    # <
    3: lambda a, b: a > b,    # >
    4: lambda a, b: a >= b,   # >=
    5: lambda a, b: a <= b,   # <=
}


# ---------------------------------------------------------------- geometry

def calc_direction_to(from_y, from_x, to_y, to_x):
    """Calculate the best 8-way direction from one point to another."""
    dy = to_y - from_y
    dx = to_x - from_x
    if dy == 0 and dx == 0:
        return 0
    best_dir = 0
    best_dot = -999999
    for d in range(8):
        dot = DIR_DY[d] * dy + DIR_DX[d] * dx
        if dot > best_dot:
            best_dot = dot
            best_dir = d
    return best_dir


def calc_distance(y1, x1, y2, x2):
    """Calculate distance between two points (max of dx, dy — Chebyshev)."""
    return max(abs(y2 - y1), abs(x2 - x1))


def step_toward(cur_y, cur_x, dest_y, dest_x):
    """Move one step toward destination using a Bresenham-like algorithm."""
    dy = dest_y - cur_y
    dx = dest_x - cur_x
    new_y, new_x = cur_y, cur_x
    if abs(dy) >= abs(dx):
        if dy != 0:
            new_y += 1 if dy > 0 else -1
            if dx != 0:
                step = abs(dx) / abs(dy)
                if step >= 0.5:
                    new_x += 1 if dx > 0 else -1
        elif dx != 0:
            new_x += 1 if dx > 0 else -1
    else:
        new_x += 1 if dx > 0 else -1
        if dy != 0:
            step = abs(dy) / abs(dx)
            if step >= 0.5:
                new_y += 1 if dy > 0 else -1
    return clamp(new_y, 0, 63), clamp(new_x, 0, 63)


# ---------------------------------------------------------------- damage

def apply_damage(state, tank_index, var_name, max_damage):
    """Apply random damage to a tank's subsystem with class-based reduction."""
    tank = state.tanks[tank_index]
    reduction = TANK_CLASS_DAMAGE_REDUCTION[tank.tank_class]
    effective_max = max_damage >> reduction if reduction > 0 else max_damage
    actual = random.randint(0, max(0, effective_max))
    current = tank.get_var(var_name)
    new_val = min(100, current + actual)
    tank.set_var(var_name, new_val)
    if new_val >= 100 and var_name in ('INTDAMAGE', 'ARMORDAMAGE'):
        tank.set_var('ISDEAD', 1)
