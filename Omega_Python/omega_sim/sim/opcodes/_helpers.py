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
    """Read next operand: bit 7 set = variable reference, clear = literal value.

    The encoded variable index is split between two banks:

    - ``idx >= 0x30`` is a system variable (read from ``tank.vars``
      at the canonical SYSVAR index ``idx - 0x30 + 0x00``... actually,
      stored at ``idx - 0x30`` because our SYSVAR table starts at 0).
    - ``idx <  0x30`` is a user variable (read from ``tank.user_vars``).

    User and system variables are SEPARATE storage in the original
    game — the byte stream ``0x86`` means user var 6, which is NOT
    the same memory cell as system variable OBJY (also at sysvar
    index 6). An earlier version of this helper collapsed them
    together, which made every CCL script that used both UserVar0..F
    and the equivalent system vars walk on each other.
    """
    b = read_byte(tank)
    if b & 0x80:
        idx = b & 0x7F
        if idx >= 0x30:
            return tank.vars[idx - 0x30]
        return tank.user_vars[idx]
    return b


def write_var(tank, value):
    """Read a variable index from p-code and write a value to it."""
    b = read_byte(tank)
    write_var_at(tank, b, value)


def write_var_at(tank, target_byte, value):
    """Write ``value`` into the variable named by ``target_byte``.

    See ``read_var_or_value`` for the user/system var split. Both
    banks clamp writes to [0, 100] to match the original game's
    INVSet which range-checks before storing.
    """
    idx = target_byte & 0x7F
    clamped = clamp(value, 0, 100)
    if idx >= 0x30:
        tank.vars[idx - 0x30] = clamped
    else:
        tank.user_vars[idx] = clamped


# ---------------------------------------------------------------- fuel

def burn_fuel(tank):
    """Consume one fuel cycle.

    Mirrors SIM_tank_burn_fuel_cycle from OMEGA.PRG (decomp line 13610):

        weight -= 3
        if weight < 1:
            weight = drive_system_weight_table[driveSystem]
            if Energy Miser: weight <<= 1
            FUELLEVEL -= 1

    The per-tank ``fuel_cycle_weight`` counter (initialized in
    TankState) decrements by 3 every call. Only when it drops below 1
    does the actual FUELLEVEL go down by 1. This makes fuel drain
    proportional to the drive system's weight value (1/95..1/159 per
    burn_fuel call), which is roughly 30-50x slower than the earlier
    implementation that burned 1 fuel per call.
    """
    if tank.get_var('FUELLEVEL') <= 0:
        return

    tank.fuel_cycle_weight -= 3
    if tank.fuel_cycle_weight >= 1:
        return

    tank.fuel_cycle_weight = tank._reset_fuel_cycle_weight()
    fuel = tank.get_var('FUELLEVEL')
    if fuel > 0:
        new_fuel = fuel - 1
        tank.set_var('FUELLEVEL', new_fuel)
        if new_fuel <= 0:
            # Out of fuel: shield drops, tank effectively dead.
            tank.set_var('SHIELDUP', 0)


# ---------------------------------------------------------------- branching

def do_branch(tank, condition):
    """Handle If...Then branching. Reads 2-byte label from p-code.

    Mirrors SIM_OPCODE_IF -> SIM_OPCODE_31_GOTO in OMEGA.PRG (decomp
    line 14442-14452 / 14425-14438):

      if (cond == false) PC += 2  // skip label, no jump
      else { SIM_OPCODE_31_GOTO(); }

    SIM_OPCODE_31_GOTO reads the 16-bit label and inspects bit 15:

      if ((destAddr & 0x8000) == 0) PC = pcode + destAddr;  // jump
      else SIM_OPCODE_DO(destAddr);                          // push+jump

    Bit 15 set therefore means 'push the return address onto the
    call stack, then jump' (DO semantics). Bit 15 clear means
    'unconditional jump, no stack push' (goto). The actual jump
    target is the lower 15 bits.

    The CCL keyword names in source/disassembly are NOT a reliable
    guide to which semantic is in effect — they're just decoration.
    The canonical runtime is bit-15-driven and our impl now matches.
    """
    hi = read_byte(tank)
    lo = read_byte(tank)
    target = ((hi & 0x7F) << 8) | lo
    push_return = bool(hi & 0x80)

    if condition:
        if push_return:
            _do_push(tank)
        tank.pc = target


