"""P-code virtual machine for the CCL bytecode interpreter.

Direct translation of SIM_opcode_processing() and related functions
from the Ghidra decompilation of OMEGA.PRG.
"""

import random
from omega_sim.config import (
    DIR_DY, DIR_DX, WEAPON_FIRE_CYCLES, WEAPON_MAX_RANGE,
    HIT_DAMAGE, SHIELD_PROTECTION_SHIFT, DAMAGE_VAR_INDICES,
    TANK_CLASS_DAMAGE_REDUCTION, TANK_CLASS_CAN_SWIM,
    TANK_CLASS_CPU_CYCLES, DRIVE_WEIGHTS,
    OBJECT_TYPE_TREE, OBJECT_TYPE_HOUSES_HQ, OBJECT_TYPE_BUILDINGS,
    OBJECT_TYPE_WATER, OBJECT_TYPE_CRATER, OBJECT_TYPE_TANK_FLAG,
    SPECIAL_ENERGY_MISER, SPECIAL_ACCELERATOR,
    SPECIAL_SCANNER_LOCK, SPECIAL_JAMMER, SPECIAL_LISTENER,
    SPECIAL_SHIELD, SPECIAL_REPAIR_KIT, SPECIAL_LAUNCHER,
    SPECIAL_COMMLINK,
    SYSVAR, USER_VAR_MAX,
    TILE_DAMAGED_STUMP, TILE_CRATER,
)


# ================================================================
# HELPER FUNCTIONS
# ================================================================

def clamp(val, lo, hi):
    return max(lo, min(hi, val))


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
        else:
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


def burn_fuel(tank):
    """Consume one fuel cycle. Energy Miser halves consumption."""
    if tank.get_var('FUELLEVEL') <= 0:
        return
    if tank.special_items[SPECIAL_ENERGY_MISER]:
        # 50% chance of not consuming fuel
        if random.randint(0, 1) == 0:
            return
    fuel = tank.get_var('FUELLEVEL')
    if fuel > 0:
        tank.set_var('FUELLEVEL', fuel - 1)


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


def calc_direction_to(from_y, from_x, to_y, to_x):
    """Calculate the best 8-way direction from one point to another."""
    dy = to_y - from_y
    dx = to_x - from_x
    if dy == 0 and dx == 0:
        return 0
    # Find closest of 8 directions
    best_dir = 0
    best_dot = -999999
    for d in range(8):
        dot = DIR_DY[d] * dy + DIR_DX[d] * dx
        if dot > best_dot:
            best_dot = dot
            best_dir = d
    return best_dir


def calc_distance(y1, x1, y2, x2):
    """Calculate distance between two points (max of dx, dy)."""
    return max(abs(y2 - y1), abs(x2 - x1))


def step_toward(cur_y, cur_x, dest_y, dest_x):
    """Move one step toward destination using Bresenham-like algorithm."""
    dy = dest_y - cur_y
    dx = dest_x - cur_x
    new_y, new_x = cur_y, cur_x
    if abs(dy) >= abs(dx):
        if dy != 0:
            new_y += 1 if dy > 0 else -1
            if dx != 0:
                # Proportional step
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


# ================================================================
# DAMAGE
# ================================================================

def apply_damage(state, tank_index, var_name, max_damage):
    """Apply random damage to a tank's subsystem with class-based reduction."""
    tank = state.tanks[tank_index]
    # Damage reduction based on tank class
    reduction = TANK_CLASS_DAMAGE_REDUCTION[tank.tank_class]
    effective_max = max_damage >> reduction if reduction > 0 else max_damage
    actual = random.randint(0, max(0, effective_max))
    current = tank.get_var(var_name)
    new_val = min(100, current + actual)
    tank.set_var(var_name, new_val)
    # Death check
    if new_val >= 100 and var_name in ('INTDAMAGE', 'ARMORDAMAGE'):
        tank.set_var('ISDEAD', 1)


def fire_weapon(state, tank, target_y, target_x):
    """Fire the current tank's weapon at a target position."""
    burn_fuel(tank)
    burn_fuel(tank)

    if tank.get_var('WEAPDAMAGE') >= 100:
        return
    if tank.weapon == 0:
        return
    if tank.get_var('FUELLEVEL') <= 0:
        return
    if tank.shield_up:
        return

    state.idle_counter = 0

    # Set cycle cost by weapon type
    tank.needed_cycles = WEAPON_FIRE_CYCLES[tank.weapon]

    # Determine projectile animation type
    weapon = tank.weapon
    if weapon <= 3 or weapon == 8:  # Piercing, Explosive, HEAT, Nuke
        anim_type = 'projectile'
    elif weapon <= 5:  # Laser, Turbo Laser
        anim_type = 'laser'
    else:  # Gauss, Plasma
        anim_type = 'plasma'

    # Trace projectile path (max 4 hectometers)
    cur_y = tank.get_var('TANKY')
    cur_x = tank.get_var('TANKX')
    hit_y, hit_x = cur_y, cur_x

    target_y = clamp(target_y, 0, 63)
    target_x = clamp(target_x, 0, 63)

    for distance in range(WEAPON_MAX_RANGE):
        hit_y, hit_x = step_toward(cur_y, cur_x, target_y, target_x)
        cur_y, cur_x = hit_y, hit_x

        # Check for tank hit
        if state.battlefield.is_occupied_by_tank(hit_y, hit_x):
            target_idx = state.find_tank_at(hit_y, hit_x)
            if target_idx >= 0:
                damage_tank_by_weapon(state, tank, target_idx)
                state.add_visual_event('explosion', hit_x, hit_y)
            return

        # Check for obstacle
        tile_type = state.battlefield.get_type(hit_y, hit_x)
        if tile_type >= OBJECT_TYPE_TREE:
            state.battlefield.destroy_tile(hit_y, hit_x)
            state.add_visual_event('explosion', hit_x, hit_y)
            return

    # Visual: projectile traveled to max range
    direction = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'),
                                   target_y, target_x)
    state.add_visual_event(anim_type, hit_x, hit_y, direction)


