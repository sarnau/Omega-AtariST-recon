"""Special-item opcodes: shield, repair, launcher, jammer, CommLink, key.

movshld.c (shield), repair.c/repops.c (repair), launscn.c (launcher),
jamscan.c (jammer), comlink.c and fireops.c comclr/comcpy (CommLink),
ifkey.c keyeq (IF LAST KEY PRESSED = k).
"""


from omega_sim.config import (
    SPECIAL_COMMLINK, SPECIAL_JAMMER, SPECIAL_LAUNCHER, SPECIAL_SHIELD,
)
from omega_sim.sim import rng
from omega_sim.sim.opcodes._helpers import (
    CY_JAM, CY_REMOTE, FT_TANK, FT_WHO, R_ALLYX, R_ENEMYDIST, R_ENEMYHQX,
    R_ENEMYHQY, R_ENEMYTYPE, R_ENEMYX, R_ENEMYY, R_ISDEAD, R_REMOTESLEFT,
    R_SCANLOCK, R_SCANMODE, R_TANKX, R_TANKY, SK_ENEMY,
    burn_fuel, calcdir, clamp, do_branch, read_byte, read_var_or_value,
    tnkdist,
)

# tnkrec.h
R_ALLYY, R_ALLYDIR, R_ALLYENEMYX, R_ALLYENEMYY, R_ALLYENEMYDIR = 30, 32, 33, 34, 36
R_ALLYCODE = 39
R_COPYNUM = 46
R_ALLYNUM = 47
R_COPYX = 48
R_COPYCODE = 56


# ================================================================
# SHIELD
# ================================================================

def op_raise_shield(state, tank):
    """Opcode 77: Raise defense shield.

    raishld() (movshld.c:228-235):
        usefuel();
        if (tr_spcl[SI_SHIELD] && tr_reg[R_FUELLEVEL]) {
            tr_reg[R_SHIELDUP] = 1;
            tr_wait = CY_RAISE;         /* 10 */
        }

    Fuel always burns; the cycle cost and shield raise only apply
    when the special item is equipped and there's fuel left.
    """
    burn_fuel(tank, state)
    if tank.special_items[SPECIAL_SHIELD] and tank.get_var('FUELLEVEL') > 0:
        tank.shield_up = True
        tank.needed_cycles = 10


def op_lower_shield(state, tank):
    """Opcode 78: Lower defense shield.

    lowshld() (movshld.c:85-92):
        usefuel();
        if (tr_spcl[SI_SHIELD]) {
            tr_reg[R_SHIELDUP] = 0;
            tr_wait = CY_LOWER;         /* 5 */
        }

    Fuel always burns; lowering and the 5-cycle cost only apply when
    the Shield special is equipped (no FUELLEVEL gate, unlike RAISE).
    """
    burn_fuel(tank, state)
    if tank.special_items[SPECIAL_SHIELD]:
        tank.shield_up = False
        tank.needed_cycles = 5


# ================================================================
# REPAIR
# ================================================================

