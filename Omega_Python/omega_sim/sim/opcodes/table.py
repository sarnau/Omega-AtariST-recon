"""108-slot opcode dispatch table.

The mapping below comes straight from ``NEW_SYN.DAT`` (the game's own
opcode description table used by the disassembler and compiler). Every
entry is tagged with the canonical description and the number of
operand bytes the handler must consume to stay in sync with the
disassembler.

The handler order is operand.c:133 optab[] (0x32d2a), NOPCODE entries
(opcodes.h). Previous revisions of this file had a dispatch table that
did not match NEW_SYN.DAT and happened to be correct only for a
handful of opcodes. That meant most
campaign tanks (PANDA, MIRAGE) eventually hit "Invalid opcode" errors
when their p-code walked past an incorrectly-sized handler. This table
is verified against NEW_SYN.DAT and against the ``PcodeDisassembler``
walks in ``tests/test_disasm_golden.py``.
"""

from omega_sim.sim.opcodes import combat, conditionals, control, movement, scanning, special


# Number of valid opcodes — must match NEW_SYN.DAT exactly. The runtime
# dispatcher in vm.py uses this as the upper bound for invalid-opcode
# rejection, so changing it without also updating NEW_SYN.DAT will let
# bad bytes silently dispatch.
OPCODE_COUNT = 108  # 0x00..0x6B inclusive

# Built up below; ``None`` slots are caught by the post-load validation
# at the bottom of this file so a missed ``_set`` raises at import time
# instead of at the first run that hits the gap.
OPCODE_TABLE = [None] * OPCODE_COUNT


def _set(idx, handler):
    if OPCODE_TABLE[idx] is not None:
        raise AssertionError(
            f'opcode 0x{idx:02x} already assigned to '
            f'{OPCODE_TABLE[idx].__name__}, refusing to overwrite '
            f'with {handler.__name__}'
        )
    OPCODE_TABLE[idx] = handler


# ----------------------------------------------------------------
# 0x00 RESUME                                    (0 operand bytes)
# ----------------------------------------------------------------
_set(0x00, control.op_end)

# ----------------------------------------------------------------
# 0x01 MOVE TANK FORWARD {CONST64}               (+1)
# 0x02 MOVE TANK BACKWARD {CONST64}              (+1)
# ----------------------------------------------------------------
_set(0x01, movement.op_move_forward)
_set(0x02, movement.op_move_backward)

# ----------------------------------------------------------------
# 0x03 FIRE WEAPON AT CLOSEST OBJECT             (0)
# 0x04 SELF DESTRUCT                             (0)
# ----------------------------------------------------------------
_set(0x03, combat.op_fire_at_closest_object)
_set(0x04, control.op_self_destruct)

# ----------------------------------------------------------------
# 0x05 TURN TANK LEFT {CONST8}                   (+1)
# 0x06 TURN TANK RIGHT {CONST8}                  (+1)
# 0x07 TURN TANK TO {CONST8}                     (+1)
# 0x08 TURN TANK TO {CONST64} {CONST64}          (+2)
# ----------------------------------------------------------------
_set(0x05, movement.op_turn_tank_left)
_set(0x06, movement.op_turn_tank_right)
_set(0x07, movement.op_turn_to_direction)
_set(0x08, movement.op_turn_to_xy)

# ----------------------------------------------------------------
# 0x09 IF TANK IS NOT BEING SCANNED THEN         (+2)
# 0x0A DETECT OBSTRUCTION AT {CONST8}            (+1)
# 0x0B TURN TANK TO FACE ENEMY HQ                (0)
# 0x0C TURN TANK TO FACE ENEMY TANK              (0)
# 0x0D SCAN FOR ENEMY HQ                         (0)
# ----------------------------------------------------------------
_set(0x09, conditionals.op_if_not_being_scanned)
_set(0x0A, scanning.op_detect_obstruction_at_dir)
_set(0x0B, movement.op_turn_to_face_enemy_hq)
_set(0x0C, movement.op_turn_to_face_enemy_tank)
_set(0x0D, scanning.op_scan_for_enemy_hq)

# ----------------------------------------------------------------
# 0x0E–0x13 chassis health conditionals          (+2 each)
# ----------------------------------------------------------------
_set(0x0E, conditionals.op_if_treads_functional)
_set(0x0F, conditionals.op_if_treads_not_functional)
_set(0x10, conditionals.op_if_fuel_remaining)
_set(0x11, conditionals.op_if_fuel_empty)
_set(0x12, conditionals.op_if_shield_up)
_set(0x13, conditionals.op_if_shield_down)