def damage_tank_by_weapon(state, attacker, target_idx):
    """Apply weapon damage to target tank across all 5 subsystems."""
    target = state.tanks[target_idx]
    weapon_idx = attacker.weapon - 1
    damage_vars = ['INTDAMAGE', 'ARMORDAMAGE', 'TREADDAMAGE', 'WEAPDAMAGE', 'SCANDAMAGE']

    for i, var_name in enumerate(damage_vars):
        max_dmg = HIT_DAMAGE[attacker.weapon][i]
        if target.shield_up:
            max_dmg >>= SHIELD_PROTECTION_SHIFT[weapon_idx]
        apply_damage(state, target_idx, var_name, max_dmg)


# ================================================================
# MOVEMENT
# ================================================================

def process_movement(state, tank, tank_index):
    """Process one step of tank movement toward destination.

    Direct translation of SIM_tank_process_move from Ghidra.
    Returns True if position changed.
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

    # Calculate next step
    new_y, new_x = step_toward(cur_y, cur_x, dest_y, dest_x)

    burn_fuel(tank)
    burn_fuel(tank)
    state.idle_counter = 0

    # Movement CPU cost = 40 + class modifier + drive weight
    tank.needed_cycles = (40 + TANK_CLASS_CPU_CYCLES[tank.tank_class])

    # Check destination tile
    if state.battlefield.is_occupied_by_tank(new_y, new_x):
        # Collision with another tank
        apply_damage(state, tank_index, 'ARMORDAMAGE', 3)
        apply_damage(state, tank_index, 'INTDAMAGE', 2)
        apply_damage(state, tank_index, 'TREADDAMAGE', 1)
        other_idx = state.find_tank_at(new_y, new_x)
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
            apply_damage(state, tank_index, 'ARMORDAMAGE', 2)
            apply_damage(state, tank_index, 'INTDAMAGE', 25)
            apply_damage(state, tank_index, 'TREADDAMAGE', 4)
    elif tile_type == OBJECT_TYPE_CRATER:
        pass  # collision sound only
    elif tile_type == OBJECT_TYPE_TREE:
        apply_damage(state, tank_index, 'ARMORDAMAGE', 5)
        apply_damage(state, tank_index, 'INTDAMAGE', 2)
        apply_damage(state, tank_index, 'TREADDAMAGE', 3)
        if random.randint(0, 3) == 0:  # 25% chance of stopping
            tank.set_var('TANKDESTX', cur_x)
            tank.set_var('TANKDESTY', cur_y)
            return False
        state.battlefield.crush_tree(new_y, new_x)
    elif tile_type == OBJECT_TYPE_HOUSES_HQ:
        apply_damage(state, tank_index, 'ARMORDAMAGE', 3)
        apply_damage(state, tank_index, 'INTDAMAGE', 2)
        apply_damage(state, tank_index, 'TREADDAMAGE', 2)
        if random.randint(0, 3) == 0:
            tank.set_var('TANKDESTX', cur_x)
            tank.set_var('TANKDESTY', cur_y)
            return False
        state.battlefield.destroy_tile(new_y, new_x)
    elif tile_type == OBJECT_TYPE_BUILDINGS:
        apply_damage(state, tank_index, 'ARMORDAMAGE', 9)
        apply_damage(state, tank_index, 'INTDAMAGE', 7)
        apply_damage(state, tank_index, 'TREADDAMAGE', 6)
        apply_damage(state, tank_index, 'SCANDAMAGE', 3)
        apply_damage(state, tank_index, 'WEAPDAMAGE', 3)
        tank.set_var('TANKDESTX', cur_x)
        tank.set_var('TANKDESTY', cur_y)
        return False

    # Move tank to new position
    state.battlefield.clear_tank_flag(cur_y, cur_x)
    state.battlefield.set_tank_flag(new_y, new_x)
    tank.set_var('TANKX', new_x)
    tank.set_var('TANKY', new_y)
    return True


# ================================================================
# SCANNER
# ================================================================

def do_scan(state, tank, scan_mode):
    """Perform a scanner sweep.

    scan_mode: 'enemy_tank', 'closest_object', 'enemy_hq'
    """
    tank.needed_cycles = 8
    burn_fuel(tank)

    if tank.get_var('SCANDAMAGE') >= 100 or tank.scanner == 0:
        return
    if tank.get_var('FUELLEVEL') <= 0:
        return

    scan_range = tank.get_var('SCANRANGE')
    if tank.shield_up:
        scan_range //= 2

    scan_dir = tank.get_var('SCANDIR')
    tank_y = tank.get_var('TANKY')
    tank_x = tank.get_var('TANKX')

    # Simple scanner implementation: check tiles in a cone
    # Full implementation would use SCANTBL.DAT lookup tables
    best_dist = 999
    found_y, found_x = 0, 0
    found = False

    for dist in range(1, scan_range + 1):
        # Check in scanner direction and adjacent angles
        for angle_offset in range(-2, 3):
            check_dir = (scan_dir + angle_offset) % 8
            cy = tank_y + DIR_DY[check_dir] * dist
            cx = tank_x + DIR_DX[check_dir] * dist

            if not (0 <= cy < 64 and 0 <= cx < 64):
                continue

            tile_type = state.battlefield.get_type(cy, cx)

            # Line of sight blocked by large objects
            if tile_type >= OBJECT_TYPE_TREE and dist < best_dist:
                if scan_mode == 'closest_object':
                    tank.set_var('OBJX', cx)
                    tank.set_var('OBJY', cy)
                    tank.set_var('OBJDIST', dist)
                    tank.set_var('OBJTYPE', tile_type)
                    return

            if scan_mode == 'enemy_tank' and state.battlefield.is_occupied_by_tank(cy, cx):
                enemy_idx = state.find_tank_at(cy, cx)
                if enemy_idx >= 0 and state.tanks[enemy_idx].team != tank.team:
                    if dist < best_dist:
                        best_dist = dist
                        found_y, found_x = cy, cx
                        found = True

            elif scan_mode == 'enemy_hq':
                # HQ detection would check for HQ tiles
                pass

    if found and scan_mode == 'enemy_tank':
        tank.set_var('ENEMYX', found_x)
        tank.set_var('ENEMYY', found_y)
        tank.set_var('ENEMYDIST', best_dist)
        state.idle_counter = 0


# ================================================================
# OPCODE HANDLERS
# ================================================================

def op_nop(state, tank):
    """0x00: No operation."""
    pass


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


def op_fire_at_closest_object(state, tank):
    """0x03: Fire weapon at last scanned closest object."""
    fire_weapon(state, tank, tank.get_var('OBJY'), tank.get_var('OBJX'))


def op_fire_at_obstruction(state, tank):
    """0x04: Fire weapon at last detected obstruction."""
    fire_weapon(state, tank, tank.get_var('OBSTACLEY'), tank.get_var('OBSTACLEX'))


def op_fire_at_xy(state, tank):
    """0x05: Fire weapon at specific coordinates."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    fire_weapon(state, tank, y, x)


