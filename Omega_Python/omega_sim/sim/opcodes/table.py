"""108-slot opcode dispatch table.

Maps each p-code opcode (0x00–0x6B) to its handler function. Slots that
have no known opcode in the original game default to ``op_nop``.
"""

from omega_sim.sim.opcodes import combat, conditionals, control, movement, scanning, special


OPCODE_TABLE = [control.op_nop] * 108

# ---------------------------------------------------------------- movement
OPCODE_TABLE[0x01] = movement.op_move_forward
OPCODE_TABLE[0x02] = movement.op_move_backward

# ---------------------------------------------------------------- firing
OPCODE_TABLE[0x03] = combat.op_fire_at_closest_object
OPCODE_TABLE[0x04] = combat.op_fire_at_obstruction
OPCODE_TABLE[0x05] = combat.op_fire_at_xy
OPCODE_TABLE[0x1E] = combat.op_fire_at_enemy_tank
OPCODE_TABLE[0x3D] = combat.op_fire_at_enemy_hq
OPCODE_TABLE[0x3E] = combat.op_fire_at_tank_dir
OPCODE_TABLE[0x3F] = combat.op_fire_at_scanner_dir

# ---------------------------------------------------------------- scanning
OPCODE_TABLE[0x06] = scanning.op_scan_for_enemy_tank
OPCODE_TABLE[0x07] = scanning.op_scan_for_closest_object
OPCODE_TABLE[0x0D] = scanning.op_scan_for_enemy_hq
OPCODE_TABLE[0x6B] = scanning.op_scan_for_enemy_hq_xy

# ---------------------------------------------------------------- scanner rotation
OPCODE_TABLE[0x08] = scanning.op_rotate_scanner_left
OPCODE_TABLE[0x17] = scanning.op_rotate_scanner_to
OPCODE_TABLE[0x18] = scanning.op_rotate_scanner_right
OPCODE_TABLE[0x2D] = scanning.op_align_scanner_with_tank
OPCODE_TABLE[0x38] = scanning.op_rotate_scanner_to_xy
OPCODE_TABLE[0x39] = scanning.op_rotate_scanner_to_face_enemy
OPCODE_TABLE[0x3A] = scanning.op_rotate_scanner_to_face_enemy_hq

# ---------------------------------------------------------------- scanner lock + detect
OPCODE_TABLE[0x1F] = scanning.op_detect_obstruction_at_dir
OPCODE_TABLE[0x20] = scanning.op_detect_at_tank_dir
OPCODE_TABLE[0x23] = scanning.op_lock_scanner
OPCODE_TABLE[0x62] = scanning.op_detect_at_scanner_dir
OPCODE_TABLE[0x63] = scanning.op_unlock_scanner

# ---------------------------------------------------------------- tank turning
OPCODE_TABLE[0x0A] = movement.op_turn_tank_left
OPCODE_TABLE[0x0B] = movement.op_turn_to_face_enemy_hq
OPCODE_TABLE[0x0C] = movement.op_turn_to_face_enemy_tank
OPCODE_TABLE[0x24] = movement.op_turn_tank_right
OPCODE_TABLE[0x25] = movement.op_turn_to_direction
OPCODE_TABLE[0x26] = movement.op_turn_to_xy
OPCODE_TABLE[0x2E] = movement.op_align_tank_with_scanner

# ---------------------------------------------------------------- shield
OPCODE_TABLE[0x14] = special.op_raise_shield
OPCODE_TABLE[0x15] = special.op_lower_shield

# ---------------------------------------------------------------- repair
OPCODE_TABLE[0x16] = special.op_repair_treads
OPCODE_TABLE[0x4C] = special.op_repair_scanner
OPCODE_TABLE[0x4D] = special.op_repair_internal
OPCODE_TABLE[0x4E] = special.op_repair_armor
OPCODE_TABLE[0x4F] = special.op_repair_weapon

# ---------------------------------------------------------------- special items
OPCODE_TABLE[0x19] = special.op_launch_remote
OPCODE_TABLE[0x21] = special.op_jam_scanner

# ---------------------------------------------------------------- conditionals: chassis health
OPCODE_TABLE[0x0E] = conditionals.op_if_treads_functional
OPCODE_TABLE[0x0F] = conditionals.op_if_treads_not_functional
OPCODE_TABLE[0x10] = conditionals.op_if_fuel_remaining
OPCODE_TABLE[0x11] = conditionals.op_if_fuel_empty
OPCODE_TABLE[0x2B] = conditionals.op_if_weapon_functional
OPCODE_TABLE[0x2C] = conditionals.op_if_weapon_not_functional

