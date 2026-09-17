"""Special-item opcodes: shield, repair, launcher, jammer, CommLink, key.

Several of these are intentionally simplified — see the per-opcode notes.
"""


from omega_sim.config import (
    SPECIAL_COMMLINK, SPECIAL_JAMMER, SPECIAL_SHIELD,
)
from omega_sim.sim import rng
from omega_sim.sim.opcodes._helpers import (
    burn_fuel, calc_distance, calcdir, do_branch, is_enemy, read_byte,
    read_var_or_value,
)


# ================================================================
# SHIELD
# ================================================================

def op_raise_shield(state, tank):
    """0x4D: Raise defense shield.

    Mirrors SIM_OPCODE_4D_RAISE_SHIELD (decomp ~line 14600):
        burn_fuel_cycle()
        if (Shield && FUELLEVEL > 0):
            SHIELDUP = true
            neededCPUCycles = 10

    Fuel always burns; the cycle cost and shield raise only apply
    when the special item is equipped and there's fuel left.
    """
    burn_fuel(tank, state)
    if tank.special_items[SPECIAL_SHIELD] and tank.get_var('FUELLEVEL') > 0:
        tank.shield_up = True
        tank.needed_cycles = 10


def op_lower_shield(state, tank):
    """0x4E: Lower defense shield.

    Mirrors SIM_OPCODE_4E_LOWER_SHIELD (decomp ~line 14620):
        burn_fuel_cycle()
        if (Shield):
            SHIELDUP = false
            neededCPUCycles = 5

    Fuel always burns; lowering and the 5-cycle cost only apply when
    the Shield special is equipped (no FUELLEVEL gate).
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

    Mirrors SIM_tank_repair (decomp ~line 13800):
        if (KITSLEFT == 0): return
        KITSLEFT -= 1                # decremented BEFORE the damage check
        cur = vars[varIndex]
        if (cur != 0):
            v = cur - rand_value(16) - rand_value(16) - 5
            vars[varIndex] = max(0, v)
            neededCPUCycles = 60
            burn_fuel_cycle()        # 2 fuel
            burn_fuel_cycle()

    Two rng.rand(16) rolls in [0, 15] plus a constant -5 give a damage
    reduction in [5, 35] with a triangular-ish distribution. The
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
    """0x16: Repair treads."""
    _repair(state, tank, 'TREADDAMAGE')


def op_repair_scanner(state, tank):
    """0x4C: Repair scanner."""
    _repair(state, tank, 'SCANDAMAGE')


def op_repair_internal(state, tank):
    """0x4D: Repair internal damage."""
    _repair(state, tank, 'INTDAMAGE')


def op_repair_armor(state, tank):
    """0x4E: Repair armor damage."""
    _repair(state, tank, 'ARMORDAMAGE')


def op_repair_weapon(state, tank):
    """0x4F: Repair weapon damage."""
    _repair(state, tank, 'WEAPDAMAGE')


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
            if other.is_dead or not is_enemy(tank, other):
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

    Mirrors SIM_OPCODE_21_JAM_SCANNER_SIGNAL from OMEGA.PRG (decomp
    ~line 15500):

        burn_fuel_cycle()
        if (Jammer):
            for each tank:
                if (tank.LOCKEDSTATE & 0xf) == self_idx:
                    tank.LOCKEDSTATE = 0
            self.LOCKEDSTATE = 0
            neededCPUCycles = 8

    The binary's filter is JUST the low-nibble check — it doesn't
    discriminate between enemy locks, object locks, or ally locks.
    Any tank whose LOCKEDSTATE low nibble equals our index loses
    the lock. JAM also burns 1 fuel cycle (always) and zeros our
    OWN scanner lock too. Per the manual (ii-22):

        "The Jammer will automatically unlock all enemy cybertank
        scanners which have locked onto your cybertank."

    The manual omits the side-effects on ally locks and own lock,
    but the binary applies them.
    """
    burn_fuel(tank, state)
    if not tank.special_items[SPECIAL_JAMMER]:
        return
    self_idx = tank.index   # simcur
    for other in state.tanks:
        if other.is_dead:
            continue
        locked = other.get_var('LOCKEDSTATE')
        if (locked & 0x0F) == self_idx:
            other.set_var('LOCKEDSTATE', 0)
    # Also zero our own lock (mirrors binary's last assignment).
    tank.set_var('LOCKEDSTATE', 0)
    tank.needed_cycles = 8