def op_scan_for_enemy_tank(state, tank):
    """0x06: Scan for enemy tank."""
    do_scan(state, tank, 'enemy_tank')


def op_scan_for_closest_object(state, tank):
    """0x07: Scan for closest object."""
    do_scan(state, tank, 'closest_object')


def op_rotate_scanner_left(state, tank):
    """0x08: Rotate scanner left N positions."""
    n = read_var_or_value(tank)
    tank.set_var('SCANDIR', (tank.get_var('SCANDIR') - n) % 8)
    tank.needed_cycles = 16


def op_if_not_being_scanned(state, tank):
    """0x09: If tank is not being scanned then branch."""
    # Simplified: always not being scanned unless listener detects it
    do_branch(tank, True)


def op_turn_tank_left(state, tank):
    """0x0A: Turn tank left N positions."""
    n = read_var_or_value(tank)
    tank.set_var('TANKDIR', (tank.get_var('TANKDIR') - n) % 8)
    tank.needed_cycles = 16


def op_turn_to_face_enemy_hq(state, tank):
    """0x0B: Turn tank to face enemy HQ."""
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYHQY'), tank.get_var('ENEMYHQX'))
    tank.set_var('TANKDIR', d)
    tank.needed_cycles = 16


def op_turn_to_face_enemy_tank(state, tank):
    """0x0C: Turn tank to face last scanned enemy."""
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYY'), tank.get_var('ENEMYX'))
    tank.set_var('TANKDIR', d)
    tank.needed_cycles = 16


def op_scan_for_enemy_hq(state, tank):
    """0x0D: Scan for enemy headquarters."""
    do_scan(state, tank, 'enemy_hq')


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


def op_if_shield_up(state, tank):
    """0x12: If shield is up then branch."""
    do_branch(tank, tank.shield_up)


def op_if_shield_down(state, tank):
    """0x13: If shield is down then branch."""
    do_branch(tank, not tank.shield_up)


def op_raise_shield(state, tank):
    """0x14: Raise defense shield."""
    if tank.special_items[SPECIAL_SHIELD]:
        tank.shield_up = True
    tank.needed_cycles = 10


def op_lower_shield(state, tank):
    """0x15: Lower defense shield."""
    tank.shield_up = False
    tank.needed_cycles = 5


def op_repair(state, tank, var_name):
    """Repair a subsystem."""
    if tank.get_var('KITSLEFT') > 0:
        current = tank.get_var(var_name)
        if current > 0:
            tank.set_var(var_name, max(0, current - random.randint(10, 30)))
            tank.set_var('KITSLEFT', tank.get_var('KITSLEFT') - 1)
    tank.needed_cycles = 60


def op_repair_treads(state, tank):
    """0x16: Repair treads."""
    op_repair(state, tank, 'TREADDAMAGE')


def op_repair_scanner(state, tank):
    """0x17: Repair scanner. (Note: opcode numbering may vary)"""
    op_repair(state, tank, 'SCANDAMAGE')


def op_rotate_scanner_to(state, tank):
    """0x17/variant: Rotate scanner to specific direction."""
    direction = read_var_or_value(tank)
    tank.set_var('SCANDIR', direction % 8)
    tank.needed_cycles = 16


def op_rotate_scanner_right(state, tank):
    """0x18: Rotate scanner right N positions."""
    n = read_var_or_value(tank)
    tank.set_var('SCANDIR', (tank.get_var('SCANDIR') + n) % 8)
    tank.needed_cycles = 16


