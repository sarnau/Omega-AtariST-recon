"""Branch conditionals (every ``If ... Then`` opcode)."""

from omega_sim.config import (
    OBJECT_TYPE_HOUSES_HQ, SPECIAL_LISTENER, WEAPON_MAX_RANGE,
)
from omega_sim.sim.opcodes._helpers import (
    DIR_MASK, dirto, do_branch, read_byte, read_var_or_value,
)


def _is_being_scanned(state, tank):
    """True if any alive tank has its scanner locked onto ``tank``.

    Mirrors SIM_OPCODE_22_IF_BEING_SCANNED from OMEGA.PRG (decomp
    ~line 15580):

        if (Listener):
            for each tank:
                if (lockedState != 0 && (lockedState & 0xf) == self_idx):
                    return true
        return false

    Requires the Listener special item — without it the tank has no
    way to sense that a lock has been established. Per the manual:
    the LD LED "turns on when an enemy cybertank has locked its
    scanner onto the cybertank", and the LED is wired to the
    Listener device.

    The binary's filter is JUST the low-nibble check on a non-zero
    LOCKEDSTATE — it doesn't restrict to enemy locks or to enemy
    tanks. Object locks whose low nibble (the tile-type byte)
    coincidentally matches our index also report as "being scanned".
    Tank indices are 0..N-1 (small) and tile types are 0..7, so
    coincidental matches are rare but possible. An earlier impl
    over-restricted to ``(locked >> 4) == 2 && other.team != self.team``
    which missed both same-team scans and object-lock collisions.
    """
    if not tank.special_items[SPECIAL_LISTENER]:
        return False
    self_idx = tank.get_var('TANKNUM')
    for other in state.tanks:
        if other is tank or other.is_dead:
            continue
        locked = other.get_var('LOCKEDSTATE')
        if locked != 0 and (locked & 0x0F) == self_idx:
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
    """0x09: If tank is not being scanned then branch.

    Branches when no enemy currently has a scanner lock on us (or
    when this tank lacks the Listener device to detect it).
    """
    do_branch(tank, not _is_being_scanned(state, tank))


def op_if_being_scanned(state, tank):
    """0x22: If tank is being scanned then branch.

    Requires the Listener special item to observe enemy scanner
    locks — see :func:`_is_being_scanned`.
    """
    do_branch(tank, _is_being_scanned(state, tank))


def _scanner_is_unlocked(tank):
    """True if the scanner cannot currently hold a lock.

    Mirrors the shared predicate inside SIM_OPCODE_1A/1B (decomp lines
    14941 / 14997): a destroyed scanner, a missing scanner, or an empty
    LOCKEDSTATE all count as "unlocked", regardless of stale state.
    """
    return (tank.get_var('SCANDAMAGE') > 99
            or tank.scanner == 0
            or tank.get_var('LOCKEDSTATE') == 0)


def op_if_scanner_locked(state, tank):
    """0x1A: If scanner is locked then branch.

    Branches only when the scanner is undamaged, equipped, AND holds
    a live lock — see ``_scanner_is_unlocked``.
    """
    do_branch(tank, not _scanner_is_unlocked(tank))


def op_if_scanner_unlocked(state, tank):
    """0x1B: If scanner is unlocked then branch.

    Branches if any of damaged/missing/no-lock is true — see
    ``_scanner_is_unlocked``.
    """
    do_branch(tank, _scanner_is_unlocked(tank))


def op_if_scanner_functional(state, tank):
    """0x1C: If scanner is functional then branch."""
    do_branch(tank, tank.get_var('SCANDAMAGE') < 100)


def op_if_scanner_not_functional(state, tank):
    """0x1D: If scanner is not functional then branch."""
    do_branch(tank, tank.get_var('SCANDAMAGE') >= 100)


def op_if_scanner_aligned(state, tank):
    """0x29: If scanner is aligned with tank then branch."""
    do_branch(tank, tank.get_var('SCANDIR') == tank.get_var('TANKDIR'))


def op_if_scanner_not_aligned(state, tank):
    """0x2A: If scanner is not aligned then branch."""
    do_branch(tank, tank.get_var('SCANDIR') != tank.get_var('TANKDIR'))


# ================================================================
# CHASSIS HEALTH
# ================================================================

