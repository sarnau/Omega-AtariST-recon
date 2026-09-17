"""Movement and turning opcodes, plus the per-tick movement processor.

tnkmove.c (the mover), movshld.c/movtank.c (setdest, MOVE), oprot.c
(opturn), turntnk.c and trnface.c (the TURN opcodes) and fireops.c
algntnk.
"""


from omega_sim.config import (
    DIR_DY, DIR_DX,
    DRIVE_CPU_CYCLES,
    OBJECT_TYPE_TREE, OBJECT_TYPE_HOUSES_HQ, OBJECT_TYPE_BUILDINGS,
    OBJECT_TYPE_WATER, OBJECT_TYPE_CRATER,
    TANK_CLASS_CAN_SWIM, TANK_CLASS_CPU_CYCLES,
    TILE_CRATER, TILE_STUMPS,
)
from omega_sim.sim import rng
from omega_sim.sim.opcodes._helpers import (
    apply_damage, burn_fuel, clamp, dirto,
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
    """tnkmove.c tnkmove(): one step toward the destination.

    The order is the C's: the tread/drive gate (clrdest), stepto, two
    usefuel() calls, the stall reset and the CY_MOVE wait, then the
    tank test (both tanks hurt) and the terrain class switch, each
    tnkhurt() drawing from the game RNG before the rand(4) bounce roll.
    Returns True if the tank changed squares (the C's (BYTE) -1).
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

    burn_fuel(tank, state)
    burn_fuel(tank, state)
    state.stalltm = 0   # tnkmove.c:132

    # Movement CPU cost = 40 + class modifier + drive modifier.
    # Mirrors canonical omega.py line 626-628: the base is 40, the
    # class table (Heavy chassis +5/+10) makes heavier tanks slower,
    # and the drive table (Turbo..Ion: -3..-20) makes faster drives
    # subtract from the total so the tank moves more often. An earlier
    # version of this impl only added the class term, so a Flux-drive
    # light tank moved at the same speed as a Standard-drive one.
    drive = tank.drive_system
    if 0 <= drive < len(DRIVE_CPU_CYCLES):
        drive_mod = DRIVE_CPU_CYCLES[drive]
    else:
        drive_mod = 0
    tank.needed_cycles = 40 + TANK_CLASS_CPU_CYCLES[tank.tank_class] + drive_mod

    # Tank-tank collision
    if state.battlefield.is_occupied_by_tank(new_y, new_x):
        apply_damage(state, tank_index, 'ARMORDAMAGE', 3)
        apply_damage(state, tank_index, 'INTDAMAGE', 2)
        apply_damage(state, tank_index, 'TREADDAMAGE', 1)
        other_idx = state.find_tank_at(new_y, new_x)
        # tnkhere() cannot fail while fldset/tnkmov keep FM_TANK in
        # step with the roster; the C would pass -1 to tnkhurt().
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
            # SIM_tank_process_move (decomp ~line 13880) applies
            # ARMORDAMAGE 2 ONCE, INTDAMAGE 25, TREADDAMAGE 4. An
            # earlier impl doubled the ARMORDAMAGE call against an
            # unrelated reference (omega.py); the actual binary makes
            # one call per subsystem.
            apply_damage(state, tank_index, 'ARMORDAMAGE', 2)
            apply_damage(state, tank_index, 'INTDAMAGE', 25)
            apply_damage(state, tank_index, 'TREADDAMAGE', 4)
    elif tile_type == OBJECT_TYPE_CRATER:
        pass  # collision sound only
    elif tile_type == OBJECT_TYPE_TREE:
        apply_damage(state, tank_index, 'ARMORDAMAGE', 5)
        apply_damage(state, tank_index, 'INTDAMAGE', 2)
        apply_damage(state, tank_index, 'TREADDAMAGE', 3)
        # SIM_tank_process_move, validated from raw m68k at 0x2bdfe:
        #
        #     jsr rand_value(4)      ; -> 0..3
        #     beq  crush_and_proceed ; rand == 0 (1/4): crush tree, MOVE
        #     jsr reset_destination  ; rand != 0 (3/4): BOUNCE, stay put
        #
        # So the tank bounces 3/4 of the time and only crushes through
        # 1/4 of the time. The Ghidra decompiler INVERTS this branch
        # (rendering it ``if (!collided) bounce``), and an earlier
        # "fix" cemented that wrong 1/4 bounce. ``rng.rand(4)`` is the
        # game's rand(4), 0..3.
        if rng.rand(4):  # tnkmove.c:164
            tank.set_var('TANKDESTX', cur_x)
            tank.set_var('TANKDESTY', cur_y)
            return False
        # tnkmove.c:168: fldset(row, col, TR_STUMPS) -- 80, TT_DEBRIS.
        state.fldset(new_y, new_x, TILE_STUMPS)
    elif tile_type == OBJECT_TYPE_HOUSES_HQ:
        apply_damage(state, tank_index, 'ARMORDAMAGE', 3)
        apply_damage(state, tank_index, 'INTDAMAGE', 2)
        apply_damage(state, tank_index, 'TREADDAMAGE', 2)
        # Same 3/4 bounce as the tree branch (raw asm at 0x2be84) —
        # see comment above. Bounce when rand_value(4) != 0.
        if rng.rand(4):  # tnkmove.c:175
            tank.set_var('TANKDESTX', cur_x)
            tank.set_var('TANKDESTY', cur_y)
            return False
        # tnkmove.c:179-186 asks ``if (t == TR_HQ)`` after t has been
        # overwritten with the terrain class (at most 6), so the HQ arm
        # never runs: every class-5 square crushed, an HQ included,
        # becomes TR_CRATER and no side's tmlive is touched. This is
        # the original's own bug (cmpi.w #83 at 0x1be9c).
        state.fldset(new_y, new_x, TILE_CRATER)
    elif tile_type == OBJECT_TYPE_BUILDINGS:
        apply_damage(state, tank_index, 'ARMORDAMAGE', 9)
        apply_damage(state, tank_index, 'INTDAMAGE', 7)
        apply_damage(state, tank_index, 'TREADDAMAGE', 6)
        apply_damage(state, tank_index, 'SCANDAMAGE', 3)
        apply_damage(state, tank_index, 'WEAPDAMAGE', 3)
        tank.set_var('TANKDESTX', cur_x)
        tank.set_var('TANKDESTY', cur_y)
        return False

    # tnkmov.c: the new square gets FM_TANK, then the old one loses it
    # (whether or not another tank still stands there).
    state.battlefield.set_tank_flag(new_y, new_x)
    state.battlefield.clear_tank_flag(cur_y, cur_x)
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

def _turn_tank(state, tank, new_dir):
    """oprot.c opturn(): turn the hull to ``new_dir``.

        tr_wait = CY_ROTATE;            /* 16, even if refused */
        if (TREADDAMAGE < 100 && tr_part[PART_DRIVE] && FUELLEVEL) {
            dir &= DIR_MASK;
            usefuel();
            tnkturn(simcur, dir, -1);   /* R_TANKDIR, R_DRAWDIR */
            R_TANKDIR = dir;
        }

    Tanks with destroyed treads, no drive system, or empty fuel cannot
    turn — but they still pay the 16-cycle "attempted-turn" cost. Used
    by every TURN/ALIGN opcode below so the precondition logic isn't
    duplicated 7 times.
    """
    tank.needed_cycles = 16
    if (tank.get_var('TREADDAMAGE') >= 100
            or tank.drive_system == 0
            or tank.get_var('FUELLEVEL') <= 0):
        return
    new_dir &= 7
    burn_fuel(tank, state)
    # tnkturn.c (turret = -1): R_TANKDIR and R_DRAWDIR both take dir.
    tank.set_var('GUNDIR', new_dir)
    tank.set_var('TANKDIR', new_dir)


def op_turn_tank_left(state, tank):
    """0x05: Turn tank left N positions."""
    n = read_var_or_value(tank)
    _turn_tank(state, tank, tank.get_var('TANKDIR') - n)


def op_turn_tank_right(state, tank):
    """0x06: Turn tank right N positions."""
    n = read_var_or_value(tank)
    _turn_tank(state, tank, tank.get_var('TANKDIR') + n)


def op_turn_to_direction(state, tank):
    """0x07: Turn tank to specific direction."""
    direction = read_var_or_value(tank)
    _turn_tank(state, tank, direction)


def op_turn_to_xy(state, tank):
    """0x08: Turn tank to face coordinates."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    d = dirto(tank.get_var('TANKY'), tank.get_var('TANKX'), y, x)
    _turn_tank(state, tank, d)


def op_turn_to_face_enemy_hq(state, tank):
    """0x0B: Turn tank to face enemy HQ."""
    d = dirto(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYHQY'), tank.get_var('ENEMYHQX'))
    _turn_tank(state, tank, d)


def op_turn_to_face_enemy_tank(state, tank):
    """0x0C: Turn tank to face last scanned enemy."""
    d = dirto(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYY'), tank.get_var('ENEMYX'))
    _turn_tank(state, tank, d)


def op_align_tank_with_scanner(state, tank):
    """0x26: Align tank direction with scanner direction."""
    _turn_tank(state, tank, tank.get_var('SCANDIR'))