def op_if_scanner_locked(state, tank):
    """0x1A: If scanner is locked then branch."""
    do_branch(tank, tank.get_var('LOCKEDSTATE') != 0)


def op_if_scanner_unlocked(state, tank):
    """0x1B: If scanner is unlocked then branch."""
    do_branch(tank, tank.get_var('LOCKEDSTATE') == 0)


def op_if_scanner_functional(state, tank):
    """0x1C: If scanner is functional then branch."""
    do_branch(tank, tank.get_var('SCANDAMAGE') < 100)


def op_if_scanner_not_functional(state, tank):
    """0x1D: If scanner is not functional then branch."""
    do_branch(tank, tank.get_var('SCANDAMAGE') >= 100)


def op_fire_at_enemy_tank(state, tank):
    """0x1E: Fire at last scanned enemy tank position."""
    fire_weapon(state, tank, tank.get_var('ENEMYY'), tank.get_var('ENEMYX'))


def op_detect_obstruction_at_dir(state, tank):
    """0x1F: Detect obstruction at a given direction."""
    direction = read_var_or_value(tank)
    tank_y = tank.get_var('TANKY')
    tank_x = tank.get_var('TANKX')
    tank.needed_cycles = 4
    for dist in range(1, 4):
        cy = tank_y + DIR_DY[direction % 8] * dist
        cx = tank_x + DIR_DX[direction % 8] * dist
        if not (0 <= cy < 64 and 0 <= cx < 64):
            break
        tile_type = state.battlefield.get_type(cy, cx)
        if tile_type >= OBJECT_TYPE_WATER or state.battlefield.is_occupied_by_tank(cy, cx):
            tank.set_var('OBSTACLEX', cx)
            tank.set_var('OBSTACLEY', cy)
            tank.set_var('OBSTACLEDIST', dist)
            tank.set_var('OBSTACLETYPE', tile_type)
            return
    tank.set_var('OBSTACLEDIST', 0)
    tank.set_var('OBSTACLETYPE', 0)


def op_detect_at_tank_dir(state, tank):
    """0x20: Detect obstruction at tank direction."""
    direction = tank.get_var('TANKDIR')
    tank_y = tank.get_var('TANKY')
    tank_x = tank.get_var('TANKX')
    tank.needed_cycles = 4
    for dist in range(1, 4):
        cy = tank_y + DIR_DY[direction] * dist
        cx = tank_x + DIR_DX[direction] * dist
        if not (0 <= cy < 64 and 0 <= cx < 64):
            break
        tile_type = state.battlefield.get_type(cy, cx)
        if tile_type >= OBJECT_TYPE_WATER or state.battlefield.is_occupied_by_tank(cy, cx):
            tank.set_var('OBSTACLEX', cx)
            tank.set_var('OBSTACLEY', cy)
            tank.set_var('OBSTACLEDIST', dist)
            tank.set_var('OBSTACLETYPE', tile_type)
            return
    tank.set_var('OBSTACLEDIST', 0)
    tank.set_var('OBSTACLETYPE', 0)


def op_jam_scanner(state, tank):
    """0x21: Jam enemy scanner signal."""
    tank.needed_cycles = 8


def op_if_being_scanned(state, tank):
    """0x22: If tank is being scanned then branch."""
    do_branch(tank, False)  # simplified


def op_lock_scanner(state, tank):
    """0x23: Lock scanner on target."""
    if tank.special_items[SPECIAL_SCANNER_LOCK]:
        tank.set_var('LOCKEDSTATE', 1)
    tank.needed_cycles = 5


def op_unlock_scanner(state, tank):
    """0x24: Unlock scanner."""
    tank.set_var('LOCKEDSTATE', 0)
    tank.needed_cycles = 5


def op_launch_remote(state, tank):
    """0x19: Launch remote scanner."""
    if tank.get_var('REMOTESLEFT') > 0:
        tank.set_var('REMOTESLEFT', tank.get_var('REMOTESLEFT') - 1)
        # Find nearest enemy and set ENEMYX/Y
        tank_y = tank.get_var('TANKY')
        tank_x = tank.get_var('TANKX')
        best_dist = 999
        for i, other in enumerate(state.tanks):
            if other.is_dead or other.team == tank.team:
                continue
            d = calc_distance(tank_y, tank_x, other.get_var('TANKY'), other.get_var('TANKX'))
            if d < best_dist:
                best_dist = d
                tank.set_var('ENEMYX', other.get_var('TANKX'))
                tank.set_var('ENEMYY', other.get_var('TANKY'))
                tank.set_var('ENEMYDIST', d)
    tank.needed_cycles = 15


def op_if_enemy_found(state, tank):
    """0x25: If enemy tank was found (by scan) then branch."""
    do_branch(tank, tank.get_var('ENEMYDIST') > 0)


def op_if_enemy_not_found(state, tank):
    """0x26: If enemy tank was not found then branch."""
    do_branch(tank, tank.get_var('ENEMYDIST') == 0)


def op_if_movement_obstructed(state, tank):
    """0x27: If movement is obstructed then branch."""
    direction = tank.get_var('TANKDIR')
    ny = tank.get_var('TANKY') + DIR_DY[direction]
    nx = tank.get_var('TANKX') + DIR_DX[direction]
    obstructed = False
    if not (0 <= ny < 64 and 0 <= nx < 64):
        obstructed = True
    else:
        tile_type = state.battlefield.get_type(ny, nx)
        obstructed = (tile_type >= OBJECT_TYPE_WATER or
                      state.battlefield.is_occupied_by_tank(ny, nx))
    do_branch(tank, obstructed)


