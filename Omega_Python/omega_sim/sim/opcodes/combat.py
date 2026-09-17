"""Weapon firing and damage application opcodes.

dofire.c (the shot), usefuel.c hittnk (the damage) and the fireops.c
FIRE opcodes.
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
    """dofire.c dofire(): fire the running tank's weapon at (row, col).

    Two usefuel() calls, then the gates (weapon damage, no weapon, no
    fuel, shield up), the stall reset and the weapon's wait (CY_SHELL,
    CY_BEAM or CY_GAUSS). The target is clipped to the map (fldclip)
    and the shot walks at most four stpline() steps, stopping on a
    tank bit or on terrain of class TT_DEBRIS or higher. The square it
    ends on is hit: hittnk() for a tank, hitfld() for anything else.

    The trail and explosion events are for the renderer only
    (tnkfire.c draws the shot).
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

    # dofire.c:90-107: the wait by weapon; a part number the switch
    # has no case for leaves tr_wait alone.
    if 1 <= tank.weapon < len(WEAPON_FIRE_CYCLES):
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

    # dofire.c:121-124: ``if (t & FM_TANK) hittnk(r, c); else
    # hitfld(r, c);`` -- the square the walk ended on is always hit,
    # also when the shot ran its four steps or reached its target over
    # open terrain: ground becomes a crater, a bridge falls into the
    # water (hitfld leaves only walls and water alone).
    if hit_tank:
        target_idx = state.find_tank_at(iter_y, iter_x)
        # hittnk() reports a missing tank through Error(); unreachable
        # while FM_TANK follows the roster (see tnkmove).
        if target_idx >= 0:
            damage_tank_by_weapon(state, tank, target_idx)
            state.add_visual_event('explosion', iter_x, iter_y)
    else:
        state.hitfld(iter_y, iter_x)   # usefuel.c hitfld
        if hit_obstacle:
            state.add_visual_event('explosion', iter_x, iter_y)


def damage_tank_by_weapon(state, attacker, target_idx):
    """usefuel.c hittnk(): the five tnkhurt() calls of a hit.

        wpn = tr_part[PART_WEAPON] - 1;
        for (i = 0; i < 5; i++) {
            dmg = hitdmg[i][wpn];
            if (INVGet(tank, R_SHIELDUP)) dmg >>= shldsft[wpn];
            tnkhurt(tank, hitreg[i], dmg);
        }

    hitreg is INT, ARMOR, TREAD, WEAP, SCAN (operand.c:247). The nuke
    has no area effect.
    """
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
    """Opcode 3: Fire weapon at last scanned closest object."""
    fire_weapon(state, tank, tank.get_var('OBJY'), tank.get_var('OBJX'))


def op_fire_at_obstruction(state, tank):
    """Opcode 92: Fire weapon at last detected obstruction."""
    fire_weapon(state, tank, tank.get_var('OBSTACLEY'), tank.get_var('OBSTACLEX'))


def op_fire_at_xy(state, tank):
    """Opcode 53: Fire weapon at specific coordinates."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    fire_weapon(state, tank, y, x)


def op_fire_at_enemy_tank(state, tank):
    """Opcode 30: Fire at last scanned enemy tank position."""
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
    """Opcode 90: Fire at tank direction."""
    _fire_along_direction(state, tank, 'TANKDIR')


def op_fire_at_scanner_dir(state, tank):
    """Opcode 91: Fire at scanner direction."""
    _fire_along_direction(state, tank, 'SCANDIR')


def op_fire_at_enemy_hq(state, tank):
    """Opcode 99: Fire at enemy HQ."""
    fire_weapon(state, tank, tank.get_var('ENEMYHQY'), tank.get_var('ENEMYHQX'))
