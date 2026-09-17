"""Branch conditionals (every ``If ... Then`` opcode)."""

from omega_sim.config import (
    SPECIAL_LISTENER, WEAPON_MAX_RANGE,
)
from omega_sim.sim.opcodes._helpers import (
    DIR_MASK, DMG_MAX, FT_WHO, R_ENEMYDIST, R_ENEMYHQDIST, R_ISDEAD,
    R_OBJDIST, R_OBJX, R_OBJY, R_OBSTACLEX, R_OBSTACLEY, R_SCANDAMAGE,
    R_SCANLOCK,
    dirto, do_branch, read_byte, read_var_or_value,
)


def _is_being_scanned(state, tank):
    """The roster walk of ifscan.c scanned() / simthen.c notscan().

        for (i = 0; i < numtank; i++)
            if ((lock = INVGet(i, R_SCANLOCK)) && (lock & FT_WHO) == simcur)
                -> found

    Every slot is asked: the tank itself and dead tanks too (a dead
    tank keeps its lock). Only the low nibble is compared, so a
    terrain lock (class | FT_TANK) names the tank whose number is that
    class. The Listener test is the callers'.
    """
    simcur = tank.index
    for other in state.tanks:
        lock = other.reg(R_SCANLOCK)
        if lock and (lock & FT_WHO) == simcur:
            return True
    return False


# CCL comparison operators (used by op_if_var_cmp_*).
COMPARE_OPS = {
    0: lambda a, b: a == b,   # =
    1: lambda a, b: a != b,   # <>
    2: lambda a, b: a < b,    # <
    3: lambda a, b: a > b,    # >
    4: lambda a, b: a >= b,   # >=
    5: lambda a, b: a <= b,   # <=
}


# ================================================================
# SCANNER STATE
# ================================================================

def op_if_not_being_scanned(state, tank):
    """OP_IFNOTSCANNED (9) -- simthen.c notscan().

    Without the Listener the answer is FALSE; with it, TRUE when no
    lock names us.
    """
    if not tank.special_items[SPECIAL_LISTENER]:
        do_branch(tank, False)
    else:
        do_branch(tank, not _is_being_scanned(state, tank))


def op_if_being_scanned(state, tank):
    """OP_IFSCANNED (34) -- ifscan.c scanned(): needs the Listener."""
    do_branch(tank, bool(tank.special_items[SPECIAL_LISTENER])
              and _is_being_scanned(state, tank))


def _scanner_is_unlocked(tank):
    """True if the scanner cannot currently hold a lock.

    scnunlk() (ifscan.c:162-167) spells it out and scnlckd()
    (ifobstr.c:161-166) is its negation: a destroyed scanner, a missing
    scanner, or an empty R_SCANLOCK all count as "unlocked", regardless
    of stale state. The C keeps them as two separate functions; this
    helper is shared so the two stay in step.
    """
    return (tank.get_var('SCANDAMAGE') > 99
            or tank.scanner == 0
            or tank.get_var('LOCKEDSTATE') == 0)


def op_if_scanner_locked(state, tank):
    """Opcode 26: If scanner is locked then branch.

    Branches only when the scanner is undamaged, equipped, AND holds
    a live lock — see ``_scanner_is_unlocked``.
    """
    do_branch(tank, not _scanner_is_unlocked(tank))


def op_if_scanner_unlocked(state, tank):
    """Opcode 27: If scanner is unlocked then branch.

    Branches if any of damaged/missing/no-lock is true — see
    ``_scanner_is_unlocked``.
    """
    do_branch(tank, _scanner_is_unlocked(tank))


def op_if_scanner_functional(state, tank):
    """OP_IFSCANOK (28) -- ifscan.c scnfunc(): undamaged and fitted."""
    do_branch(tank, tank.reg(R_SCANDAMAGE) < DMG_MAX and tank.scanner != 0)