def op_if_movement_not_obstructed(state, tank):
    """0x28: If movement is not obstructed then branch."""
    direction = tank.get_var('TANKDIR')
    ny = tank.get_var('TANKY') + DIR_DY[direction]
    nx = tank.get_var('TANKX') + DIR_DX[direction]
    clear = True
    if not (0 <= ny < 64 and 0 <= nx < 64):
        clear = False
    else:
        tile_type = state.battlefield.get_type(ny, nx)
        clear = (tile_type < OBJECT_TYPE_WATER and
                 not state.battlefield.is_occupied_by_tank(ny, nx))
    do_branch(tank, clear)


def op_if_scanner_aligned(state, tank):
    """0x29: If scanner is aligned with tank then branch."""
    do_branch(tank, tank.get_var('SCANDIR') == tank.get_var('TANKDIR'))


def op_if_scanner_not_aligned(state, tank):
    """0x2A: If scanner is not aligned then branch."""
    do_branch(tank, tank.get_var('SCANDIR') != tank.get_var('TANKDIR'))


def op_if_weapon_functional(state, tank):
    """0x2B: If weapon is functional then branch."""
    do_branch(tank, tank.get_var('WEAPDAMAGE') < 100)


def op_if_weapon_not_functional(state, tank):
    """0x2C: If weapon is not functional then branch."""
    do_branch(tank, tank.get_var('WEAPDAMAGE') >= 100)


def op_if_tank_facing_enemy(state, tank):
    """0x2D: If tank is facing enemy tank then branch."""
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYY'), tank.get_var('ENEMYX'))
    do_branch(tank, tank.get_var('TANKDIR') == d)


def op_if_tank_not_facing_enemy(state, tank):
    """0x2E: If tank is not facing enemy then branch."""
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYY'), tank.get_var('ENEMYX'))
    do_branch(tank, tank.get_var('TANKDIR') != d)


def op_detect_at_scanner_dir(state, tank):
    """0x1F variant: Detect obstruction at scanner direction."""
    direction = tank.get_var('SCANDIR')
    tank_y = tank.get_var('TANKY')
    tank_x = tank.get_var('TANKX')
    tank.needed_cycles = 4
    for dist in range(1, 4):
        cy = tank_y + DIR_DY[direction] * dist
        cx = tank_x + DIR_DX[direction] * dist
        if not (0 <= cy < 64 and 0 <= cx < 64):
            break
        tile_type = state.battlefield.get_type(cy, cx)
        if tile_type >= OBJECT_TYPE_WATER or state.battlefield.is_occupied_by_tank(cy, cx):
            tank.set_var('OBSTACLEX', cx)
            tank.set_var('OBSTACLEY', cy)
            tank.set_var('OBSTACLEDIST', dist)
            tank.set_var('OBSTACLETYPE', tile_type)
            return
    tank.set_var('OBSTACLEDIST', 0)
    tank.set_var('OBSTACLETYPE', 0)


# Comparison operators
COMPARE_OPS = {
    0: lambda a, b: a == b,      # =
    1: lambda a, b: a != b,      # <>
    2: lambda a, b: a < b,       # <
    3: lambda a, b: a > b,       # >
    4: lambda a, b: a >= b,      # >=
    5: lambda a, b: a <= b,      # <=
}


def op_if_var_cmp_value(state, tank):
    """0x33: If var op value then branch."""
    a = read_var_or_value(tank)
    cmp_op = read_byte(tank)
    b = read_var_or_value(tank)
    result = COMPARE_OPS.get(cmp_op, lambda a, b: False)(a & 0xFF, b & 0xFF)
    do_branch(tank, result)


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


def op_turn_tank_right(state, tank):
    """0x24/variant: Turn tank right N positions."""
    n = read_var_or_value(tank)
    tank.set_var('TANKDIR', (tank.get_var('TANKDIR') + n) % 8)
    tank.needed_cycles = 16


def op_turn_to_direction(state, tank):
    """0x25/variant: Turn tank to specific direction."""
    direction = read_var_or_value(tank)
    tank.set_var('TANKDIR', direction % 8)
    tank.needed_cycles = 16