def op_if_treads_functional(state, tank):
    """0x0E: If treads are functional then branch."""
    do_branch(tank, tank.get_var('TREADDAMAGE') < 100)


def op_if_treads_not_functional(state, tank):
    """0x0F: If treads are not functional then branch."""
    do_branch(tank, tank.get_var('TREADDAMAGE') >= 100)


def op_if_fuel_remaining(state, tank):
    """0x10: If fuel is remaining then branch."""
    do_branch(tank, tank.get_var('FUELLEVEL') > 0)


def op_if_fuel_empty(state, tank):
    """0x11: If fuel is empty then branch."""
    do_branch(tank, tank.get_var('FUELLEVEL') <= 0)


def op_if_weapon_functional(state, tank):
    """0x2B: If weapon is functional then branch."""
    do_branch(tank, tank.get_var('WEAPDAMAGE') < 100)


def op_if_weapon_not_functional(state, tank):
    """0x2C: If weapon is not functional then branch."""
    do_branch(tank, tank.get_var('WEAPDAMAGE') >= 100)


# ================================================================
# SHIELD STATE
# ================================================================

def op_if_shield_up(state, tank):
    """0x12: If shield is up then branch."""
    do_branch(tank, tank.shield_up)


def op_if_shield_down(state, tank):
    """0x13: If shield is down then branch."""
    do_branch(tank, not tank.shield_up)


# ================================================================
# OBSTRUCTION + MOVEMENT CHECKS
# ================================================================

def op_if_movement_obstructed(state, tank):
    """0x27: If movement is obstructed then branch.

    Mirrors SIM_OPCODE_27 in OMEGA.PRG (decomp line 14923):

        SIM_OPCODE_IF(OBSTACLEDIST == 1);

    The result is read from OBSTACLEDIST, which the previous DETECT
    OBSTRUCTION opcode wrote. CCL scripts pair DETECT + IF MOVEMENT
    OBSTRUCTED to express 'can the tank move forward this exact step?'
    """
    do_branch(tank, tank.get_var('OBSTACLEDIST') == 1)


def op_if_movement_not_obstructed(state, tank):
    """0x28: If movement is not obstructed then branch.

    Mirrors SIM_OPCODE_28 (decomp line 14696): OBSTACLEDIST != 1.
    """
    do_branch(tank, tank.get_var('OBSTACLEDIST') != 1)


def op_if_obstruction_is_enemy_hq(state, tank):
    """0x56: If last obstruction is enemy HQ then branch."""
    do_branch(tank, tank.get_var('OBSTACLETYPE') == OBJECT_TYPE_HOUSES_HQ)


def op_if_obstruction_ally_hq(state, tank):
    """0x57: If obstruction is ally HQ then branch.

    Checks whether the last detected obstruction is an HQ tile owned
    by this tank's team. Requires both that OBSTACLETYPE indicates an
    HQ and that SimState's ``hq_team_at`` resolves the tile to the
    tank's own team.
    """
    if tank.get_var('OBSTACLETYPE') != OBJECT_TYPE_HOUSES_HQ:
        do_branch(tank, False)
        return
    ox = tank.get_var('OBSTACLEX')
    oy = tank.get_var('OBSTACLEY')
    owner = state.hq_team_at(oy, ox)
    do_branch(tank, owner == tank.team)


# ================================================================
# ENEMY / FACING
# ================================================================

def op_if_enemy_found(state, tank):
    """0x3B: If enemy tank was found (by scan) then branch.

    Mirrors SIM_OPCODE_3B in OMEGA.PRG (decomp line 15033):
    ``SIM_OPCODE_IF(ENEMYTYPE)``. The check is on the ENEMYTYPE
    system variable (sysvar slot 0x0C), NOT on ENEMYDIST. ENEMYDIST
    can be zero even when the scan found an enemy at distance 0
    (theoretical edge case), and ENEMYTYPE is what SIM_tank_scan
    actually clears+sets to track 'has the latest scan found an
    enemy?'.
    """
    do_branch(tank, tank.get_var('ENEMYTYPE') != 0)


def op_if_enemy_not_found(state, tank):
    """0x3C: If enemy tank was not found then branch.

    Mirrors SIM_OPCODE_3C (decomp line 14755): ``ENEMYTYPE == 0``.
    """
    do_branch(tank, tank.get_var('ENEMYTYPE') == 0)