# ================================================================
# COMMLINK (push model — matches OMEGA.PRG)
# ================================================================
#
# Ally coordination. The CommLink uses a PUSH model in the original:
#
#   Switch CommLink On / Off  — toggles broadcasting (persisted on
#                               the tank's "switched-on" flag, which
#                               we mirror via ``state.commlink_enabled``)
#   Transmit Code N           — pushes sender's position, scan target,
#                               and the code value INTO every alive
#                               teammate's ALLY* system variables
#                               (only when both sender and receiver
#                               have CommLink ON, sender is on a
#                               non-zero team, and the receiver is
#                               same-team)
#   Copy Data From Ally       — snapshots this tank's ALLY* slots
#                               into its COPY* slots so the script
#                               can compare new vs previous
#   Clear CommLink Data       — zeros this tank's own ALLY* slots
#
# The CommLink special item must be equipped on BOTH ends for any
# data to flow. Without TRANSMIT being called by some teammate, a
# tank's ALLY* slots stay at whatever value they had before.
#
# ``tank.index`` is this tank's slot in ``state.tanks`` (simcur).


def _tank_index(tank):
    """simcur, the roster slot (TANKNUM is the place within the team)."""
    return tank.index


def op_commlink_on(state, tank):
    """0x57 SWITCH COMMLINK ON.

    Mirrors SIM_OPCODE_57_SWITCH_COMMLINK_ON: only flips the
    "switched on" flag when the Shield-class CommLink special is
    equipped. We track the flag in ``state.commlink_enabled`` rather
    than as a per-tank sysvar; the semantics are equivalent because
    no CCL keyword exposes it directly.
    """
    if tank.special_items[SPECIAL_COMMLINK]:
        state.commlink_enabled.add(_tank_index(tank))
    tank.needed_cycles = 1


def op_commlink_off(state, tank):
    """0x3D SWITCH COMMLINK OFF.

    Mirrors SIM_OPCODE_3D_SWITCH_COMMLINK_OFF: only flips the flag
    when the CommLink item is equipped (matches the binary's gate;
    earlier impl always discarded which let no-CommLink tanks
    "disable" something they never had).
    """
    if tank.special_items[SPECIAL_COMMLINK]:
        state.commlink_enabled.discard(_tank_index(tank))
    tank.needed_cycles = 1


def op_transmit_code(state, tank):
    """0x56 TRANSMIT CODE N TO TEAM — push sender's data to teammates.

    Mirrors SIM_OPCODE_56_TRANSMIT_CODE_TO_TEAM (decomp ~line 15700):

        value = read_operand()
        if (CommLink && SWITCHED_ON && team != 0):
            for each tank:
                if (tank != self && tank.team == self.team
                    && tank.alive && tank.has_CommLink
                    && tank.SWITCHED_ON):
                    tank.ALLYX = self.TANKX
                    tank.ALLYY = self.TANKY
                    tank.ALLYDIR = direction_from(tank, self)
                    tank.ALLYENEMYX = self.ENEMYX
                    tank.ALLYENEMYY = self.ENEMYY
                    tank.ALLYENEMYDIR = direction_from(tank, self.ENEMYX/Y)
                    if (self.ENEMYHQX != 0):
                        tank.ENEMYHQX = self.ENEMYHQX  # also overshare HQ
                        tank.ENEMYHQY = self.ENEMYHQY
                    tank.ALLYCODE = value
                    tank.ALLYNUM = (self.team_byte >> 4)  # order nibble
                    refresh receiver's distance vars

    Three preconditions on the SENDER:
      - CommLink special equipped
      - CommLink switched on
      - non-zero team (free-for-all sends are no-ops)

    Each receiver must independently have CommLink + switched on +
    alive + same team. The receiver's ``ALLY*`` slots get OVERWRITTEN
    on every TRANSMIT — the most recent transmitter wins.

    Note: also sets ``ALLYDIST`` (computed Chebyshev distance) — the
    binary's ``update_scanner_vars`` call recomputes that from the
    fresh ALLYX/Y, and we do the equivalent inline here.

    ``ALLYNUM`` in our impl uses the sender's tank index because we
    don't propagate the ``.SIM`` order-nibble through TankState. For
    most CCL scripts that just check ``ALLYNUM != 0`` this is
    indistinguishable.
    """
    code = read_var_or_value(tank)
    tank.needed_cycles = 1
    if not tank.special_items[SPECIAL_COMMLINK]:
        return
    self_idx = _tank_index(tank)
    if self_idx not in state.commlink_enabled:
        return
    if tank.team == 0:
        return  # FFA mode — TRANSMIT is a no-op in the binary

    sender_x = tank.get_var('TANKX')
    sender_y = tank.get_var('TANKY')
    sender_enemy_x = tank.get_var('ENEMYX')
    sender_enemy_y = tank.get_var('ENEMYY')
    sender_enemy_hq_x = tank.get_var('ENEMYHQX')
    sender_enemy_hq_y = tank.get_var('ENEMYHQY')

    for i, other in enumerate(state.tanks):
        if other is tank or other.is_dead:
            continue
        if other.team != tank.team:
            continue
        if not other.special_items[SPECIAL_COMMLINK]:
            continue
        if i not in state.commlink_enabled:
            continue

        ox = other.get_var('TANKX')
        oy = other.get_var('TANKY')

        other.set_var('ALLYX', sender_x)
        other.set_var('ALLYY', sender_y)
        other.set_var('ALLYDIST', calc_distance(oy, ox, sender_y, sender_x))
        other.set_var('ALLYDIR', calcdir(oy, ox, sender_y, sender_x))

        other.set_var('ALLYENEMYX', sender_enemy_x)
        other.set_var('ALLYENEMYY', sender_enemy_y)
        if sender_enemy_x != 0 or sender_enemy_y != 0:
            other.set_var('ALLYENEMYDIST',
                          calc_distance(oy, ox, sender_enemy_y, sender_enemy_x))
            other.set_var('ALLYENEMYDIR',
                          calcdir(oy, ox, sender_enemy_y, sender_enemy_x))
        else:
            other.set_var('ALLYENEMYDIST', 0)
            other.set_var('ALLYENEMYDIR', 0)

        if sender_enemy_hq_x != 0:
            # Binary overshares HQ location into the receiver's own
            # ENEMYHQX/Y (NOT a separate ALLYENEMYHQ slot).
            other.set_var('ENEMYHQX', sender_enemy_hq_x)
            other.set_var('ENEMYHQY', sender_enemy_hq_y)

        other.set_var('ALLYCODE', code & 0xFF)
        other.set_var('ALLYNUM', self_idx & 0xFF)


