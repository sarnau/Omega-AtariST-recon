"""Low-level VM helpers shared by every opcode group.

These mirror the equivalent helpers in the original Ghidra-decompiled
SIM_opcode_processing() and adjacent functions in OMEGA.PRG.
"""

from omega_sim.config import TANK_CLASS_DAMAGE_REDUCTION, TILE_TO_TYPE
from omega_sim.sim import rng
from omega_sim.sim.tank import R_USER


# commons.h compass headings
DIR_N, DIR_NE, DIR_E, DIR_SE, DIR_S, DIR_SW, DIR_W, DIR_NW = range(8)
DIR_COUNT = 8
DIR_MASK = 7

# tnkrec.h
DMG_MAX = 100
DEAD_NO = 0
DEAD_HIT = 1
DEAD_GONE = -1

# tnkrec.h
VAR_SYS = 48
CY_LOCK = 5
FT_TANK = 0x80
FT_WHO = 15
LK_OBJECT = 0x10
LK_ENEMY = 0x20
LK_SHIFT = 4
SK_OBJECT, SK_ENEMY, SK_HQ, SK_OBSDIR, SK_OBSTANK, SK_OBSSCAN = range(1, 7)

# commons.h TT_TREES
_TT_TREES = 4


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
    """opval() (operand.c): one value operand.

        v = *simpc++;                       -- a signed BYTE
        if (v & 0x80) {
            v &= 0x7f;
            if (v >= VAR_SYS) v = curtnk->tr_reg[v - VAR_SYS];
            else              v = curtnk->tr_reg[R_USER + v];
        }

    A literal is 0..127. A register is read as the signed BYTE it is
    stored as (OBJTYPE/ENEMYTYPE after a tank sighting, FT_TANK | n,
    read negative). System operand n reaches tr_reg[n - 48] (0..79), a
    user operand tr_reg[66 + n]; see ``TankState.reg``.
    """
    b = read_byte(tank)
    if b & 0x80:
        idx = b & 0x7F
        if idx >= VAR_SYS:
            return tank.reg(idx - VAR_SYS)
        return tank.reg(R_USER + idx)
    return b


def write_var(tank, value):
    """Read a variable operand byte from p-code and ``opset`` it."""
    b = read_byte(tank)
    write_var_at(tank, b, value)


def write_var_at(tank, target_byte, value):
    """opset() (operand.c): store ``value`` clamped to 0..100.

        curtnk->tr_reg[R_USER + (reg & 31)] = val;

    The destination is always a user variable: a system-variable
    byte ``0x80 | (48 + k)`` lands in user variable ``(48 + k) & 31``.
    """
    tank.user_vars[target_byte & 31] = clamp(value, 0, 100)


# ---------------------------------------------------------------- teams

def is_enemy(tank, other):
    """doscan.c:127-130: ``!tkteams[simcur] || TEAMOF(t) != TEAMOF(simcur)``.

    A TEAM_NONE tank takes every other tank for an enemy; a team tank
    everything outside its team. (launscn.c:104-105 words it from the
    other side and agrees.)
    """
    return tank.team == 0 or other.team != tank.team


def is_ally(tank, other):
    """Same team, and a team at all (comlink.c:29-32)."""
    return tank.team != 0 and other.team == tank.team


# ---------------------------------------------------------------- fuel

# usefuel.c CLK_STEP: tkclock[] ticks per fuel check.
CLK_STEP = 3


def burn_fuel(tank, state=None):
    """usefuel() (usefuel.c:65-86), for the running tank.

        tkclock[simcur] -= CLK_STEP;
        if (tkclock[simcur] <= 0) {
            tkclock[simcur] = cpuspd[tr_part[PART_DRIVE]];
            if (tr_spcl[SI_MISER]) tkclock[simcur] <<= 1;
            fuel = FUELLEVEL - 1;
            if (fuel <= 0 && FUELLEVEL) {
                SHIELDUP = 0;
                simstat.tmlive[TEAMOF(simcur)]--;
                killist[numtank - numlive] = simcur;
                simstat.numlive--;
                fuel = 0;
            }
            INVSet(simcur, R_FUELLEVEL, fuel);
        }

    Running dry does NOT touch R_ISDEAD: the tank stays on its square
    (FM_TANK set), keeps running its program and can still be hit. It
    only leaves the live counts, which ``state.book_out`` keeps. The
    clock runs even when the tank is already empty.

    ``state`` is optional only for unit tests that use a bare tank;
    without it the live-count booking is skipped.
    """
    tank.fuel_cycle_weight -= CLK_STEP
    if tank.fuel_cycle_weight > 0:
        return

    tank.fuel_cycle_weight = tank._reset_fuel_cycle_weight()
    level = tank.get_var('FUELLEVEL')
    fuel = level - 1
    if fuel <= 0 and level:
        tank.set_var('SHIELDUP', 0)
        if state is not None:
            state.book_out(tank)
        fuel = 0
    tank.set_var('FUELLEVEL', clamp(fuel, 0, 100))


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