# ----------------------------------------------------------------
# 0x14 SCAN FOR CLOSEST OBJECT                   (0)
# 0x15 ROTATE SCANNER LEFT {CONST8}              (+1)
# 0x16 ROTATE SCANNER RIGHT {CONST8}             (+1)
# 0x17 ROTATE SCANNER TO {CONST8}                (+1)
# 0x18 LOCK SCANNER                              (0)
# 0x19 UNLOCK SCANNER                            (0)
# ----------------------------------------------------------------
_set(0x14, scanning.op_scan_for_closest_object)
_set(0x15, scanning.op_rotate_scanner_left)
_set(0x16, scanning.op_rotate_scanner_right)
_set(0x17, scanning.op_rotate_scanner_to)
_set(0x18, scanning.op_lock_scanner)
_set(0x19, scanning.op_unlock_scanner)

# ----------------------------------------------------------------
# 0x1A–0x1D scanner-state conditionals           (+2 each)
# ----------------------------------------------------------------
_set(0x1A, conditionals.op_if_scanner_locked)
_set(0x1B, conditionals.op_if_scanner_unlocked)
_set(0x1C, conditionals.op_if_scanner_functional)
_set(0x1D, conditionals.op_if_scanner_not_functional)

# ----------------------------------------------------------------
# 0x1E FIRE WEAPON AT ENEMY TANK                 (0)
# 0x1F IF WEAPON IS FUNCTIONAL THEN              (+2)
# 0x20 IF WEAPON IS NOT FUNCTIONAL THEN          (+2)
# 0x21 JAM SCANNER SIGNAL                        (0)
# 0x22 IF TANK IS BEING SCANNED THEN             (+2)
# 0x23 LAUNCH REMOTE SCANNER                     (0)
# ----------------------------------------------------------------
_set(0x1E, combat.op_fire_at_enemy_tank)
_set(0x1F, conditionals.op_if_weapon_functional)
_set(0x20, conditionals.op_if_weapon_not_functional)
_set(0x21, special.op_jam_scanner)
_set(0x22, conditionals.op_if_being_scanned)
_set(0x23, special.op_launch_remote)

# ----------------------------------------------------------------
# 0x24 DETECT OBSTRUCTION AT TANK DIRECTION      (0)
# 0x25 DETECT OBSTRUCTION AT SCANNER DIRECTION   (0)
# 0x26 ALIGN TANK WITH SCANNER                   (0)
# ----------------------------------------------------------------
_set(0x24, scanning.op_detect_at_tank_dir)
_set(0x25, scanning.op_detect_at_scanner_dir)
_set(0x26, movement.op_align_tank_with_scanner)

# ----------------------------------------------------------------
# 0x27–0x2E obstructed / aligned / facing / remote  (+2 each)
# ----------------------------------------------------------------
_set(0x27, conditionals.op_if_movement_obstructed)
_set(0x28, conditionals.op_if_movement_not_obstructed)
_set(0x29, conditionals.op_if_scanner_aligned)
_set(0x2A, conditionals.op_if_scanner_not_aligned)
_set(0x2B, conditionals.op_if_tank_facing_enemy)
_set(0x2C, conditionals.op_if_tank_not_facing_enemy)
_set(0x2D, conditionals.op_if_remote_available)
_set(0x2E, conditionals.op_if_remote_unavailable)

# ----------------------------------------------------------------
# 0x2F–0x30 facing-HQ                            (+2 each)
# ----------------------------------------------------------------
_set(0x2F, conditionals.op_if_facing_enemy_hq)
_set(0x30, conditionals.op_if_not_facing_enemy_hq)

# ----------------------------------------------------------------
# 0x31 BRANCH TO {LABEL}                         (+2)
# 0x32 DO {LABEL}                                (+2)
# 0x33 RESUME                                    (0)
# ----------------------------------------------------------------
_set(0x31, control.op_branch_to)
_set(0x32, control.op_do_gosub)
_set(0x33, control.op_resume)