def _do_push(tank):
    """Push the current PC onto the call stack.

    Mirrors SIM_OPCODE_DO from OMEGA.PRG (decomp line 14397):

        if (stackIndex < 8) stackIndex += 1
        else memmove(stack+1, stack, 0x20)   // shift everything down
        stack[stackIndex - 1] = currentPC

    When the stack is full, the canonical implementation rotates it:
    the oldest entry is dropped and the new return address is written
    at the top. The earlier impl just dropped pushes when full, which
    quietly broke any tank script that relied on more than 8 pending
    returns staying live.
    """
    if len(tank.call_stack) >= 8:
        tank.call_stack.pop(0)  # drop oldest
    tank.call_stack.append(tank.pc)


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
    """Move one step toward destination using the 8-direction step.

    Mirrors ``SIM_tank_calc_movement`` from OMEGA.PRG (decomp line 13741).
    Used for tank movement (process_movement). NOT used for projectile
    tracing — fire_weapon uses ``calc_line_to_destination`` instead.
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


def calc_line_to_destination(start_y, start_x, mid_y, mid_x, end_y, end_x):
    """Advance ``(mid_y, mid_x)`` one tile along the line to ``(end_y, end_x)``.

    Direct port of ``SIM_tank_calc_line_to_destination`` from OMEGA.PRG
    (decomp line 13761). The function takes the current mid-point and
    computes the next position one tile closer to the end, along the
    straight line from start to end. Used by fire_weapon for projectile
    path tracing — projectiles fly in straight lines, not along the
    8-direction step grid that movement uses.

    Returns the new ``(mid_y, mid_x)`` tuple.
    """
    dy = abs(start_y - end_y)
    dx = abs(start_x - end_x)
    if dy < dx:
        delta = abs(mid_x - end_x)
        if delta != 0:
            delta -= 1
            if start_x < end_x:
                mid_x = end_x - delta
            else:
                mid_x = end_x + delta
            dxn = (delta * dy + (dx >> 1)) // dx
            if start_y < end_y:
                mid_y = end_y - dxn
            else:
                mid_y = end_y + dxn
    else:
        delta = abs(mid_y - end_y)
        if delta != 0:
            delta -= 1
            if start_y < end_y:
                mid_y = end_y - delta
            else:
                mid_y = end_y + delta
            dyn = (delta * dx + (dy >> 1)) // dy if dy != 0 else 0
            if start_x < end_x:
                mid_x = end_x - dyn
            else:
                mid_x = end_x + dyn
    return mid_y, mid_x


# ---------------------------------------------------------------- damage

def apply_damage(state, tank_index, var_name, max_damage):
    """Apply random damage to a tank's subsystem with class-based reduction.

    Mirrors ``SIM_tank_specific_damage`` from OMEGA.PRG (decomp line
    13641). Note the ``+ 1`` in the original — the new damage value is
    ``current + random(reduced_max) + 1``, not ``current + random(...)``.
    Without the +1 every weapon dealt slightly less damage than the
    real game, which especially mattered for low-damage hits where
    the random roll often returned 0.
    """
    tank = state.tanks[tank_index]
    reduction = TANK_CLASS_DAMAGE_REDUCTION[tank.tank_class]
    effective_max = max_damage >> reduction if reduction > 0 else max_damage
    actual = random.randint(0, max(0, effective_max))
    current = tank.get_var(var_name)
    new_val = min(100, current + actual + 1)
    tank.set_var(var_name, new_val)
    if new_val >= 100 and var_name in ('INTDAMAGE', 'ARMORDAMAGE'):
        tank.set_var('ISDEAD', 1)