def op_if_scanner_not_functional(state, tank):
    """OP_IFSCANBAD (29) -- ifnot.c nscnfnc(): wrecked or not fitted."""
    do_branch(tank, tank.reg(R_SCANDAMAGE) >= DMG_MAX or tank.scanner == 0)


def op_if_scanner_aligned(state, tank):
    """Opcode 41: If scanner is aligned with tank then branch."""
    do_branch(tank, tank.get_var('SCANDIR') == tank.get_var('TANKDIR'))


def op_if_scanner_not_aligned(state, tank):
    """Opcode 42: If scanner is not aligned then branch."""
    do_branch(tank, tank.get_var('SCANDIR') != tank.get_var('TANKDIR'))


# ================================================================
# CHASSIS HEALTH
# ================================================================

def op_if_treads_functional(state, tank):
    """Opcode 14: If treads are functional then branch."""
    do_branch(tank, tank.get_var('TREADDAMAGE') < 100)


def op_if_treads_not_functional(state, tank):
    """Opcode 15: If treads are not functional then branch."""
    do_branch(tank, tank.get_var('TREADDAMAGE') >= 100)


# The four IFs below never call simthen() and never move simpc past
# their THEN label. The label's two bytes are then run as the next
# opcode(s) on the following pass -- the original's behaviour (simthen.c
# hasfuel/nofuel, ifops.c wpnok, ifnot.c nwpnok; wpnok and nwpnok
# return a value optab[] throws away).

def op_if_fuel_remaining(state, tank):
    """OP_IFFUEL (16) -- simthen.c hasfuel(): an empty body."""


def op_if_fuel_empty(state, tank):
    """OP_IFNOFUEL (17) -- simthen.c nofuel(): an empty body."""


def op_if_weapon_functional(state, tank):
    """OP_IFWEAPOK (31) -- ifops.c wpnok(): tests, branches nowhere."""


def op_if_weapon_not_functional(state, tank):
    """OP_IFWEAPBAD (32) -- ifnot.c nwpnok(): tests, branches nowhere."""


# ================================================================
# SHIELD STATE
# ================================================================

def op_if_shield_up(state, tank):
    """Opcode 18: If shield is up then branch."""
    do_branch(tank, tank.shield_up)


def op_if_shield_down(state, tank):
    """Opcode 19: If shield is down then branch."""
    do_branch(tank, not tank.shield_up)


# ================================================================
# OBSTRUCTION + MOVEMENT CHECKS
# ================================================================

def op_if_movement_obstructed(state, tank):
    """Opcode 39: If movement is obstructed then branch.

    obstrct() (ifobstr.c:143-146):

        simthen(curtnk->tr_reg[R_OBSTACLEDIST] == 1);

    The result is read from OBSTACLEDIST, which the previous DETECT
    OBSTRUCTION opcode wrote. CCL scripts pair DETECT + IF MOVEMENT
    OBSTRUCTED to express 'can the tank move forward this exact step?'
    """
    do_branch(tank, tank.get_var('OBSTACLEDIST') == 1)


def op_if_movement_not_obstructed(state, tank):
    """Opcode 40: If movement is not obstructed then branch.

    notobst() (simthen.c:406-409): OBSTACLEDIST != 1.
    """
    do_branch(tank, tank.get_var('OBSTACLEDIST') != 1)


def _simcpu_start(state, n):
    """``(simcpu.strty[n], simcpu.strtx[n])`` as the C indexes them.

    ifobj.c tests the whole tkteams byte, so a TEAM_NONE tank with a
    place nibble (never written by savesim.c, but a .SIM can hold one)
    indexes n = 2 (enemy) or n = -1 (ally), reading the neighbours in
    struct simcpu (commons.h): strty[2] is strtx[0], strtx[2] is
    tkranks[0][0]; strty[-1] is fldname[8] (the name's NUL) and
    strtx[-1] is strty[1].
    """
    if n == 2:
        ranks = getattr(state, 'tkranks', None)
        return state.strtx[0], (ranks[0][0] if ranks else 0)
    if n == -1:
        return 0, state.strty[1]
    return state.strty[n], state.strtx[n]


