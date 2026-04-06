"""Weapon firing and damage application opcodes.

Mirrors SIM_tank_fire_weapon and the fire opcodes in OMEGA.PRG.
"""

from omega_sim.config import (
    DIR_DY, DIR_DX,
    HIT_DAMAGE, SHIELD_PROTECTION_SHIFT,
    OBJECT_TYPE_TREE,
    WEAPON_FIRE_CYCLES, WEAPON_MAX_RANGE,
)
from omega_sim.sim.opcodes._helpers import (
    apply_damage, burn_fuel, calc_direction_to, clamp,
    read_var_or_value, step_toward,
)


# ================================================================
# CORE FIRING LOGIC
# ================================================================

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

    # Cycle cost depends on weapon type
    tank.needed_cycles = WEAPON_FIRE_CYCLES[tank.weapon]

    # Determine projectile animation type
    weapon = tank.weapon
    if weapon <= 3 or weapon == 8:  # Piercing, Explosive, HEAT, Nuke
        anim_type = 'projectile'
    elif weapon <= 5:  # Laser, Turbo Laser
        anim_type = 'laser'
    else:                            # Gauss, Plasma
        anim_type = 'plasma'

    cur_y = tank.get_var('TANKY')
    cur_x = tank.get_var('TANKX')
    hit_y, hit_x = cur_y, cur_x

    target_y = clamp(target_y, 0, 63)
    target_x = clamp(target_x, 0, 63)

    for _distance in range(WEAPON_MAX_RANGE):
        hit_y, hit_x = step_toward(cur_y, cur_x, target_y, target_x)
        cur_y, cur_x = hit_y, hit_x

        # Tank hit
        if state.battlefield.is_occupied_by_tank(hit_y, hit_x):
            target_idx = state.find_tank_at(hit_y, hit_x)
            if target_idx >= 0:
                damage_tank_by_weapon(state, tank, target_idx)
                state.add_visual_event('explosion', hit_x, hit_y)
            return

        # Obstacle hit
        tile_type = state.battlefield.get_type(hit_y, hit_x)
        if tile_type >= OBJECT_TYPE_TREE:
            state.battlefield.destroy_tile(hit_y, hit_x)
            state.add_visual_event('explosion', hit_x, hit_y)
            return

    # Reached max range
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
# FIRE OPCODES
# ================================================================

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


def op_fire_at_enemy_tank(state, tank):
    """0x1E: Fire at last scanned enemy tank position."""
    fire_weapon(state, tank, tank.get_var('ENEMYY'), tank.get_var('ENEMYX'))


def op_fire_at_tank_dir(state, tank):
    """0x3E: Fire at tank direction."""
    d = tank.get_var('TANKDIR')
    ty = clamp(tank.get_var('TANKY') + DIR_DY[d] * 4, 0, 63)
    tx = clamp(tank.get_var('TANKX') + DIR_DX[d] * 4, 0, 63)
    fire_weapon(state, tank, ty, tx)


def op_fire_at_scanner_dir(state, tank):
    """0x3F: Fire at scanner direction."""
    d = tank.get_var('SCANDIR')
    ty = clamp(tank.get_var('TANKY') + DIR_DY[d] * 4, 0, 63)
    tx = clamp(tank.get_var('TANKX') + DIR_DX[d] * 4, 0, 63)
    fire_weapon(state, tank, ty, tx)


def op_fire_at_enemy_hq(state, tank):
    """0x3D: Fire at enemy HQ."""
    fire_weapon(state, tank, tank.get_var('ENEMYHQY'), tank.get_var('ENEMYHQX'))