def op_turn_to_xy(state, tank):
    """Turn tank to face coordinates."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'), y, x)
    tank.set_var('TANKDIR', d)
    tank.needed_cycles = 16


def op_align_tank_with_scanner(state, tank):
    """Align tank direction with scanner direction."""
    tank.set_var('TANKDIR', tank.get_var('SCANDIR'))
    tank.needed_cycles = 16


def op_align_scanner_with_tank(state, tank):
    """Align scanner direction with tank direction."""
    tank.set_var('SCANDIR', tank.get_var('TANKDIR'))
    tank.needed_cycles = 16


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


def op_if_within_weapon_range(state, tank):
    """If enemy is within weapon range then branch."""
    do_branch(tank, 0 < tank.get_var('ENEMYDIST') <= WEAPON_MAX_RANGE)


def op_if_beyond_weapon_range(state, tank):
    """If enemy is beyond weapon range then branch."""
    do_branch(tank, tank.get_var('ENEMYDIST') > WEAPON_MAX_RANGE)


def op_if_obstruction_is_enemy_hq(state, tank):
    """If last obstruction is enemy HQ then branch."""
    do_branch(tank, tank.get_var('OBSTACLETYPE') == OBJECT_TYPE_HOUSES_HQ)


def op_self_destruct(state, tank):
    """Self-destruct the cybertank."""
    tank.set_var('ISDEAD', 1)
    tank.is_dead = True


def op_beep(state, tank):
    """Beep (no-op in our implementation)."""
    pass


def op_break(state, tank):
    """Debugger breakpoint (no-op)."""
    pass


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


def op_fire_at_tank_dir(state, tank):
    """Fire at tank direction."""
    d = tank.get_var('TANKDIR')
    ty = clamp(tank.get_var('TANKY') + DIR_DY[d] * 4, 0, 63)
    tx = clamp(tank.get_var('TANKX') + DIR_DX[d] * 4, 0, 63)
    fire_weapon(state, tank, ty, tx)


def op_fire_at_scanner_dir(state, tank):
    """Fire at scanner direction."""
    d = tank.get_var('SCANDIR')
    ty = clamp(tank.get_var('TANKY') + DIR_DY[d] * 4, 0, 63)
    tx = clamp(tank.get_var('TANKX') + DIR_DX[d] * 4, 0, 63)
    fire_weapon(state, tank, ty, tx)


def op_fire_at_enemy_hq(state, tank):
    """Fire at enemy HQ."""
    fire_weapon(state, tank, tank.get_var('ENEMYHQY'), tank.get_var('ENEMYHQX'))


def op_rotate_scanner_to_face_enemy(state, tank):
    """Rotate scanner to face last scanned enemy."""
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYY'), tank.get_var('ENEMYX'))
    tank.set_var('SCANDIR', d)
    tank.needed_cycles = 16


def op_rotate_scanner_to_xy(state, tank):
    """Rotate scanner to face X,Y coordinates."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'), y, x)
    tank.set_var('SCANDIR', d)
    tank.needed_cycles = 16


def op_rotate_scanner_to_face_enemy_hq(state, tank):
    """Rotate scanner to face enemy HQ."""
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYHQY'), tank.get_var('ENEMYHQX'))
    tank.set_var('SCANDIR', d)
    tank.needed_cycles = 16


def op_if_facing_xy(state, tank):
    """If tank is facing X,Y then branch."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'), y, x)
    do_branch(tank, tank.get_var('TANKDIR') == d)


def op_if_not_facing_xy(state, tank):
    """If tank is not facing X,Y then branch."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'), y, x)
    do_branch(tank, tank.get_var('TANKDIR') != d)


def op_if_facing_enemy_hq(state, tank):
    """If tank is facing enemy HQ then branch."""
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYHQY'), tank.get_var('ENEMYHQX'))
    do_branch(tank, tank.get_var('TANKDIR') == d)


def op_if_not_facing_enemy_hq(state, tank):
    """If tank is not facing enemy HQ then branch."""
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYHQY'), tank.get_var('ENEMYHQX'))
    do_branch(tank, tank.get_var('TANKDIR') != d)


def op_commlink_on(state, tank):
    """Switch CommLink on."""
    pass  # simplified


def op_commlink_off(state, tank):
    """Switch CommLink off."""
    pass  # simplified


def op_transmit_code(state, tank):
    """Transmit code to team."""
    _ = read_var_or_value(tank)  # consume the code byte


def op_copy_commlink_data(state, tank):
    """Copy CommLink data from ally."""
    pass  # simplified


def op_clear_commlink_data(state, tank):
    """Clear CommLink data."""
    pass  # simplified


def op_if_remote_available(state, tank):
    """If remote scanner is available then branch."""
    do_branch(tank, tank.get_var('REMOTESLEFT') > 0)


def op_if_remote_unavailable(state, tank):
    """If remote scanner is unavailable then branch."""
    do_branch(tank, tank.get_var('REMOTESLEFT') <= 0)


def op_if_kit_available(state, tank):
    """If repair kit is available then branch."""
    do_branch(tank, tank.get_var('KITSLEFT') > 0)


def op_if_kit_unavailable(state, tank):
    """If repair kit is unavailable then branch."""
    do_branch(tank, tank.get_var('KITSLEFT') <= 0)


def op_repair_internal(state, tank):
    """Repair internal damage."""
    op_repair(state, tank, 'INTDAMAGE')


def op_repair_armor(state, tank):
    """Repair armor damage."""
    op_repair(state, tank, 'ARMORDAMAGE')


def op_repair_weapon(state, tank):
    """Repair weapon damage."""
    op_repair(state, tank, 'WEAPDAMAGE')


def op_if_obj_within_range(state, tank):
    """If closest object is within weapon range then branch."""
    do_branch(tank, 0 < tank.get_var('OBJDIST') <= WEAPON_MAX_RANGE)


def op_if_obj_beyond_range(state, tank):
    """If closest object is beyond weapon range then branch."""
    do_branch(tank, tank.get_var('OBJDIST') > WEAPON_MAX_RANGE)


def op_if_hq_within_range(state, tank):
    """If enemy HQ is within weapon range then branch."""
    do_branch(tank, 0 < tank.get_var('ENEMYHQDIST') <= WEAPON_MAX_RANGE)


def op_if_hq_beyond_range(state, tank):
    """If enemy HQ is beyond weapon range then branch."""
    do_branch(tank, tank.get_var('ENEMYHQDIST') > WEAPON_MAX_RANGE)


def op_if_obstruction_ally_hq(state, tank):
    """If obstruction is ally HQ then branch."""
    do_branch(tank, False)  # simplified


def op_if_var_cmp_var_plus(state, tank):
    """If var = varA + # then branch."""
    a = read_var_or_value(tank)
    cmp_op = read_byte(tank)
    b = read_var_or_value(tank)
    c = read_var_or_value(tank)
    result = COMPARE_OPS.get(cmp_op, lambda a, b: False)(a & 0xFF, (b + c) & 0xFF)
    do_branch(tank, result)