def _hq_test(state, tank, enemy, y_var, x_var):
    """ifobj.c objehq/objally/obsenhq/obsally."""
    if not tank.tkteams:
        return False
    n = 2 - tank.team if enemy else tank.team - 1
    sy, sx = _simcpu_start(state, n)
    return tank.reg(y_var) == sy and tank.reg(x_var) == sx


def op_if_obstruction_is_enemy_hq(state, tank):
    """OP_IFOBSTREHQ (97) -- ifobj.c obsenhq().

    A team tank asks whether OBSTACLEY/X is the other team's start
    square (``strty[2 - team]``); a TEAM_NONE tank answers FALSE.
    """
    do_branch(tank, _hq_test(state, tank, True, R_OBSTACLEY, R_OBSTACLEX))


def op_if_obstruction_ally_hq(state, tank):
    """OP_IFOBSTRALLYHQ (98) -- ifobj.c obsally(): own start square."""
    do_branch(tank, _hq_test(state, tank, False, R_OBSTACLEY, R_OBSTACLEX))


# ================================================================
# ENEMY / FACING
# ================================================================

def op_if_enemy_found(state, tank):
    """Opcode 59: If enemy tank was found (by scan) then branch.

    enmfnd() (shlddwn.c:141-144): ``simthen(tr_reg[R_ENEMYTYPE])``.
    The check is on R_ENEMYTYPE (register 12), NOT on ENEMYDIST.
    ENEMYDIST can be zero even when the scan found an enemy at
    distance 0 (theoretical edge case), and R_ENEMYTYPE is what
    doscan() clears (doscan.c:75) and then sets to ``tank + FT_TANK``
    (doscan.c:134) to track 'has the latest scan found an enemy?'.
    """
    do_branch(tank, tank.get_var('ENEMYTYPE') != 0)


def op_if_enemy_not_found(state, tank):
    """Opcode 60: If enemy tank was not found then branch.

    nenmfnd() (ifnot.c:150-153): ``R_ENEMYTYPE == 0``.
    """
    do_branch(tank, tank.get_var('ENEMYTYPE') == 0)


def op_if_object_found(state, tank):
    """Opcode 63: If closest object was found (by scan) then branch.

    objfnd() (ifobj.c:136-139): ``simthen(tr_reg[R_OBJTYPE])``.
    """
    do_branch(tank, tank.get_var('OBJTYPE') != 0)


def op_if_object_not_found(state, tank):
    """Opcode 70: If closest object was not found then branch.

    objnfnd() (ifobj.c:166-169): ``R_OBJTYPE == 0``.
    """
    do_branch(tank, tank.get_var('OBJTYPE') == 0)


def op_if_enemy_hq_found(state, tank):
    """Opcode 65: If enemy HQ was found (by scan) then branch.

    ehqfnd() (simthen.c:271-274): ``simthen(tr_reg[R_ENEMYHQX])``.
    ENEMY HQ has no TYPE register — as the C's own note puts it, "the
    triple has no found latch, so a non-zero column is the sighting".
    """
    do_branch(tank, tank.get_var('ENEMYHQX') != 0)


def op_if_enemy_hq_not_found(state, tank):
    """Opcode 68: If enemy HQ was not found then branch.

    ehqnfnd() (simthen.c:287-290): ``R_ENEMYHQX == 0``.
    """
    do_branch(tank, tank.get_var('ENEMYHQX') == 0)


def op_if_object_is_enemy_hq(state, tank):
    """OP_IFOBJEHQ (95) -- ifobj.c objehq(): OBJY/X at the enemy start square."""
    do_branch(tank, _hq_test(state, tank, True, R_OBJY, R_OBJX))