# ---------------------------------------------------------------- conditionals: shield + scanner
OPCODE_TABLE[0x12] = conditionals.op_if_shield_up
OPCODE_TABLE[0x13] = conditionals.op_if_shield_down
OPCODE_TABLE[0x09] = conditionals.op_if_not_being_scanned
OPCODE_TABLE[0x22] = conditionals.op_if_being_scanned
OPCODE_TABLE[0x1A] = conditionals.op_if_scanner_locked
OPCODE_TABLE[0x1B] = conditionals.op_if_scanner_unlocked
OPCODE_TABLE[0x1C] = conditionals.op_if_scanner_functional
OPCODE_TABLE[0x1D] = conditionals.op_if_scanner_not_functional
OPCODE_TABLE[0x29] = conditionals.op_if_scanner_aligned
OPCODE_TABLE[0x2A] = conditionals.op_if_scanner_not_aligned

# ---------------------------------------------------------------- conditionals: movement / facing / range
OPCODE_TABLE[0x27] = conditionals.op_if_movement_obstructed
OPCODE_TABLE[0x28] = conditionals.op_if_movement_not_obstructed
OPCODE_TABLE[0x2F] = conditionals.op_if_tank_facing_enemy
OPCODE_TABLE[0x30] = conditionals.op_if_enemy_not_found
OPCODE_TABLE[0x31] = conditionals.op_if_within_weapon_range
OPCODE_TABLE[0x32] = conditionals.op_if_beyond_weapon_range
OPCODE_TABLE[0x35] = conditionals.op_if_enemy_found
OPCODE_TABLE[0x3B] = conditionals.op_if_tank_not_facing_enemy
OPCODE_TABLE[0x52] = conditionals.op_if_obj_within_range
OPCODE_TABLE[0x53] = conditionals.op_if_obj_beyond_range
OPCODE_TABLE[0x54] = conditionals.op_if_hq_within_range
OPCODE_TABLE[0x55] = conditionals.op_if_hq_beyond_range
OPCODE_TABLE[0x56] = conditionals.op_if_obstruction_is_enemy_hq
OPCODE_TABLE[0x57] = conditionals.op_if_obstruction_ally_hq
OPCODE_TABLE[0x58] = conditionals.op_if_facing_xy
OPCODE_TABLE[0x59] = conditionals.op_if_not_facing_xy
OPCODE_TABLE[0x5A] = conditionals.op_if_facing_enemy_hq
OPCODE_TABLE[0x5B] = conditionals.op_if_not_facing_enemy_hq

# ---------------------------------------------------------------- conditionals: resource availability
OPCODE_TABLE[0x5C] = conditionals.op_if_remote_available
OPCODE_TABLE[0x5D] = conditionals.op_if_remote_unavailable
OPCODE_TABLE[0x5E] = conditionals.op_if_kit_available
OPCODE_TABLE[0x5F] = conditionals.op_if_kit_unavailable

# ---------------------------------------------------------------- variable + comparison
OPCODE_TABLE[0x33] = conditionals.op_if_var_cmp_value
OPCODE_TABLE[0x60] = conditionals.op_if_var_cmp_var_plus
OPCODE_TABLE[0x61] = conditionals.op_if_var_cmp_var_minus
OPCODE_TABLE[0x34] = control.op_set_var
OPCODE_TABLE[0x36] = control.op_set_var_plus
OPCODE_TABLE[0x37] = control.op_set_var_minus

# ---------------------------------------------------------------- flow control
OPCODE_TABLE[0x40] = control.op_branch_to
OPCODE_TABLE[0x41] = control.op_do_gosub
OPCODE_TABLE[0x42] = control.op_resume
OPCODE_TABLE[0x50] = control.op_goto
OPCODE_TABLE[0x51] = control.op_gosub

# ---------------------------------------------------------------- misc
OPCODE_TABLE[0x43] = control.op_self_destruct
OPCODE_TABLE[0x44] = control.op_beep
OPCODE_TABLE[0x45] = control.op_break
OPCODE_TABLE[0x68] = control.op_get_random
OPCODE_TABLE[0x69] = control.op_get_random_to
OPCODE_TABLE[0x6A] = control.op_get_distance

# ---------------------------------------------------------------- commlink + key
OPCODE_TABLE[0x46] = special.op_commlink_on
OPCODE_TABLE[0x47] = special.op_commlink_off
OPCODE_TABLE[0x48] = special.op_transmit_code
OPCODE_TABLE[0x49] = special.op_copy_commlink_data
OPCODE_TABLE[0x4A] = special.op_clear_commlink_data
OPCODE_TABLE[0x4B] = special.op_key_pressed