def op_if_var_cmp_var_minus(state, tank):
    """If var = varA - # then branch."""
    a = read_var_or_value(tank)
    cmp_op = read_byte(tank)
    b = read_var_or_value(tank)
    c = read_var_or_value(tank)
    result = COMPARE_OPS.get(cmp_op, lambda a, b: False)(a & 0xFF, max(0, b - c) & 0xFF)
    do_branch(tank, result)


def op_goto(state, tank):
    """Goto (same as branch_to)."""
    op_branch_to(state, tank)


def op_gosub(state, tank):
    """Gosub (same as do_gosub)."""
    op_do_gosub(state, tank)


def op_key_pressed(state, tank):
    """If key is pressed then branch (manual control)."""
    _ = read_byte(tank)  # consume key code
    do_branch(tank, False)  # no keyboard in sim mode


def op_scan_for_enemy_hq_xy(state, tank):
    """Scan for enemy HQ at specific coordinates."""
    do_scan(state, tank, 'enemy_hq')


# ================================================================
# OPCODE DISPATCH TABLE
# ================================================================

# Build the 108-entry opcode table (0x00–0x6B)
# Many opcodes map to the same handler with slight variations.
# Unimplemented opcodes default to op_nop.

OPCODE_TABLE = [op_nop] * 108

# Movement
OPCODE_TABLE[0x01] = op_move_forward
OPCODE_TABLE[0x02] = op_move_backward

# Firing
OPCODE_TABLE[0x03] = op_fire_at_closest_object
OPCODE_TABLE[0x04] = op_fire_at_obstruction
OPCODE_TABLE[0x05] = op_fire_at_xy
OPCODE_TABLE[0x1E] = op_fire_at_enemy_tank
OPCODE_TABLE[0x3E] = op_fire_at_tank_dir
OPCODE_TABLE[0x3F] = op_fire_at_scanner_dir
OPCODE_TABLE[0x3D] = op_fire_at_enemy_hq

# Scanning
OPCODE_TABLE[0x06] = op_scan_for_enemy_tank
OPCODE_TABLE[0x07] = op_scan_for_closest_object
OPCODE_TABLE[0x0D] = op_scan_for_enemy_hq

# Scanner rotation
OPCODE_TABLE[0x08] = op_rotate_scanner_left
OPCODE_TABLE[0x18] = op_rotate_scanner_right
OPCODE_TABLE[0x17] = op_rotate_scanner_to
OPCODE_TABLE[0x38] = op_rotate_scanner_to_xy
OPCODE_TABLE[0x39] = op_rotate_scanner_to_face_enemy
OPCODE_TABLE[0x3A] = op_rotate_scanner_to_face_enemy_hq
OPCODE_TABLE[0x2D] = op_align_scanner_with_tank

# Tank turning
OPCODE_TABLE[0x0A] = op_turn_tank_left
OPCODE_TABLE[0x24] = op_turn_tank_right
OPCODE_TABLE[0x25] = op_turn_to_direction
OPCODE_TABLE[0x26] = op_turn_to_xy
OPCODE_TABLE[0x0B] = op_turn_to_face_enemy_hq
OPCODE_TABLE[0x0C] = op_turn_to_face_enemy_tank
OPCODE_TABLE[0x2E] = op_align_tank_with_scanner

# Detection
OPCODE_TABLE[0x1F] = op_detect_obstruction_at_dir
OPCODE_TABLE[0x20] = op_detect_at_tank_dir
OPCODE_TABLE[0x27] = op_if_movement_obstructed
OPCODE_TABLE[0x28] = op_if_movement_not_obstructed

# Shield
OPCODE_TABLE[0x12] = op_if_shield_up
OPCODE_TABLE[0x13] = op_if_shield_down
OPCODE_TABLE[0x14] = op_raise_shield
OPCODE_TABLE[0x15] = op_lower_shield

# Scanner status
OPCODE_TABLE[0x1A] = op_if_scanner_locked
OPCODE_TABLE[0x1B] = op_if_scanner_unlocked
OPCODE_TABLE[0x1C] = op_if_scanner_functional
OPCODE_TABLE[0x1D] = op_if_scanner_not_functional
OPCODE_TABLE[0x23] = op_lock_scanner
OPCODE_TABLE[0x29] = op_if_scanner_aligned
OPCODE_TABLE[0x2A] = op_if_scanner_not_aligned

# Enemy detection conditionals
OPCODE_TABLE[0x09] = op_if_not_being_scanned
OPCODE_TABLE[0x22] = op_if_being_scanned
OPCODE_TABLE[0x0E] = op_if_treads_functional
OPCODE_TABLE[0x0F] = op_if_treads_not_functional
OPCODE_TABLE[0x10] = op_if_fuel_remaining
OPCODE_TABLE[0x11] = op_if_fuel_empty
OPCODE_TABLE[0x2B] = op_if_weapon_functional
OPCODE_TABLE[0x2C] = op_if_weapon_not_functional

# Scan results
OPCODE_TABLE[0x19] = op_launch_remote
OPCODE_TABLE[0x21] = op_jam_scanner

# Tank found conditionals
OPCODE_TABLE[0x35] = op_if_enemy_found
OPCODE_TABLE[0x30] = op_if_enemy_not_found

# Range conditionals
OPCODE_TABLE[0x31] = op_if_within_weapon_range
OPCODE_TABLE[0x32] = op_if_beyond_weapon_range
OPCODE_TABLE[0x2F] = op_if_tank_facing_enemy
OPCODE_TABLE[0x3B] = op_if_tank_not_facing_enemy

