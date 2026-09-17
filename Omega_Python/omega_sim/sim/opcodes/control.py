"""Control flow, variable assignment, and miscellaneous opcodes."""


from omega_sim.sim import rng
from omega_sim.sim.opcodes._helpers import (
    DEAD_HIT, _do_push, calc_distance, read_byte, read_var_or_value,
    write_var, write_var_at,
)


# ================================================================
# VARIABLE ASSIGNMENT
# ================================================================
#
# CRITICAL: NEW_SYN.DAT lists these opcodes with the target operand
# FIRST, then the source operand(s). The byte stream for
# ``UserVar5 = UserVar5 + 1`` is:
#
#     0x36                target_byte=0x85 source_byte=0x85 value_byte=0x01
#     ^opcode             ^target var5    ^source var5    ^literal 1
#
# An earlier version of these handlers swapped the order, reading the
# target byte first via read_var_or_value() (which dereferenced it as
# a value) and the value byte last via write_var() (which interpreted
# it as a target index). The result was that ``Set var = expr`` wrote
# garbage into a totally unrelated variable, and ``UserVar5 += 1``
# never incremented UserVar5 — which made every campaign tank's
# scan-search loop run forever and the tanks stand still on the map.

def op_set_var(state, tank):
    """Opcode 52: {ASSIGNABLE} = {VARNUM}  (asgops.c opasgn).

    Bytes: ``target_byte source_byte``. The value is opval()'s signed
    register read; opset clamps it to 0..100 and always stores to user
    variable ``target & 31``.
    """
    target_byte = read_byte(tank)
    val = read_var_or_value(tank)
    write_var_at(tank, target_byte, val)


def op_set_var_plus(state, tank):
    """Opcode 54: {ASSIGNABLE} = {VAR} + {VARNUM}.

    Bytes: ``target_byte source_byte value_byte``.
    """
    target_byte = read_byte(tank)
    source = read_var_or_value(tank)
    value = read_var_or_value(tank)
    write_var_at(tank, target_byte, source + value)   # asgops.c opadd


def op_set_var_minus(state, tank):
    """Opcode 55: {ASSIGNABLE} = {VAR} - {VARNUM}.

    Bytes: ``target_byte source_byte value_byte``.
    """
    target_byte = read_byte(tank)
    source = read_var_or_value(tank)
    value = read_var_or_value(tank)
    write_var_at(tank, target_byte, source - value)   # asgops.c opsub


# ================================================================
# BRANCHES / SUBROUTINES
# ================================================================

def op_branch_to(state, tank):
    """Opcode 49: BRANCH TO {LABEL}.

    Mirrors SIM_OPCODE_31_GOTO from OMEGA.PRG (decomp line 14425):

        destAddr = read_label()
        if (destAddr & 0x8000) == 0:
            PC = pcode + destAddr   # plain jump
        else:
            SIM_OPCODE_DO(destAddr)  # push and jump

    Bit 15 of the encoded label decides whether to push the return
    address onto the call stack. The actual jump target is the
    lower 15 bits of the label.
    """
    hi = read_byte(tank)
    lo = read_byte(tank)
    target = ((hi & 0x7F) << 8) | lo
    if hi & 0x80:
        _do_push(tank)
    tank.pc = target


def op_do_gosub(state, tank):
    """Opcode 50: DO {LABEL}.

    Mirrors SIM_OPCODE_32_DO (decomp line 14413): unconditionally
    pushes the return address (with circular ring overflow) and
    jumps to the lower 15 bits of the label.
    """
    hi = read_byte(tank)
    lo = read_byte(tank)
    target = ((hi & 0x7F) << 8) | lo
    _do_push(tank)
    tank.pc = target


def op_resume(state, tank):
    """Opcode 51: RESUME -- repops.c opret(): pop and return; nothing at depth 0."""
    if tank.call_stack:
        tank.pc = tank.call_stack.pop()


def op_end(state, tank):
    """Opcode 0: OP_END -- rotscn.c opresum().

        if (curtnk->tr_depth) opret();
        else simpc = curtnk->tr_mem;

    At the end of the main program (depth 0) the program starts over.
    """
    if tank.call_stack:
        tank.pc = tank.call_stack.pop()
    else:
        tank.pc = 0


def op_goto(state, tank):
    """Not an opcode: alias for branch_to."""
    op_branch_to(state, tank)


def op_gosub(state, tank):
    """Not an opcode: alias for do_gosub."""
    op_do_gosub(state, tank)


# ================================================================
# RANDOM + DISTANCE
# ================================================================

def op_get_random(state, tank):
    """Opcode 104: Get random value 1-99.

    Mirrors SIM_OPCODE_68_GET_RANDOM:

        RANDOMNUM = rand_value(99) + 1

    ``rand_value(n)`` returns [0, n-1] (proven from the m68k at
    0x25972: it divides a masked 30-bit LCG output into ``n`` buckets),
    so ``rand_value(99)`` is [0, 98] and ``RANDOMNUM`` is [1, 99] — NOT
    [1, 100]. The binary's "1-100 random" is a one-short quirk in the
    original; the manual's ``If RandomNum > 50`` therefore splits 50/49
    rather than exactly 50/50. We reproduce the binary, not the manual.
    An earlier impl used ``randint(1, 100)`` which can return 100, a
    value the original never produces.
    """
    tank.set_var('RANDOMNUM', rng.rand(99) + 1)  # fireops.c:350


def op_get_random_to(state, tank):
    """Opcode 105: Get random value 1-N.

    Mirrors SIM_OPCODE_69_GET_RANDOM_TO:

        N = read_operand()
        RANDOMNUM = rand_value(N) + 1

    With ``rand_value(N)`` in [0, N-1], ``RANDOMNUM`` is [1, N]. For
    N < 2 the binary's ``rand_value`` returns 0, so RANDOMNUM is 1.
    An earlier impl used ``n + 1`` as the upper bound, returning one
    value too high (the original never produces N+1).
    """
    n = read_var_or_value(tank)
    tank.set_var('RANDOMNUM', rng.rand(n) + 1)  # fireops.c:358


def op_get_distance(state, tank):
    """Opcode 89: Get distance to X,Y coordinates."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    dist = calc_distance(tank.get_var('TANKY'), tank.get_var('TANKX'), y, x)
    tank.set_var('XYDIST', dist)


# ================================================================
# DEBUG / SELF
# ================================================================

def op_self_destruct(state, tank):
    """Opcode 4: Self-destruct the cybertank.

    scnfor.c selfdst(): ``if (!R_ISDEAD) R_ISDEAD = DEAD_HIT;``. That is
    all; simkill() blows the tank up at the end of the pass.
    """
    if not tank.get_var('ISDEAD'):
        tank.set_var('ISDEAD', DEAD_HIT)


def op_beep(state, tank):
    """Opcode 106: Beep (no audio in this implementation)."""
    pass


def op_break(state, tank):
    """Opcode 107: Debugger breakpoint (no-op)."""
    pass


def op_nop(state, tank):
    """Not an opcode: No operation."""
    pass