def op_if_object_is_ally_hq(state, tank):
    """OP_IFOBJALLYHQ (96) -- ifobj.c objally()."""
    do_branch(tank, _hq_test(state, tank, False, R_OBJY, R_OBJX))


def op_if_any_key_pressed(state, tank):
    """OP_IFKEY (93) -- ifkey.c keypres(): ``simthen(simstat.simkey)``.

    The key stays waiting (only IF LAST KEY PRESSED = k takes it).
    """
    do_branch(tank, state.simkey != 0)


def _ally_walk(state, tank, want_dead):
    """simthen.c alyact()/alyinac().

        n = opval();
        team = TEAMOF(simcur);
        if (n != 0 || n < 8 || team)          -- always true
            for (i = 0; i < numtank; i++)
                if (TEAMOF(i) == (team & TM_TEAM) && PLACEOF(i) == n
                    && [!]INVGet(i, R_ISDEAD))
                    branch();                  -- no break
        simpc += 2;

    n is a place within the caller's team (the caller itself and
    TEAM_NONE tanks, all of place 0, included). Every match calls
    branch(), which reads a label at the current pc -- the second
    match reads the target's own bytes. The unconditional ``simpc +=
    2`` then lands a taken branch two bytes past its target.
    """
    n = read_var_or_value(tank)
    team = tank.team
    for other in state.tanks:
        if (other.team == (team & 15) and other.placeof == n
                and bool(other.reg(R_ISDEAD)) == want_dead):
            do_branch(tank, True)
    tank.pc += 2


def op_if_ally_active(state, tank):
    """OP_IFALLYACTIVE (102) -- simthen.c alyact()."""
    _ally_walk(state, tank, False)


def op_if_ally_inactive(state, tank):
    """OP_IFALLYINACTIVE (103) -- simthen.c alyinac()."""
    _ally_walk(state, tank, True)


def op_if_within_weapon_range(state, tank):
    """Opcode 71: If enemy is within weapon range then branch."""
    d = tank.reg(R_ENEMYDIST)
    do_branch(tank, d != 0 and d <= WEAPON_MAX_RANGE)


def op_if_beyond_weapon_range(state, tank):
    """OP_IFENEMYFAR (72) -- ifrange.c enmbeyd(): nothing seen is beyond."""
    d = tank.reg(R_ENEMYDIST)
    do_branch(tank, d == 0 or d > WEAPON_MAX_RANGE)


def _is_facing(tank, target_y, target_x):
    """True if TANKDIR points at ``(target_y, target_x)``.

    simthen.c facing()/nfacing(): ``(dirto(...) & DIR_MASK) ==
    R_TANKDIR``, so the tank's own square counts as north-west (7).
    """
    d = dirto(tank.get_var('TANKY'), tank.get_var('TANKX'),
              target_y, target_x) & DIR_MASK
    return tank.get_var('TANKDIR') == d


def op_if_tank_facing_enemy(state, tank):
    """Opcode 43: If tank is facing enemy tank then branch."""
    do_branch(tank, _is_facing(tank, tank.get_var('ENEMYY'),
                               tank.get_var('ENEMYX')))


def op_if_tank_not_facing_enemy(state, tank):
    """Opcode 44: If tank is not facing enemy then branch."""
    do_branch(tank, not _is_facing(tank, tank.get_var('ENEMYY'),
                                   tank.get_var('ENEMYX')))


def op_if_facing_xy(state, tank):
    """Opcode 69: If tank is facing X,Y then branch."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    do_branch(tank, _is_facing(tank, y, x))


def op_if_not_facing_xy(state, tank):
    """Opcode 79: If tank is not facing X,Y then branch."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    do_branch(tank, not _is_facing(tank, y, x))


def op_if_facing_enemy_hq(state, tank):
    """Opcode 47: If tank is facing enemy HQ then branch."""
    do_branch(tank, _is_facing(tank, tank.get_var('ENEMYHQY'),
                               tank.get_var('ENEMYHQX')))