# Variable operations
OPCODE_TABLE[0x33] = op_if_var_cmp_value
OPCODE_TABLE[0x34] = op_set_var
OPCODE_TABLE[0x36] = op_set_var_plus
OPCODE_TABLE[0x37] = op_set_var_minus

# Flow control
OPCODE_TABLE[0x40] = op_branch_to
OPCODE_TABLE[0x41] = op_do_gosub
OPCODE_TABLE[0x42] = op_resume
OPCODE_TABLE[0x50] = op_goto
OPCODE_TABLE[0x51] = op_gosub

# Repair
OPCODE_TABLE[0x16] = op_repair_treads
OPCODE_TABLE[0x4C] = op_repair_scanner
OPCODE_TABLE[0x4D] = op_repair_internal
OPCODE_TABLE[0x4E] = op_repair_armor
OPCODE_TABLE[0x4F] = op_repair_weapon

# Misc
OPCODE_TABLE[0x43] = op_self_destruct
OPCODE_TABLE[0x44] = op_beep
OPCODE_TABLE[0x45] = op_break
OPCODE_TABLE[0x68] = op_get_random
OPCODE_TABLE[0x69] = op_get_random_to
OPCODE_TABLE[0x6A] = op_get_distance
OPCODE_TABLE[0x6B] = op_scan_for_enemy_hq_xy

# CommLink
OPCODE_TABLE[0x46] = op_commlink_on
OPCODE_TABLE[0x47] = op_commlink_off
OPCODE_TABLE[0x48] = op_transmit_code
OPCODE_TABLE[0x49] = op_copy_commlink_data
OPCODE_TABLE[0x4A] = op_clear_commlink_data
OPCODE_TABLE[0x4B] = op_key_pressed

# Range conditionals for objects/HQ
OPCODE_TABLE[0x52] = op_if_obj_within_range
OPCODE_TABLE[0x53] = op_if_obj_beyond_range
OPCODE_TABLE[0x54] = op_if_hq_within_range
OPCODE_TABLE[0x55] = op_if_hq_beyond_range
OPCODE_TABLE[0x56] = op_if_obstruction_is_enemy_hq
OPCODE_TABLE[0x57] = op_if_obstruction_ally_hq

# Facing conditionals
OPCODE_TABLE[0x58] = op_if_facing_xy
OPCODE_TABLE[0x59] = op_if_not_facing_xy
OPCODE_TABLE[0x5A] = op_if_facing_enemy_hq
OPCODE_TABLE[0x5B] = op_if_not_facing_enemy_hq

# Remote/kit availability
OPCODE_TABLE[0x5C] = op_if_remote_available
OPCODE_TABLE[0x5D] = op_if_remote_unavailable
OPCODE_TABLE[0x5E] = op_if_kit_available
OPCODE_TABLE[0x5F] = op_if_kit_unavailable

# Extended comparisons
OPCODE_TABLE[0x60] = op_if_var_cmp_var_plus
OPCODE_TABLE[0x61] = op_if_var_cmp_var_minus

# Detect at scanner direction
OPCODE_TABLE[0x62] = op_detect_at_scanner_dir

# Unlock scanner (duplicate slot)
OPCODE_TABLE[0x63] = op_unlock_scanner


# ================================================================
# MAIN SIMULATION TICK
# ================================================================

def run_one_tick(state):
    """Process one round of opcodes for all tanks.

    Direct translation of SIM_opcode_processing() from Ghidra.
    """
    any_action = False
    state.idle_counter += 1

    for i, tank in enumerate(state.tanks):
        if tank.is_dead:
            continue

        # Accelerator: skip alternating rounds unless cycle debt < 11
        if state.toggle_flag:
            if not (tank.special_items[SPECIAL_ACCELERATOR] and tank.needed_cycles < 11):
                continue

        if tank.needed_cycles > 0:
            tank.needed_cycles -= 1
            continue

        any_action = True

        # Only execute opcode if not still moving toward destination
        if (tank.get_var('TANKY') == tank.get_var('TANKDESTY') and
                tank.get_var('TANKX') == tank.get_var('TANKDESTX')):
            # Execute next opcode
            opcode = read_byte(tank)
            if 0 <= opcode <= 0x6B:
                try:
                    OPCODE_TABLE[opcode](state, tank)
                except Exception as e:
                    print(f'VM error: tank={tank.name} opcode=0x{opcode:02x} pc={tank.pc}: {e}')
            else:
                print(f'Invalid opcode 0x{opcode:02x} in {tank.name} at pc={tank.pc - 1}')
                tank.pc = 0  # reset

        # Shield fuel drain
        if tank.shield_up:
            burn_fuel(tank)

        # Process movement
        if tank.get_var('FUELLEVEL') > 0:
            moved = process_movement(state, tank, i)
            # Scanner lock tracking would go here

    # Process deaths
    if any_action:
        for tank in state.tanks:
            if tank.get_var('ISDEAD') and not tank.is_dead:
                tank.is_dead = True
                state.active_count -= 1
                # Clear tank from battlefield
                state.battlefield.clear_tank_flag(tank.get_var('TANKY'), tank.get_var('TANKX'))
                state.add_visual_event('explosion', tank.get_var('TANKX'), tank.get_var('TANKY'))

    state.toggle_flag = not state.toggle_flag

    # Decay visual events
    state.visual_events = [e for e in state.visual_events if e['frame'] < e['max_frames']]
    for e in state.visual_events:
        e['frame'] += 1