def _repair(state, tank, var_name):
    """Apply one repair charge to a subsystem.

    repair() (repair.c:100-115):
        if (n = tr_reg[R_KITSLEFT]) {
            tr_reg[R_KITSLEFT] = n - 1;   /* before the damage check */
            if (n = tr_reg[reg]) {
                tr_reg[reg] = max(0,
                    n - rand(KIT_ROLL) - rand(KIT_ROLL) - KIT_BASE);
                tr_wait = CY_REPAIR;      /* 60 */
                usefuel();                /* 2 fuel */
                usefuel();
            }
        }

    KIT_ROLL is 16 and KIT_BASE 5, so two rand(16) rolls in [0, 15]
    plus the constant give a damage reduction in [5, 35] with a
    triangular-ish distribution. The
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
    # repair.c:108-109: n - rand(KIT_ROLL) - rand(KIT_ROLL) - KIT_BASE
    tank.set_var(var_name,
                 max(0, current - rng.rand(16) - rng.rand(16) - 5))
    tank.needed_cycles = 60
    burn_fuel(tank, state)
    burn_fuel(tank, state)


def op_repair_treads(state, tank):
    """Opcode 83: Repair treads."""
    _repair(state, tank, 'TREADDAMAGE')


def op_repair_scanner(state, tank):
    """Opcode 84: Repair scanner."""
    _repair(state, tank, 'SCANDAMAGE')


def op_repair_internal(state, tank):
    """Opcode 81: Repair internal damage."""
    _repair(state, tank, 'INTDAMAGE')


def op_repair_armor(state, tank):
    """Opcode 82: Repair armor damage."""
    _repair(state, tank, 'ARMORDAMAGE')


def op_repair_weapon(state, tank):
    """Opcode 85: Repair weapon damage."""
    _repair(state, tank, 'WEAPDAMAGE')


# ================================================================
# REMOTE LAUNCHER
# ================================================================

def op_launch_remote(state, tank):
    """OP_LAUNCH (35) -- launscn.c launscn().

        usefuel();
        if (tr_spcl[SI_LAUNCHER] && R_REMOTESLEFT) {
            R_REMOTESLEFT--;
            tank = best = x = y = 0;
            for (i = 0; i < numtank; i++)
                if (!INVGet(i, R_ISDEAD) && i != simcur
                    && (tkteams[i] == 0 || TEAMOF(i) != TEAMOF(simcur))) {
                    dx = abs(INVGet(tank, R_TANKX) - TANKX);
                    dy = abs(INVGet(tank, R_TANKY) - TANKY);
                    dist = max(dx, dy);
                    if (dist < best || best == 0) {
                        tank = i; best = dist;
                        x = INVGet(tank, R_TANKX); y = INVGet(tank, R_TANKY);
                    }
                }
            R_SCANMODE = SK_ENEMY; tr_wait = CY_REMOTE;
            ENEMYX = x; ENEMYY = y; ENEMYDIST = best;
            ENEMYTYPE = best ? (tank | FT_TANK) : 0;
        }

    The original measures the distance to ``tank`` -- the tank chosen
    so far, starting with tank 0 -- and not to ``i``; that is kept.
    Nothing is charged when nothing is launched.
    """
    burn_fuel(tank, state)
    if not (tank.special_items[SPECIAL_LAUNCHER]
            and tank.reg(R_REMOTESLEFT)):
        return
    reg = tank.vars
    reg[R_REMOTESLEFT] = (tank.reg(R_REMOTESLEFT) - 1) & 0xFF
    tanks = state.tanks
    simcur = tank.index
    me_x = tank.reg(R_TANKX)
    me_y = tank.reg(R_TANKY)
    chosen = best = x = y = 0
    for i, other in enumerate(tanks):
        if (not other.reg(R_ISDEAD) and i != simcur
                and (other.tkteams == 0 or other.team != tank.team)):
            dx = abs(tanks[chosen].reg(R_TANKX) - me_x)
            dy = abs(tanks[chosen].reg(R_TANKY) - me_y)
            dist = max(dx, dy)
            if dist < best or best == 0:
                chosen = i
                best = dist
                x = tanks[chosen].reg(R_TANKX)
                y = tanks[chosen].reg(R_TANKY)
    reg[R_SCANMODE] = SK_ENEMY
    tank.needed_cycles = CY_REMOTE
    reg[R_ENEMYX] = x & 0xFF
    reg[R_ENEMYY] = y & 0xFF
    reg[R_ENEMYDIST] = best & 0xFF
    reg[R_ENEMYTYPE] = (chosen | FT_TANK) if best else 0


# ================================================================
# JAMMER
# ================================================================

def op_jam_scanner(state, tank):
    """OP_JAM (33) -- jamscan.c jamscan().

        usefuel();
        if (tr_spcl[SI_JAMMER]) {
            for (i = 0; i < numtank; i++)
                if ((INVGet(i, R_SCANLOCK) & FT_WHO) == simcur)
                    INVSet(i, R_SCANLOCK, 0);
            R_SCANLOCK = 0;
            tr_wait = CY_JAM;
        }

    Every roster slot is asked, dead tanks and the jammer itself
    included, and only the low nibble is compared: a terrain lock
    (class | FT_TANK) whose class equals our number is cleared too.
    """
    burn_fuel(tank, state)
    if not tank.special_items[SPECIAL_JAMMER]:
        return
    simcur = tank.index
    for other in state.tanks:
        if (other.reg(R_SCANLOCK) & FT_WHO) == simcur:
            other.vars[R_SCANLOCK] = 0
    tank.vars[R_SCANLOCK] = 0
    tank.needed_cycles = CY_JAM


# ================================================================
# COMMLINK -- comlink.c, fireops.c comclr/comcpy
# ================================================================
#
# None of these loads tr_wait: each costs the one pass every opcode
# costs. R_COMMLINK (register 64, ``TankState.commlink``) is set for
# every team tank by batlset.c:109-114.


def op_commlink_on(state, tank):
    """OP_COMMON (87) -- comlink.c comon()."""
    if tank.special_items[SPECIAL_COMMLINK]:
        tank.commlink = 1


def op_commlink_off(state, tank):
    """OP_COMMOFF (61) -- comlink.c comoff()."""
    if tank.special_items[SPECIAL_COMMLINK]:
        tank.commlink = 0


def op_transmit_code(state, tank):
    """OP_TRANSMIT (86) -- comlink.c transmit().

        code = opval();
        if (tr_spcl[SI_COMMLINK] && R_COMMLINK && tkteams[simcur])
            for (i = 0; i < numtank; i++)
                if (i != simcur && tkteams[simcur]
                    && TEAMOF(i) == TEAMOF(simcur)
                    && INVGet(i, R_COMMLINK) && !INVGet(i, R_ISDEAD)
                    && tnkptr[i]->tr_spcl[SI_COMMLINK]) {
                    INVSet(i, R_ALLYX, TANKX);
                    INVSet(i, R_ALLYY, TANKY);
                    INVSet(i, R_ALLYDIR, calcdir(its square, our square));
                    INVSet(i, R_ALLYENEMYX, ENEMYX);
                    INVSet(i, R_ALLYENEMYY, ENEMYY);
                    INVSet(i, R_ALLYENEMYDIR, calcdir(its square, ENEMYY/X));
                    if (ENEMYHQX) { INVSet(i, R_ENEMYHQX/Y, ...); }
                    INVSet(i, R_ALLYCODE, code);
                    INVSet(i, R_ALLYNUM, PLACEOF(simcur));
                    tnkdist(i);
                }

    INVSet clamps every value to 0..100. The receiver's distances
    (ALLYDIST, ALLYENEMYDIST, ENEMYHQDIST and the rest) come from
    tnkdist().
    """
    code = read_var_or_value(tank)
    if not (tank.special_items[SPECIAL_COMMLINK] and tank.commlink
            and tank.tkteams):
        return
    simcur = tank.index
    tx = tank.reg(R_TANKX)
    ty = tank.reg(R_TANKY)
    ex = tank.reg(R_ENEMYX)
    ey = tank.reg(R_ENEMYY)
    for i, other in enumerate(state.tanks):
        if (i != simcur and other.team == tank.team
                and other.commlink and not other.reg(R_ISDEAD)
                and other.special_items[SPECIAL_COMMLINK]):
            oy = other.reg(R_TANKY)
            ox = other.reg(R_TANKX)
            _invset(other, R_ALLYX, tx)
            _invset(other, R_ALLYY, ty)
            _invset(other, R_ALLYDIR, calcdir(oy, ox, ty, tx))
            _invset(other, R_ALLYENEMYX, ex)
            _invset(other, R_ALLYENEMYY, ey)
            _invset(other, R_ALLYENEMYDIR, calcdir(oy, ox, ey, ex))
            if tank.reg(R_ENEMYHQX):
                _invset(other, R_ENEMYHQX, tank.reg(R_ENEMYHQX))
                _invset(other, R_ENEMYHQY, tank.reg(R_ENEMYHQY))
            _invset(other, R_ALLYCODE, code)
            _invset(other, R_ALLYNUM, tank.placeof)
            tnkdist(other)


def _invset(tank, r, v):
    """invget.c INVSet(): store ``v`` clamped to 0..100."""
    tank.vars[r] = clamp(v, 0, 100)


def op_copy_commlink_data(state, tank):
    """OP_COPYDATA (62) -- fireops.c comcpy().

        if (tr_spcl[SI_COMMLINK]) {
            for (i = 0; i < 8; i++) tr_reg[R_COPYX + i] = tr_reg[R_ALLYX + i];
            R_COPYCODE = R_ALLYCODE;
            R_COPYNUM = R_ALLYNUM;
        }
    """
    if not tank.special_items[SPECIAL_COMMLINK]:
        return
    reg = tank.vars
    for i in range(8):
        reg[R_COPYX + i] = reg[R_ALLYX + i]
    reg[R_COPYCODE] = reg[R_ALLYCODE]
    reg[R_COPYNUM] = reg[R_ALLYNUM]


def op_clear_commlink_data(state, tank):
    """OP_COMMCLEAR (88) -- fireops.c comclr().

        if (tr_spcl[SI_COMMLINK])
            for (i = 0; i < 10; i++) tr_reg[R_ALLYX + i] = 0;

    Ten registers, 29..38: the eight ALLY registers and, as the
    original has it, KITSLEFT and REMOTESLEFT. ALLYCODE (39) stays.
    """
    if not tank.special_items[SPECIAL_COMMLINK]:
        return
    for i in range(10):
        tank.vars[R_ALLYX + i] = 0


# ================================================================
# KEYBOARD -- ifkey.c
# ================================================================

def _toupper(c):
    """tolower.c toupper()."""
    return c - 32 if ord('a') <= c <= ord('z') else c


def op_key_pressed(state, tank):
    """OP_IFKEYEQ (94) -- ifkey.c keyeq().

        c = *simpc++ & 127;
        if (toupper(simstat.simkey) == toupper(c)) {
            simstat.simkey = 0;
            simthen((BYTE) -1);
        } else
            simthen(0);

    simkey is 0 with no key waiting, so a key byte of 0 (or 0x80)
    matches it.
    """
    c = read_byte(tank) & 127
    if _toupper(state.simkey) == _toupper(c):
        state.simkey = 0
        do_branch(tank, True)
    else:
        do_branch(tank, False)
