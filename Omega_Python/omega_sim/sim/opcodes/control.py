"""Control flow, variable assignment, and miscellaneous opcodes."""

import random

from omega_sim.sim.opcodes._helpers import (
    calc_distance, read_byte, read_var_or_value, write_var,
)


# ================================================================
# VARIABLE ASSIGNMENT
# ================================================================

def op_set_var(state, tank):
    """0x34: Set var = value."""
    val = read_var_or_value(tank)
    write_var(tank, val)


def op_set_var_plus(state, tank):
    """0x36: Set var = varA + varB."""
    a = read_var_or_value(tank)
    b = read_var_or_value(tank)
    write_var(tank, (a + b) & 0xFF)


def op_set_var_minus(state, tank):
    """0x37: Set var = varA - varB."""
    a = read_var_or_value(tank)
    b = read_var_or_value(tank)
    write_var(tank, max(0, a - b))


# ================================================================
# BRANCHES / SUBROUTINES
# ================================================================

def op_branch_to(state, tank):
    """0x40: Branch to label (unconditional jump)."""
    hi = read_byte(tank)
    lo = read_byte(tank)
    target = ((hi & 0x3F) << 8) | lo
    tank.pc = target


def op_do_gosub(state, tank):
    """0x41: Do/Gosub — call subroutine."""
    hi = read_byte(tank)
    lo = read_byte(tank)
    target = ((hi & 0x3F) << 8) | lo
    if len(tank.call_stack) < 8:
        tank.call_stack.append(tank.pc)
    tank.pc = target


def op_resume(state, tank):
    """0x42: Resume/Return from subroutine."""
    if tank.call_stack:
        tank.pc = tank.call_stack.pop()


def op_goto(state, tank):
    """0x50: Goto (same as branch_to)."""
    op_branch_to(state, tank)


def op_gosub(state, tank):
    """0x51: Gosub (same as do_gosub)."""
    op_do_gosub(state, tank)


# ================================================================
# RANDOM + DISTANCE
# ================================================================

def op_get_random(state, tank):
    """0x68: Get random value 0-99."""
    tank.set_var('RANDOMNUM', random.randint(0, 99))


def op_get_random_to(state, tank):
    """0x69: Get random value 0-N."""
    n = read_var_or_value(tank)
    tank.set_var('RANDOMNUM', random.randint(0, max(0, n)))


def op_get_distance(state, tank):
    """0x6A: Get distance to X,Y coordinates."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    dist = calc_distance(tank.get_var('TANKY'), tank.get_var('TANKX'), y, x)
    tank.set_var('XYDIST', dist)


# ================================================================
# DEBUG / SELF
# ================================================================

def op_self_destruct(state, tank):
    """0x43: Self-destruct the cybertank."""
    tank.set_var('ISDEAD', 1)
    tank.is_dead = True


def op_beep(state, tank):
    """0x44: Beep (no audio in this implementation)."""
    pass


def op_break(state, tank):
    """0x45: Debugger breakpoint (no-op)."""
    pass


def op_nop(state, tank):
    """0x00: No operation."""
    pass