def op_copy_commlink_data(state, tank):
    """0x3E COPY DATA — snapshot ALLY* slots into COPY* slots.

    Mirrors SIM_OPCODE_3E_COPY_COMMLINK_DATA (decomp ~line 15600):

        if (CommLink):
            for i = 0..7:
                vars[COPYX + i] = vars[ALLYX + i]
            COPYCODE = ALLYCODE
            COPYNUM = ALLYNUM

    The binary's loop covers 8 contiguous slots
    (ALLYX, ALLYY, ALLYDIST, ALLYDIR, ALLYENEMYX, ALLYENEMYY,
    ALLYENEMYDIST, ALLYENEMYDIR), then handles ALLYCODE and ALLYNUM
    separately. The original architecture is "TRANSMIT pushes data
    in, COPY snapshots the latest received frame so the script can
    compare new vs previous." There's no lookup here — if no
    teammate has called TRANSMIT, COPY snapshots whatever stale
    values are in ALLY* (typically zeros at battle start).
    """
    tank.needed_cycles = 1
    if not tank.special_items[SPECIAL_COMMLINK]:
        return

    # The 8 contiguous ALLY[0..7] → COPY[0..7] slots.
    ally_to_copy = (
        ('ALLYX', 'COPYX'),
        ('ALLYY', 'COPYY'),
        ('ALLYDIST', 'COPYDIST'),
        ('ALLYDIR', 'COPYDIR'),
        ('ALLYENEMYX', 'COPYENEMYX'),
        ('ALLYENEMYY', 'COPYENEMYY'),
        ('ALLYENEMYDIST', 'COPYENEMYDIST'),
        ('ALLYENEMYDIR', 'COPYENEMYDIR'),
    )
    for src, dst in ally_to_copy:
        tank.set_var(dst, tank.get_var(src))
    tank.set_var('COPYCODE', tank.get_var('ALLYCODE'))
    tank.set_var('COPYNUM', tank.get_var('ALLYNUM'))


def op_clear_commlink_data(state, tank):
    """0x58 CLEAR COMMLINK DATA — zero ALLY* slots.

    Mirrors SIM_OPCODE_58_CLEAR_COMMLINK_DATA, with one deliberate
    deviation. The binary contains a known off-by-2 bug:

        if (CommLink):
            for (i = 0; i < 10; i++):     // ← should be 8, but isn't!
                vars[ALLYX + i] = 0

    The 8 ALLY* slots are followed in memory by KITSLEFT (0x25) and
    REMOTESLEFT (0x26). Calling CLEAR DATA in the original game
    therefore zaps the tank's repair-kit charges and launcher
    charges as a side effect — a real bug acknowledged by the
    decompiler's inline ``/* This should be 8, not 10! */`` note.

    We deliberately do NOT reproduce the bug. Mirroring buggy
    behavior would silently break tanks that legitimately call
    CLEAR DATA followed by REPAIR or LAUNCH. Authors writing CCL for
    the original game learned to work around the bug; we just clear
    the 8 ALLY* slots as the manual intends.
    """
    if not tank.special_items[SPECIAL_COMMLINK]:
        return
    for var in ('ALLYX', 'ALLYY', 'ALLYDIST', 'ALLYDIR',
                'ALLYENEMYX', 'ALLYENEMYY', 'ALLYENEMYDIST',
                'ALLYENEMYDIR'):
        tank.set_var(var, 0)
    tank.needed_cycles = 1


# ================================================================
# KEYBOARD
# ================================================================

def op_key_pressed(state, tank):
    """0x4B: If key is pressed then branch (manual control).

    Always False in headless simulator mode.
    """
    _ = read_byte(tank)  # consume key code
    do_branch(tank, False)