# ----------------------------------------------------------------
# 0x34 {ASSIGNABLE} = {VARNUM}                   (+2)
# 0x35 FIRE WEAPON AT {CONST64} {CONST64}        (+2)
# 0x36 {ASSIGNABLE} = {VAR} + {VARNUM}           (+3)
# 0x37 {ASSIGNABLE} = {VAR} - {VARNUM}           (+3)
# ----------------------------------------------------------------
_set(0x34, control.op_set_var)
_set(0x35, combat.op_fire_at_xy)
_set(0x36, control.op_set_var_plus)
_set(0x37, control.op_set_var_minus)

# ----------------------------------------------------------------
# 0x38 ROTATE SCANNER TO {CONST64} {CONST64}     (+2)
# 0x39 ROTATE SCANNER TO FACE ENEMY TANK         (0)
# 0x3A SCAN FOR ENEMY TANK                       (0)
# 0x3B IF ENEMY TANK WAS FOUND THEN              (+2)
# 0x3C IF ENEMY TANK WAS NOT FOUND THEN          (+2)
# 0x3D SWITCH COMMLINK OFF                       (0)
# 0x3E COPY COMMLINK DATA                        (0)
# 0x3F IF CLOSEST OBJECT WAS FOUND THEN          (+2)
# ----------------------------------------------------------------
_set(0x38, scanning.op_rotate_scanner_to_xy)
_set(0x39, scanning.op_rotate_scanner_to_face_enemy)
_set(0x3A, scanning.op_scan_for_enemy_tank)
_set(0x3B, conditionals.op_if_enemy_found)
_set(0x3C, conditionals.op_if_enemy_not_found)
_set(0x3D, special.op_commlink_off)
_set(0x3E, special.op_copy_commlink_data)
_set(0x3F, conditionals.op_if_object_found)

# ----------------------------------------------------------------
# 0x40 IF {VAR} {CONDITION} {VARNUM} THEN        (+5)
# 0x41 IF ENEMY HQ WAS FOUND THEN                (+2)
# 0x42 IF {VAR} {CONDITION} {VAR} + {VARNUM} THEN (+6)
# 0x43 IF {VAR} {CONDITION} {VAR} - {VARNUM} THEN (+6)
# 0x44 IF ENEMY HQ WAS NOT FOUND THEN            (+2)
# 0x45 IF TANK FACING {CONST64} {CONST64} THEN   (+4)
# 0x46 IF CLOSEST OBJECT WAS NOT FOUND THEN      (+2)
# 0x47 IF ENEMY TANK IS WITHIN WEAPON RANGE THEN (+2)
# 0x48 IF ENEMY TANK IS BEYOND WEAPON RANGE THEN (+2)
# 0x49 IF CLOSEST OBJECT IS WITHIN WEAPON RANGE  (+2)
# 0x4A IF CLOSEST OBJECT IS BEYOND WEAPON RANGE  (+2)
# 0x4B IF REPAIR KIT IS AVAILABLE THEN           (+2)
# 0x4C IF REPAIR KIT IS UNAVAILABLE THEN         (+2)
# ----------------------------------------------------------------
_set(0x40, conditionals.op_if_var_cmp_value)
_set(0x41, conditionals.op_if_enemy_hq_found)
_set(0x42, conditionals.op_if_var_cmp_var_plus)
_set(0x43, conditionals.op_if_var_cmp_var_minus)
_set(0x44, conditionals.op_if_enemy_hq_not_found)
_set(0x45, conditionals.op_if_facing_xy)
_set(0x46, conditionals.op_if_object_not_found)
_set(0x47, conditionals.op_if_within_weapon_range)
_set(0x48, conditionals.op_if_beyond_weapon_range)
_set(0x49, conditionals.op_if_obj_within_range)
_set(0x4A, conditionals.op_if_obj_beyond_range)
_set(0x4B, conditionals.op_if_kit_available)
_set(0x4C, conditionals.op_if_kit_unavailable)