def op_if_object_found(state, tank):
    """0x3F: If closest object was found (by scan) then branch.

    Mirrors SIM_OPCODE_3F (decomp line 14809): ``OBJTYPE != 0``.
    """
    do_branch(tank, tank.get_var('OBJTYPE') != 0)


def op_if_object_not_found(state, tank):
    """0x46: If closest object was not found then branch.

    Mirrors SIM_OPCODE_46 (decomp line 14855): ``OBJTYPE == 0``.
    """
    do_branch(tank, tank.get_var('OBJTYPE') == 0)


def op_if_enemy_hq_found(state, tank):
    """0x41: If enemy HQ was found (by scan) then branch.

    Mirrors SIM_OPCODE_41 (decomp line 14541): ``ENEMYHQX != 0``.
    Note ENEMY HQ has no TYPE variable; the canonical check is on
    the X coordinate, which is always non-zero when an HQ has been
    located on the battlefield.
    """
    do_branch(tank, tank.get_var('ENEMYHQX') != 0)


def op_if_enemy_hq_not_found(state, tank):
    """0x44: If enemy HQ was not found then branch.

    Mirrors SIM_OPCODE_44 (decomp line 14565): ``ENEMYHQX == 0``.
    """
    do_branch(tank, tank.get_var('ENEMYHQX') == 0)


def op_if_object_is_enemy_hq(state, tank):
    """0x5F: If closest object is an enemy HQ then branch.

    Requires that the scanner has populated OBJX/OBJY and that HQ
    ownership is tracked in SimState. Returns False if either is
    missing.
    """
    ox = tank.get_var('OBJX')
    oy = tank.get_var('OBJY')
    if tank.get_var('OBJDIST') == 0:
        do_branch(tank, False)
        return
    owner = state.hq_team_at(oy, ox)
    do_branch(tank, owner != 0 and owner != tank.team)


def op_if_object_is_ally_hq(state, tank):
    """0x60: If closest object is an ally HQ then branch."""
    ox = tank.get_var('OBJX')
    oy = tank.get_var('OBJY')
    if tank.get_var('OBJDIST') == 0:
        do_branch(tank, False)
        return
    owner = state.hq_team_at(oy, ox)
    do_branch(tank, owner == tank.team)


def op_if_any_key_pressed(state, tank):
    """0x5D: If any key was pressed then branch.

    Always False in headless simulator mode (no keyboard).
    """
    do_branch(tank, False)


def op_if_ally_active(state, tank):
    """0x66: If ally tank N is active (alive) then branch.

    Reads a 1-byte VARNUM operand (ally team slot index). Compares
    against the list of alive friendly tanks.
    """
    ally_num = read_var_or_value(tank)
    allies_alive = [
        t for t in state.tanks
        if t.team == tank.team and t is not tank and not t.is_dead
    ]
    do_branch(tank, 0 < ally_num <= len(allies_alive))


def op_if_ally_inactive(state, tank):
    """0x67: If ally tank N is inactive (dead or missing) then branch."""
    ally_num = read_var_or_value(tank)
    allies_alive = [
        t for t in state.tanks
        if t.team == tank.team and t is not tank and not t.is_dead
    ]
    do_branch(tank, not (0 < ally_num <= len(allies_alive)))


def op_if_within_weapon_range(state, tank):
    """0x31: If enemy is within weapon range then branch."""
    do_branch(tank, 0 < tank.get_var('ENEMYDIST') <= WEAPON_MAX_RANGE)


def op_if_beyond_weapon_range(state, tank):
    """0x32: If enemy is beyond weapon range then branch."""
    do_branch(tank, tank.get_var('ENEMYDIST') > WEAPON_MAX_RANGE)


def _is_facing(tank, target_y, target_x):
    """True if TANKDIR points at ``(target_y, target_x)``.

    simthen.c facing()/nfacing(): ``(dirto(...) & DIR_MASK) ==
    R_TANKDIR``, so the tank's own square counts as north-west (7).
    """
    d = dirto(tank.get_var('TANKY'), tank.get_var('TANKX'),
              target_y, target_x) & DIR_MASK
    return tank.get_var('TANKDIR') == d