# ---------------------------------------------------------------- geometry

def dirto(y, x, ty, tx):
    """rand.c dirto(): heading from (y, x) to (ty, tx), signs only.

    Answers 1..8 with north as DIR_COUNT (8), and -1 for the same
    square. Callers mask it with DIR_MASK: turntnk.c turnxy and
    rotface.c rotxy through opturn/oprot (oprot.c ``dir &= DIR_MASK``),
    simthen.c facing/nfacing explicitly. Masked, north is 0 and the
    same square is 7.
    """
    if ty < y:
        if tx < x:
            return DIR_NW
        if tx > x:
            return DIR_NE
        return DIR_COUNT
    if ty > y:
        if tx < x:
            return DIR_SW
        if tx > x:
            return DIR_SE
        return DIR_S
    if tx < x:
        return DIR_W
    if tx > x:
        return DIR_E
    return -1


def calcdir(r, c, r2, c2):
    """cansee.c calcdir(): heading from (r, c) to (r2, c2), 0..7.

    Used by scnlock.c (lock tracking) and comlink.c (ALLYDIR,
    ALLYENEMYDIR). Same column gives N (also for the same square)
    or S when r < r2.
    """
    if c == c2:
        d = DIR_N
        if r < r2:
            d = DIR_S
    elif c < c2:
        d = DIR_E
        if r < r2:
            d += 1
        elif r > r2:
            d -= 1
    else:
        d = DIR_W
        if r < r2:
            d -= 1
        elif r > r2:
            d += 1
    return d


def cansee(state, r, c, r2, c2):
    """cansee.c cansee(): is the line from (r, c) to (r2, c2) clear?

    Steps with stpline; reaching (r2, c2) is a yes, a square with a
    tank on it or terrain of class TT_TREES or higher on the way is a
    no. The target square itself is never tested.
    """
    grid = state.battlefield.grid
    sr, sc = r, c
    while True:
        r, c = calc_line_to_destination(sr, sc, r, c, r2, c2)
        if r == r2 and c == c2:
            return True
        t = grid[r][c]
        if t & 0x80:
            return False
        if TILE_TO_TYPE[t] >= _TT_TREES:
            return False


def calc_distance(y1, x1, y2, x2):
    """Calculate distance between two points (max of dx, dy — Chebyshev)."""
    return max(abs(y2 - y1), abs(x2 - x1))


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
    """tnkhurt() (usefuel.c:88-101).

        amt >>= clsred[tr_part[PART_CLASS] - 1];
        amt = rand(amt) + 1;
        amt = min(DMG_MAX, amt + INVGet(tank, reg));
        INVSet(tank, reg, amt);
        if (amt >= DMG_MAX && (reg == R_INTDAMAGE || reg == R_ARMORDAMAGE)
            && !INVGet(tank, R_ISDEAD))
            INVSet(tank, R_ISDEAD, DEAD_HIT);

    ``rand(n)`` is 0..n-1 and 0 for n <= 1, so the hit adds 1..amt.
    """
    tank = state.tanks[tank_index]
    cls = tank.tank_class
    if cls >= 1:
        amt = max_damage >> TANK_CLASS_DAMAGE_REDUCTION[cls - 1]
    else:
        # clsred[-1] is cpuadj[10] = -20 (operand.c); a 68000 shift
        # count is taken mod 64, so a class-0 hull shifts by 44.
        amt = 0
    amt = rng.rand(amt) + 1
    amt = min(DMG_MAX, amt + tank.get_var(var_name))
    tank.set_var(var_name, clamp(amt, 0, DMG_MAX))
    if (amt >= DMG_MAX and var_name in ('INTDAMAGE', 'ARMORDAMAGE')
            and not tank.get_var('ISDEAD')):
        tank.set_var('ISDEAD', DEAD_HIT)