# ----------------------------------------------------------------
# 0x4D RAISE SHIELD                              (0)
# 0x4E LOWER SHIELD                              (0)
# 0x4F IF TANK NOT FACING {CONST64} {CONST64}    (+4)
# 0x50 ALIGN SCANNER WITH TANK                   (0)
# 0x51 REPAIR INTERNAL                           (0)
# 0x52 REPAIR ARMOR                              (0)
# 0x53 REPAIR TREADS                             (0)
# 0x54 REPAIR SCANNER                            (0)
# 0x55 REPAIR WEAPON                             (0)
# ----------------------------------------------------------------
_set(0x4D, special.op_raise_shield)
_set(0x4E, special.op_lower_shield)
_set(0x4F, conditionals.op_if_not_facing_xy)
_set(0x50, scanning.op_align_scanner_with_tank)
_set(0x51, special.op_repair_internal)
_set(0x52, special.op_repair_armor)
_set(0x53, special.op_repair_treads)
_set(0x54, special.op_repair_scanner)
_set(0x55, special.op_repair_weapon)

# ----------------------------------------------------------------
# 0x56 TRANSMIT CODE {VARNUM} TO TEAM            (+1)
# 0x57 SWITCH COMMLINK ON                        (0)
# 0x58 CLEAR COMMLINK DATA                       (0)
# 0x59 GET DISTANCE TO {CONST64} {CONST64}       (+2)
# ----------------------------------------------------------------
_set(0x56, special.op_transmit_code)
_set(0x57, special.op_commlink_on)
_set(0x58, special.op_clear_commlink_data)
_set(0x59, control.op_get_distance)

# ----------------------------------------------------------------
# 0x5A FIRE WEAPON AT TANK DIRECTION             (0)
# 0x5B FIRE WEAPON AT SCANNER DIRECTION          (0)
# 0x5C FIRE WEAPON AT OBSTRUCTION                (0)
# 0x5D IF LAST KEY PRESSED THEN                  (+2)
# 0x5E IF LAST KEY PRESSED = {KEY} THEN          (+3)
# ----------------------------------------------------------------
_set(0x5A, combat.op_fire_at_tank_dir)
_set(0x5B, combat.op_fire_at_scanner_dir)
_set(0x5C, combat.op_fire_at_obstruction)
_set(0x5D, conditionals.op_if_any_key_pressed)
_set(0x5E, special.op_key_pressed)

# ----------------------------------------------------------------
# 0x5F IF CLOSEST OBJECT IS ENEMY HQ             (+2)
# 0x60 IF CLOSEST OBJECT IS ALLY HQ              (+2)
# 0x61 IF OBSTRUCTION IS ENEMY HQ                (+2)
# 0x62 IF OBSTRUCTION IS ALLY HQ                 (+2)
# 0x63 FIRE WEAPON AT ENEMY HQ                   (0)
# 0x64 IF ENEMY HQ IS WITHIN WEAPON RANGE        (+2)
# 0x65 IF ENEMY HQ IS BEYOND WEAPON RANGE        (+2)
# 0x66 IF ALLY TANK {VARNUM} IS ACTIVE           (+3)
# 0x67 IF ALLY TANK {VARNUM} IS INACTIVE         (+3)
# ----------------------------------------------------------------
_set(0x5F, conditionals.op_if_object_is_enemy_hq)
_set(0x60, conditionals.op_if_object_is_ally_hq)
_set(0x61, conditionals.op_if_obstruction_is_enemy_hq)
_set(0x62, conditionals.op_if_obstruction_ally_hq)
_set(0x63, combat.op_fire_at_enemy_hq)
_set(0x64, conditionals.op_if_hq_within_range)
_set(0x65, conditionals.op_if_hq_beyond_range)
_set(0x66, conditionals.op_if_ally_active)
_set(0x67, conditionals.op_if_ally_inactive)

# ----------------------------------------------------------------
# 0x68 GET RANDOM                                (0)
# 0x69 GET RANDOM TO {VARNUM}                    (+1)
# 0x6A BEEP                                      (0)
# 0x6B BREAK                                     (0)
# ----------------------------------------------------------------
_set(0x68, control.op_get_random)
_set(0x69, control.op_get_random_to)
_set(0x6A, control.op_beep)
_set(0x6B, control.op_break)


# ----------------------------------------------------------------
# Validation: every opcode 0x00..0x6B must have an explicit handler.
# A None slot here means a ``_set`` call was missed during a refactor
# — failing at import is much easier to debug than the runtime
# "Invalid opcode" message that would otherwise hit on the first
# campaign tank to walk into the gap.
# ----------------------------------------------------------------
_unset = [i for i, h in enumerate(OPCODE_TABLE) if h is None]
if _unset:
    raise AssertionError(
        f'OPCODE_TABLE missing handlers for: {[hex(i) for i in _unset]}'
    )
del _unset