def op_if_not_facing_enemy_hq(state, tank):
    """Opcode 48: If tank is not facing enemy HQ then branch."""
    do_branch(tank, not _is_facing(tank, tank.get_var('ENEMYHQY'),
                                   tank.get_var('ENEMYHQX')))


# ================================================================
# OBJECT / HQ RANGE
# ================================================================

def op_if_obj_within_range(state, tank):
    """Opcode 73: If closest object is within weapon range then branch."""
    d = tank.reg(R_OBJDIST)
    do_branch(tank, d != 0 and d <= WEAPON_MAX_RANGE)


def op_if_obj_beyond_range(state, tank):
    """OP_IFOBJFAR (74) -- ifobj.c objbeyd(): nothing seen is beyond."""
    d = tank.reg(R_OBJDIST)
    do_branch(tank, d == 0 or d > WEAPON_MAX_RANGE)


def op_if_hq_within_range(state, tank):
    """Opcode 100: If enemy HQ is within weapon range then branch."""
    d = tank.reg(R_ENEMYHQDIST)
    do_branch(tank, d != 0 and d <= WEAPON_MAX_RANGE)


def op_if_hq_beyond_range(state, tank):
    """OP_IFEHQFAR (101) -- simthen.c ehqbeyd(): nothing seen is beyond."""
    d = tank.reg(R_ENEMYHQDIST)
    do_branch(tank, d == 0 or d > WEAPON_MAX_RANGE)


# ================================================================
# RESOURCE / SLOT AVAILABILITY
# ================================================================

def op_if_remote_available(state, tank):
    """Opcode 45: If remote scanner is available then branch."""
    do_branch(tank, tank.get_var('REMOTESLEFT') != 0)   # ifobstr.c remavl()


def op_if_remote_unavailable(state, tank):
    """Opcode 46: If remote scanner is unavailable then branch."""
    do_branch(tank, tank.get_var('REMOTESLEFT') == 0)   # simthen.c remunav()


def op_if_kit_available(state, tank):
    """Opcode 75: If repair kit is available then branch."""
    do_branch(tank, tank.get_var('KITSLEFT') != 0)   # simthen.c haskit()


def op_if_kit_unavailable(state, tank):
    """Opcode 76: If repair kit is unavailable then branch."""
    do_branch(tank, tank.get_var('KITSLEFT') == 0)   # simthen.c nokit()


# ================================================================
# VARIABLE COMPARISONS
# ================================================================

def op_if_var_cmp_value(state, tank):
    """Opcode 64: If var op value then branch."""
    a = read_var_or_value(tank)
    cmp_op = read_byte(tank)
    b = read_var_or_value(tank)
    result = COMPARE_OPS.get(cmp_op, lambda x, y: False)(a & 0xFF, b & 0xFF)
    do_branch(tank, result)


def op_if_var_cmp_var_plus(state, tank):
    """Opcode 66: If var = varA + # then branch."""
    a = read_var_or_value(tank)
    cmp_op = read_byte(tank)
    b = read_var_or_value(tank)
    c = read_var_or_value(tank)
    result = COMPARE_OPS.get(cmp_op, lambda x, y: False)(a & 0xFF, (b + c) & 0xFF)
    do_branch(tank, result)


def op_if_var_cmp_var_minus(state, tank):
    """Opcode 67: If var = varA - # then branch."""
    a = read_var_or_value(tank)
    cmp_op = read_byte(tank)
    b = read_var_or_value(tank)
    c = read_var_or_value(tank)
    # ifops.c ifsub(): oprel(v, rel, w - opval()) masks the difference
    # to a byte, so 5 - 10 compares as 251.
    result = COMPARE_OPS.get(cmp_op, lambda x, y: False)(a & 0xFF, (b - c) & 0xFF)
    do_branch(tank, result)
