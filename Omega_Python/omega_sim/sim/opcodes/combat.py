"""Weapon firing and damage application opcodes.

Mirrors SIM_tank_fire_weapon and the fire opcodes in OMEGA.PRG.
"""

from omega_sim.config import (
    DIR_DY, DIR_DX,
    HIT_DAMAGE, SHIELD_PROTECTION_SHIFT,
    OBJECT_TYPE_CRATER,
    WEAPON_FIRE_CYCLES, WEAPON_MAX_RANGE,
)
from omega_sim.sim.opcodes._helpers import (
    DIR_MASK, apply_damage, burn_fuel, calc_line_to_destination, dirto,
    clamp, read_var_or_value,
)


# ================================================================
# CORE FIRING LOGIC
# ================================================================

def fire_weapon(state, tank, target_y, target_x):
    """Fire the current tank's weapon at a target position.

    Direct port of SIM_tank_fire_weapon from OMEGA.PRG (decomp line
    14113). Two key details that an earlier impl got wrong:

    1. The projectile path uses ``calc_line_to_destination`` (a
       Bresenham-style line stepper) NOT ``step_toward`` (the
       8-direction movement step). For non-diagonal targets, the
       step_toward path snakes diagonally before going horizontal,
       which makes shots feel like they're going to the wrong tile.

    2. ``SIM_projectile_draw`` is always called after the trace loop,
       independent of whether anything was hit. We queue a 'projectile'
       visual event for every shot so the player sees the trace, then
       optionally an 'explosion' on top if the projectile hit a tank
       or destroyed a tile.
    """
    burn_fuel(tank, state)
    burn_fuel(tank, state)

    if tank.get_var('WEAPDAMAGE') >= 100:
        return
    if tank.weapon == 0:
        return
    if tank.get_var('FUELLEVEL') <= 0:
        return
    if tank.shield_up:
        return

    state.stalltm = 0   # dofire.c:89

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

    tank_y = tank.get_var('TANKY')
    tank_x = tank.get_var('TANKX')

    target_y = clamp(target_y, 0, 63)
    target_x = clamp(target_x, 0, 63)

    iter_y, iter_x = tank_y, tank_x
    hit_tank = False
    hit_obstacle = False

    # Collect the full travel path so the renderer can animate the
    # projectile (or flash the entire beam) from tank to impact point.
    # Without this, every shot was a single point blink at the impact
    # site and cross-field fire was invisible except for the end dot.
    path = []
    for _distance in range(WEAPON_MAX_RANGE):
        iter_y, iter_x = calc_line_to_destination(
            tank_y, tank_x, iter_y, iter_x, target_y, target_x,
        )
        path.append((iter_y, iter_x))
        if state.battlefield.is_occupied_by_tank(iter_y, iter_x):
            hit_tank = True
            break
        # SIM_tank_fire_weapon stops the projectile when the tile type
        # is >= CRATER (``OBJECT_TYPE_CRATER - 1 < type`` in the binary,
        # the same idiom asm-confirmed in SIM_tank_scan's closest-object
        # detection). Craters therefore block shots and provide cover —
        # an earlier impl used ``>= TREE`` so projectiles flew through
        # craters.
        tile_type = state.battlefield.get_type(iter_y, iter_x)
        if tile_type >= OBJECT_TYPE_CRATER:
            hit_obstacle = True
            break

    # Always queue a trail visual so the shot is visible even if it
    # just flew through empty space. The renderer interpolates along
    # ``path`` (for projectiles) or flashes the whole line at once
    # (for lasers/plasma beams).
    # Display only (tnkfire.c draws the shot through flddir/dirto).
    direction = dirto(tank_y, tank_x, iter_y, iter_x) & DIR_MASK
    state.add_visual_trail(anim_type, path, direction)

    if hit_tank:
        target_idx = state.find_tank_at(iter_y, iter_x)
        if target_idx >= 0:
            damage_tank_by_weapon(state, tank, target_idx)
            state.add_visual_event('explosion', iter_x, iter_y)
    elif hit_obstacle:
        state.hitfld(iter_y, iter_x)   # usefuel.c hitfld
        state.add_visual_event('explosion', iter_x, iter_y)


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


def _fire_along_direction(state, tank, dir_var):
    """Fire ``WEAPON_MAX_RANGE`` tiles ahead in ``dir_var``'s heading.

    Used by both the ``Fire At Tank Direction`` and ``Fire At Scanner
    Direction`` opcodes — they only differ in which direction variable
    they read. The target is clamped to the battlefield because
    ``fire_weapon`` already clamps internally; the duplication keeps
    arithmetic in one place.
    """
    d = tank.get_var(dir_var)
    ty = clamp(tank.get_var('TANKY') + DIR_DY[d] * WEAPON_MAX_RANGE, 0, 63)
    tx = clamp(tank.get_var('TANKX') + DIR_DX[d] * WEAPON_MAX_RANGE, 0, 63)
    fire_weapon(state, tank, ty, tx)


def op_fire_at_tank_dir(state, tank):
    """0x3E: Fire at tank direction."""
    _fire_along_direction(state, tank, 'TANKDIR')


def op_fire_at_scanner_dir(state, tank):
    """0x3F: Fire at scanner direction."""
    _fire_along_direction(state, tank, 'SCANDIR')


def op_fire_at_enemy_hq(state, tank):
    """0x3D: Fire at enemy HQ."""
    fire_weapon(state, tank, tank.get_var('ENEMYHQY'), tank.get_var('ENEMYHQX'))