def op_if_tank_facing_enemy(state, tank):
    """0x2F: If tank is facing enemy tank then branch."""
    do_branch(tank, _is_facing(tank, tank.get_var('ENEMYY'),
                               tank.get_var('ENEMYX')))


def op_if_tank_not_facing_enemy(state, tank):
    """0x3B: If tank is not facing enemy then branch."""
    do_branch(tank, not _is_facing(tank, tank.get_var('ENEMYY'),
                                   tank.get_var('ENEMYX')))


def op_if_facing_xy(state, tank):
    """0x58: If tank is facing X,Y then branch."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    do_branch(tank, _is_facing(tank, y, x))


def op_if_not_facing_xy(state, tank):
    """0x59: If tank is not facing X,Y then branch."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    do_branch(tank, not _is_facing(tank, y, x))


def op_if_facing_enemy_hq(state, tank):
    """0x5A: If tank is facing enemy HQ then branch."""
    do_branch(tank, _is_facing(tank, tank.get_var('ENEMYHQY'),
                               tank.get_var('ENEMYHQX')))


def op_if_not_facing_enemy_hq(state, tank):
    """0x5B: If tank is not facing enemy HQ then branch."""
    do_branch(tank, not _is_facing(tank, tank.get_var('ENEMYHQY'),
                                   tank.get_var('ENEMYHQX')))


# ================================================================
# OBJECT / HQ RANGE
# ================================================================

def op_if_obj_within_range(state, tank):
    """0x52: If closest object is within weapon range then branch."""
    do_branch(tank, 0 < tank.get_var('OBJDIST') <= WEAPON_MAX_RANGE)


def op_if_obj_beyond_range(state, tank):
    """0x53: If closest object is beyond weapon range then branch."""
    do_branch(tank, tank.get_var('OBJDIST') > WEAPON_MAX_RANGE)


def op_if_hq_within_range(state, tank):
    """0x54: If enemy HQ is within weapon range then branch."""
    do_branch(tank, 0 < tank.get_var('ENEMYHQDIST') <= WEAPON_MAX_RANGE)


def op_if_hq_beyond_range(state, tank):
    """0x55: If enemy HQ is beyond weapon range then branch."""
    do_branch(tank, tank.get_var('ENEMYHQDIST') > WEAPON_MAX_RANGE)


# ================================================================
# RESOURCE / SLOT AVAILABILITY
# ================================================================

def op_if_remote_available(state, tank):
    """0x5C: If remote scanner is available then branch."""
    do_branch(tank, tank.get_var('REMOTESLEFT') > 0)


def op_if_remote_unavailable(state, tank):
    """0x5D: If remote scanner is unavailable then branch."""
    do_branch(tank, tank.get_var('REMOTESLEFT') <= 0)


def op_if_kit_available(state, tank):
    """0x5E: If repair kit is available then branch."""
    do_branch(tank, tank.get_var('KITSLEFT') > 0)


def op_if_kit_unavailable(state, tank):
    """0x5F: If repair kit is unavailable then branch."""
    do_branch(tank, tank.get_var('KITSLEFT') <= 0)


# ================================================================
# VARIABLE COMPARISONS
# ================================================================

def op_if_var_cmp_value(state, tank):
    """0x33: If var op value then branch."""
    a = read_var_or_value(tank)
    cmp_op = read_byte(tank)
    b = read_var_or_value(tank)
    result = COMPARE_OPS.get(cmp_op, lambda x, y: False)(a & 0xFF, b & 0xFF)
    do_branch(tank, result)


def op_if_var_cmp_var_plus(state, tank):
    """0x60: If var = varA + # then branch."""
    a = read_var_or_value(tank)
    cmp_op = read_byte(tank)
    b = read_var_or_value(tank)
    c = read_var_or_value(tank)
    result = COMPARE_OPS.get(cmp_op, lambda x, y: False)(a & 0xFF, (b + c) & 0xFF)
    do_branch(tank, result)


def op_if_var_cmp_var_minus(state, tank):
    """0x61: If var = varA - # then branch."""
    a = read_var_or_value(tank)
    cmp_op = read_byte(tank)
    b = read_var_or_value(tank)
    c = read_var_or_value(tank)
    result = COMPARE_OPS.get(cmp_op, lambda x, y: False)(a & 0xFF, max(0, b - c) & 0xFF)
    do_branch(tank, result)
