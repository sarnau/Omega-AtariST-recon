#!/usr/bin/env python3
"""Revert-check one rule at a time against the named tests.

The driver is general; MUT below is the PREDICATE-IF revision's table -- the
forty IF statements of optab slots 14..103 -- kept as the record of what that
revision checked and as the pattern for the next.

For each mutation: apply it to a pristine copy of the tree's sources,
`rm -rf build`, rebuild, run the suite, and report WHICH named test failed.
A mutation that still passes is a rule no test catches.

    revertcheck.py            run every mutation
    revertcheck.py NAME ...   run only these

A mutation the COMPILER catches is not caught by a test, and the driver says
so; where that happened the mutation was re-spelled as a pairwise exchange of
two `optab' cases, which compiles cleanly and is exactly the mistake a slot
number can make.
"""
import pathlib, shutil, subprocess, sys

ROOT = pathlib.Path("/Users/sarnau/GitHub/Omega-AtariST-recon/Omega Macintosh/"
                    "Omega Macintosh/reconstruction")
FILES = ["src/ccl_vm.c", "src/simulation.c", "src/field.c",
         "include/omega_ccl_vm.h", "include/omega_simulation.h"]

S = "src/simulation.c"
F = "src/field.c"
V = "src/ccl_vm.c"

MUT = {
 # --- slots 14 / 15, the treads pair ---------------------------------------
 "treads_functional_threshold": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] <\n                OMEGA_CCL_DAMAGE_MAX);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] <=\n                OMEGA_CCL_DAMAGE_MAX);"),
 "treads_not_functional_threshold": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] >=\n                OMEGA_CCL_DAMAGE_MAX);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] >\n                OMEGA_CCL_DAMAGE_MAX);"),
 "treads_functional_gains_a_part_test": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] <\n                OMEGA_CCL_DAMAGE_MAX);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] <\n                OMEGA_CCL_DAMAGE_MAX &&\n                vm->parts[OMEGA_CCL_PART_DRIVE] != 0);"),
 "treads_pair_slots_exchanged": (V,
   "    case 0x0e: /* slot  14, trdfunc (0x2BDDC) */\n        return execute_if_treads_functional(vm);\n    case 0x0f: /* slot  15, ntrdfnc (0x2B9E4) */\n        return execute_if_treads_not_functional(vm);",
   "    case 0x0e: /* slot  14, trdfunc (0x2BDDC) */\n        return execute_if_treads_not_functional(vm);\n    case 0x0f: /* slot  15, ntrdfnc (0x2B9E4) */\n        return execute_if_treads_functional(vm);"),

 # --- slots 18 / 19, the shield pair ---------------------------------------
 "shield_up_also_wants_the_item": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_SHIELD_UP] != 0);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_SHIELD_UP] != 0 &&\n                vm->specials[OMEGA_CCL_SPECIAL_SHIELD] != 0);"),
 "shield_down_also_wants_the_item": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_SHIELD_UP] == 0);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_SHIELD_UP] == 0 &&\n                vm->specials[OMEGA_CCL_SPECIAL_SHIELD] != 0);"),
 "shield_up_tests_for_one": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_SHIELD_UP] != 0);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_SHIELD_UP] == 1);"),
 "shield_pair_slots_exchanged": (V,
   "    case 0x12: /* slot  18, shldup  (0x2BD68) */\n        return execute_if_shield_up(vm);\n    case 0x13: /* slot  19, shlddwn (0x2BD50) */\n        return execute_if_shield_down(vm);",
   "    case 0x12: /* slot  18, shldup  (0x2BD68) */\n        return execute_if_shield_down(vm);\n    case 0x13: /* slot  19, shlddwn (0x2BD50) */\n        return execute_if_shield_up(vm);"),

 # --- slots 39 / 40, the obstruction pair ----------------------------------
 "obstructed_tests_non_zero": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_OBSTACLE_DIST] == 1);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_OBSTACLE_DIST] != 0);"),
 "not_obstructed_tests_zero": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_OBSTACLE_DIST] != 1);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_OBSTACLE_DIST] == 0);"),
 "obstructed_reads_the_type_register": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_OBSTACLE_DIST] == 1);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_OBSTACLE_TYPE] == 1);"),
 "obstruction_pair_slots_exchanged": (V,
   "    case 0x27: /* slot  39, obstrct (0x2BC38) */\n        return execute_if_obstructed(vm);\n    case 0x28: /* slot  40, notobst (0x2B90A) */\n        return execute_if_not_obstructed(vm);",
   "    case 0x27: /* slot  39, obstrct (0x2BC38) */\n        return execute_if_not_obstructed(vm);\n    case 0x28: /* slot  40, notobst (0x2B90A) */\n        return execute_if_obstructed(vm);"),

 # --- slots 41 / 42, the align pair ----------------------------------------
 "aligned_reads_the_drawn_heading": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==\n                vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION]);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_DRAW_DIR] ==\n                vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION]);"),
 "not_aligned_reads_the_drawn_heading": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] !=\n                vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION]);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_DRAW_DIR] !=\n                vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION]);"),
 "align_pair_slots_exchanged": (V,
   "    case 0x29: /* slot  41, alignsc (0x2B622) */\n        return execute_if_aligned_with_scanner(vm);\n    case 0x2a: /* slot  42, nalign  (0x2B868) */\n        return execute_if_not_aligned_with_scanner(vm);",
   "    case 0x29: /* slot  41, alignsc (0x2B622) */\n        return execute_if_not_aligned_with_scanner(vm);\n    case 0x2a: /* slot  42, nalign  (0x2B868) */\n        return execute_if_aligned_with_scanner(vm);"),

 # --- the two facing helpers -----------------------------------------------
 "facing_does_not_fold_dirtos_answer": (V,
   "                                row, col) &\n                            OMEGA_CCL_DIR_MASK);\n\n    return omega_ccl_if_then(\n        vm, dir == (int16_t)(int8_t)",
   "                                row, col));\n\n    return omega_ccl_if_then(\n        vm, dir == (int16_t)(int8_t)"),
 "nfacing_does_not_fold_dirtos_answer": (V,
   "                                row, col) &\n                            OMEGA_CCL_DIR_MASK);\n\n    return omega_ccl_if_then(\n        vm, dir != (int16_t)(int8_t)",
   "                                row, col));\n\n    return omega_ccl_if_then(\n        vm, dir != (int16_t)(int8_t)"),
 "facing_compares_the_scanner_heading": (V,
   "        vm, dir == (int16_t)(int8_t)\n                       vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION]);",
   "        vm, dir == (int16_t)(int8_t)\n                       vm->system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION]);"),
 "nfacing_compares_the_scanner_heading": (V,
   "        vm, dir != (int16_t)(int8_t)\n                       vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION]);",
   "        vm, dir != (int16_t)(int8_t)\n                       vm->system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION]);"),
 "facing_measures_from_the_transposed_square": (V,
   "static OmegaCclResult facing(OmegaCclVm *vm, int16_t row, int16_t col)\n{\n    int16_t dir = (int16_t)(omega_ccl_dirto(\n                                (int16_t)(int8_t)\n                                    vm->system_variables[OMEGA_CCL_SYS_TANK_Y],\n                                (int16_t)(int8_t)\n                                    vm->system_variables[OMEGA_CCL_SYS_TANK_X],",
   "static OmegaCclResult facing(OmegaCclVm *vm, int16_t row, int16_t col)\n{\n    int16_t dir = (int16_t)(omega_ccl_dirto(\n                                (int16_t)(int8_t)\n                                    vm->system_variables[OMEGA_CCL_SYS_TANK_X],\n                                (int16_t)(int8_t)\n                                    vm->system_variables[OMEGA_CCL_SYS_TANK_Y],"),
 "nfacing_measures_from_the_transposed_square": (V,
   "static OmegaCclResult nfacing(OmegaCclVm *vm, int16_t row, int16_t col)\n{\n    int16_t dir = (int16_t)(omega_ccl_dirto(\n                                (int16_t)(int8_t)\n                                    vm->system_variables[OMEGA_CCL_SYS_TANK_Y],\n                                (int16_t)(int8_t)\n                                    vm->system_variables[OMEGA_CCL_SYS_TANK_X],",
   "static OmegaCclResult nfacing(OmegaCclVm *vm, int16_t row, int16_t col)\n{\n    int16_t dir = (int16_t)(omega_ccl_dirto(\n                                (int16_t)(int8_t)\n                                    vm->system_variables[OMEGA_CCL_SYS_TANK_X],\n                                (int16_t)(int8_t)\n                                    vm->system_variables[OMEGA_CCL_SYS_TANK_Y],"),

 # --- slots 43 / 44 / 47 / 48, the stored-pair facing forms -----------------
 "facing_enemy_tank_pair_exchanged": (V,
   "    return facing(\n        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y],\n        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]);",
   "    return facing(\n        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X],\n        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y]);"),
 "not_facing_enemy_tank_pair_exchanged": (V,
   "    return nfacing(\n        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y],\n        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]);",
   "    return nfacing(\n        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X],\n        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y]);"),
 "facing_enemy_hq_pair_exchanged": (V,
   "    return facing(\n        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y],\n        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X]);",
   "    return facing(\n        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X],\n        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y]);"),
 "not_facing_enemy_hq_pair_exchanged": (V,
   "    return nfacing(\n        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y],\n        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X]);",
   "    return nfacing(\n        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X],\n        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y]);"),
 "facing_forms_read_the_other_triple": (V,
   "    case 0x2b: /* slot  43, facenm  (0x2B80A) */\n        return execute_if_facing_enemy_tank(vm);\n    case 0x2c: /* slot  44, nfacenm (0x2B8A8) */\n        return execute_if_not_facing_enemy_tank(vm);",
   "    case 0x2b: /* slot  43, facenm  (0x2B80A) */\n        return execute_if_facing_enemy_hq(vm);\n    case 0x2c: /* slot  44, nfacenm (0x2B8A8) */\n        return execute_if_not_facing_enemy_hq(vm);\n    case 0x7e:\n        return execute_if_facing_enemy_tank(vm);\n    case 0x7f:\n        return execute_if_not_facing_enemy_tank(vm);"),
 "facing_enemy_hq_pair_slots_exchanged": (V,
   "    case 0x2f: /* slot  47, facehq  (0x2B7EA) */\n        return execute_if_facing_enemy_hq(vm);\n    case 0x30: /* slot  48, nfacehq (0x2B888) */\n        return execute_if_not_facing_enemy_hq(vm);",
   "    case 0x2f: /* slot  47, facehq  (0x2B7EA) */\n        return execute_if_not_facing_enemy_hq(vm);\n    case 0x30: /* slot  48, nfacehq (0x2B888) */\n        return execute_if_facing_enemy_hq(vm);"),

 # --- slots 69 / 79, the two operand forms ---------------------------------
 "facing_xy_operands_exchanged": (V,
   "    return facing(vm, (int16_t)y, (int16_t)x);",
   "    return facing(vm, (int16_t)x, (int16_t)y);"),
 "not_facing_xy_operands_exchanged": (V,
   "    return nfacing(vm, (int16_t)y, (int16_t)x);",
   "    return nfacing(vm, (int16_t)x, (int16_t)y);"),
 "facing_xy_consumes_one_operand": (V,
   "    result = omega_ccl_read_operand(vm, &y);\n    if (result != OMEGA_CCL_OK) {\n        return result;\n    }\n    return facing(vm, (int16_t)y, (int16_t)x);",
   "    y = x;\n    return facing(vm, (int16_t)y, (int16_t)x);"),
 "facing_xy_pair_slots_exchanged": (V,
   "    case 0x45: /* slot  69, facexy  (0x2B82A) */\n        return execute_if_facing_xy(vm);",
   "    case 0x45: /* slot  69, facexy  (0x2B82A) */\n        return execute_if_not_facing_xy(vm);\n    case 0x7e:\n        return execute_if_facing_xy(vm);"),

 # --- slots 59 / 60 / 63 / 70 / 65 / 68, the three found pairs --------------
 "enemy_found_reads_the_x_register": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] != 0);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_ENEMY_X] != 0);"),
 "enemy_not_found_reads_the_x_register": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] == 0);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_ENEMY_X] == 0);"),
 "object_found_reads_the_distance": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] != 0);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_OBJECT_DIST] != 0);"),
 "object_not_found_reads_the_distance": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] == 0);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_OBJECT_DIST] == 0);"),
 "enemy_hq_found_reads_a_latch": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X] != 0);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] != 0);"),
 "enemy_hq_found_reads_the_distance": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X] == 0);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_DIST] == 0);"),
 "enemy_hq_found_pair_slots_exchanged": (V,
   "    case 0x41: /* slot  65, ehqfnd  (0x2B772) */\n        return execute_if_enemy_hq_found(vm);",
   "    case 0x41: /* slot  65, ehqfnd  (0x2B772) */\n        return execute_if_enemy_hq_not_found(vm);\n    case 0x7e:\n        return execute_if_enemy_hq_found(vm);"),
 "object_found_pair_slots_exchanged": (V,
   "    case 0x3f: /* slot  63, objfnd  (0x2BA80) */\n        return execute_if_object_found(vm);",
   "    case 0x3f: /* slot  63, objfnd  (0x2BA80) */\n        return execute_if_object_not_found(vm);\n    case 0x7e:\n        return execute_if_object_found(vm);"),
 "enemy_found_pair_slots_exchanged": (V,
   "    case 0x3b: /* slot  59, enmfnd  (0x2BD7C) */\n        return execute_if_enemy_found(vm);\n    case 0x3c: /* slot  60, nenmfnd (0x2B9CC) */\n        return execute_if_enemy_not_found(vm);",
   "    case 0x3b: /* slot  59, enmfnd  (0x2BD7C) */\n        return execute_if_enemy_not_found(vm);\n    case 0x3c: /* slot  60, nenmfnd (0x2B9CC) */\n        return execute_if_enemy_found(vm);"),

 # --- slots 71..74, 100, 101, the weapon-range family ----------------------
 "within_range_admits_a_zero_distance": (V,
   "    return omega_ccl_if_then(vm, vm->system_variables[reg] != 0 &&\n                                     vm->system_variables[reg] <=\n                                         OMEGA_CCL_FIRE_RANGE);",
   "    return omega_ccl_if_then(vm, vm->system_variables[reg] <=\n                                     OMEGA_CCL_FIRE_RANGE);"),
 "beyond_range_refuses_a_zero_distance": (V,
   "    return omega_ccl_if_then(vm, vm->system_variables[reg] == 0 ||\n                                     vm->system_variables[reg] >\n                                         OMEGA_CCL_FIRE_RANGE);",
   "    return omega_ccl_if_then(vm, vm->system_variables[reg] >\n                                     OMEGA_CCL_FIRE_RANGE);"),
 "within_range_stops_one_short": (V,
   "                                     vm->system_variables[reg] <=\n                                         OMEGA_CCL_FIRE_RANGE);",
   "                                     vm->system_variables[reg] <\n                                         OMEGA_CCL_FIRE_RANGE);"),
 "beyond_range_starts_one_early": (V,
   "                                     vm->system_variables[reg] >\n                                         OMEGA_CCL_FIRE_RANGE);",
   "                                     vm->system_variables[reg] >=\n                                         OMEGA_CCL_FIRE_RANGE);"),
 "enemy_range_reads_the_object_distance": (V,
   "    case 0x47: /* slot  71, enmnear (0x2BD90) */\n        return execute_if_within_range(vm, OMEGA_CCL_SYS_ENEMY_DIST);",
   "    case 0x47: /* slot  71, enmnear (0x2BD90) */\n        return execute_if_within_range(vm, OMEGA_CCL_SYS_OBJECT_DIST);"),
 "object_range_reads_the_enemy_hq_distance": (V,
   "    case 0x4a: /* slot  74, objbeyd (0x2BB3C) */\n        return execute_if_beyond_range(vm, OMEGA_CCL_SYS_OBJECT_DIST);",
   "    case 0x4a: /* slot  74, objbeyd (0x2BB3C) */\n        return execute_if_beyond_range(vm, OMEGA_CCL_SYS_ENEMY_HQ_DIST);"),
 "enemy_hq_range_pair_slots_exchanged": (V,
   "    case 0x64: /* slot 100, ehqnear (0x2B786) */\n        return execute_if_within_range(vm, OMEGA_CCL_SYS_ENEMY_HQ_DIST);\n    case 0x65: /* slot 101, ehqbeyd (0x2B7C4) */\n        return execute_if_beyond_range(vm, OMEGA_CCL_SYS_ENEMY_HQ_DIST);",
   "    case 0x64: /* slot 100, ehqnear (0x2B786) */\n        return execute_if_beyond_range(vm, OMEGA_CCL_SYS_ENEMY_HQ_DIST);\n    case 0x65: /* slot 101, ehqbeyd (0x2B7C4) */\n        return execute_if_within_range(vm, OMEGA_CCL_SYS_ENEMY_HQ_DIST);"),
 "weapon_range_is_five": ("include/omega_ccl_vm.h",
   "enum { OMEGA_CCL_FIRE_RANGE = 4 };",
   "enum { OMEGA_CCL_FIRE_RANGE = 5 };"),

 # --- slots 75 / 76, the repair-kit pair -----------------------------------
 "kit_available_reads_the_remote_count": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT] != 0);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] != 0);"),
 "kit_unavailable_also_wants_the_item": (V,
   "        vm, vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT] == 0);",
   "        vm, vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT] == 0 ||\n                vm->specials[OMEGA_CCL_SPECIAL_REPAIR] == 0);"),
 "kit_pair_slots_exchanged": (V,
   "    case 0x4b: /* slot  75, haskit  (0x2B854) */\n        return execute_if_kit_available(vm);\n    case 0x4c: /* slot  76, nokit   (0x2B8F2) */\n        return execute_if_kit_unavailable(vm);",
   "    case 0x4b: /* slot  75, haskit  (0x2B854) */\n        return execute_if_kit_unavailable(vm);\n    case 0x4c: /* slot  76, nokit   (0x2B8F2) */\n        return execute_if_kit_available(vm);"),

 # --- slots 16 / 17 / 31 / 32, the four that never step the label -----------
 "fuel_remaining_takes_the_branch": (V,
   "static OmegaCclResult execute_if_fuel_remaining(OmegaCclVm *vm)\n{\n    (void)vm;\n    return OMEGA_CCL_OK;\n}",
   "static OmegaCclResult execute_if_fuel_remaining(OmegaCclVm *vm)\n{\n    return omega_ccl_if_then(\n        vm, vm->system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] != 0);\n}"),
 "fuel_empty_takes_the_branch": (V,
   "static OmegaCclResult execute_if_fuel_empty(OmegaCclVm *vm)\n{\n    (void)vm;\n    return OMEGA_CCL_OK;\n}",
   "static OmegaCclResult execute_if_fuel_empty(OmegaCclVm *vm)\n{\n    return omega_ccl_if_then(\n        vm, vm->system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 0);\n}"),
 "weapon_functional_takes_the_branch": (V,
   "static OmegaCclResult execute_if_weapon_functional(OmegaCclVm *vm)\n{\n    (void)vm;\n    return OMEGA_CCL_OK;\n}",
   "static OmegaCclResult execute_if_weapon_functional(OmegaCclVm *vm)\n{\n    return omega_ccl_if_then(\n        vm, vm->system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] <\n                OMEGA_CCL_DAMAGE_MAX &&\n                vm->parts[OMEGA_CCL_PART_WEAPON] != 0);\n}"),
 "weapon_not_functional_takes_the_branch": (V,
   "static OmegaCclResult execute_if_weapon_not_functional(OmegaCclVm *vm)\n{\n    (void)vm;\n    return OMEGA_CCL_OK;\n}",
   "static OmegaCclResult execute_if_weapon_not_functional(OmegaCclVm *vm)\n{\n    return omega_ccl_if_then(\n        vm, vm->system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] >=\n                OMEGA_CCL_DAMAGE_MAX ||\n                vm->parts[OMEGA_CCL_PART_WEAPON] == 0);\n}"),

 # --- slots 95..98, the four headquarters forms ----------------------------
 "hq_row_goes_against_the_columns": (S,
   "        curtnk->vm.system_variables[y_reg] == simulation->start_y[n] &&\n            curtnk->vm.system_variables[x_reg] == simulation->start_x[n]);",
   "        curtnk->vm.system_variables[y_reg] == simulation->start_x[n] &&\n            curtnk->vm.system_variables[x_reg] == simulation->start_y[n]);"),
 "hq_ignores_the_column": (S,
   "    return omega_ccl_if_then(\n        &curtnk->vm,\n        curtnk->vm.system_variables[y_reg] == simulation->start_y[n] &&\n            curtnk->vm.system_variables[x_reg] == simulation->start_x[n]);",
   "    (void)x_reg;\n    return omega_ccl_if_then(\n        &curtnk->vm,\n        curtnk->vm.system_variables[y_reg] == simulation->start_y[n]);"),
 "hq_enemy_index_is_the_ally_index": (S,
   "                   enemy ? (int16_t)(2 - team) : (int16_t)(team - 1), y_reg,",
   "                   (int16_t)(team - 1) + 0 * (enemy ? 1 : 0), y_reg,"),
 "hq_guard_uses_the_team_nibble": (S,
   "    if (!simulation->tkteams[curtnk->index]) {\n        return omega_ccl_if_then(&curtnk->vm, false);\n    }",
   "    if (!curtnk->team) {\n        return omega_ccl_if_then(&curtnk->vm, false);\n    }"),
 "hq_out_of_range_index_takes_slot_one": (S,
   "    if (n < 0 || n >= OMEGA_START_SQUARES) {\n        n = 0;\n    }",
   "    if (n < 0 || n >= OMEGA_START_SQUARES) {\n        n = 1;\n    }"),
 "hq_untenanted_tank_answers_true": (S,
   "    if (!simulation->tkteams[curtnk->index]) {\n        return omega_ccl_if_then(&curtnk->vm, false);\n    }",
   "    if (!simulation->tkteams[curtnk->index]) {\n        return omega_ccl_if_then(&curtnk->vm, true);\n    }"),
 "object_hq_forms_read_the_obstacle_pair": (S,
   "    case 0x5f: /* slot  95, objehq  (0x2BA14) */\n        return omega_objehq(simulation, tank);\n    case 0x60: /* slot  96, objally (0x2BA94) */\n        return omega_objally(simulation, tank);",
   "    case 0x5f: /* slot  95, objehq  (0x2BA14) */\n        return omega_obsenhq(simulation, tank);\n    case 0x60: /* slot  96, objally (0x2BA94) */\n        return omega_obsally(simulation, tank);"),
 "obstruction_hq_forms_slots_exchanged": (S,
   "    case 0x61: /* slot  97, obsenhq (0x2BB62) */\n        return omega_obsenhq(simulation, tank);\n    case 0x62: /* slot  98, obsally (0x2BBCE) */\n        return omega_obsally(simulation, tank);",
   "    case 0x61: /* slot  97, obsenhq (0x2BB62) */\n        return omega_obsally(simulation, tank);\n    case 0x62: /* slot  98, obsally (0x2BBCE) */\n        return omega_obsenhq(simulation, tank);"),

 # --- slots 102 / 103, the ally pair ---------------------------------------
 "ally_guard_is_the_and_the_author_meant": (S,
   "static bool ally_guard(int16_t n, int16_t team)\n{\n    if (n != 0) {\n        return true;\n    }\n    if (n < 8) {\n        return true;\n    }\n    return team != 0;\n}",
   "static bool ally_guard(int16_t n, int16_t team)\n{\n    if (n == 0) {\n        return false;\n    }\n    if (n >= 8) {\n        return false;\n    }\n    return team != 0;\n}"),
 "ally_breaks_out_of_the_loop": (S,
   "                result = omega_ccl_branch_or_gosub(vm);\n                if (result != OMEGA_CCL_OK && first == OMEGA_CCL_OK) {\n                    first = result;\n                }",
   "                result = omega_ccl_branch_or_gosub(vm);\n                if (result != OMEGA_CCL_OK && first == OMEGA_CCL_OK) {\n                    first = result;\n                }\n                break;"),
 "ally_does_not_step_the_pc": (S,
   "    if ((size_t)vm->pc + 2u > vm->program_size) {\n        return OMEGA_CCL_PROGRAM_OVERRUN;\n    }\n    vm->pc = (uint16_t)(vm->pc + 2u);\n    return first;",
   "    return first;"),
 "ally_steps_the_pc_only_when_nothing_branched": (S,
   "    if ((size_t)vm->pc + 2u > vm->program_size) {\n        return OMEGA_CCL_PROGRAM_OVERRUN;\n    }\n    vm->pc = (uint16_t)(vm->pc + 2u);\n    return first;",
   "    if (vm->pc != 2) {\n        return first;\n    }\n    if ((size_t)vm->pc + 2u > vm->program_size) {\n        return OMEGA_CCL_PROGRAM_OVERRUN;\n    }\n    vm->pc = (uint16_t)(vm->pc + 2u);\n    return first;"),
 "ally_place_is_the_team_nibble": (S,
   "                (int16_t)(other >> OMEGA_TM_PLACE) == n &&",
   "                (int16_t)(other & OMEGA_TM_TEAM) == n &&"),
 "ally_place_is_read_unsigned": (S,
   "            int16_t other = (int16_t)(int8_t)simulation->tkteams[i];",
   "            int16_t other = (int16_t)simulation->tkteams[i];"),
 "ally_ignores_the_team": (S,
   "            if ((int16_t)(other & OMEGA_TM_TEAM) ==\n                    (int16_t)(team & OMEGA_TM_TEAM) &&",
   "            if (1 &&"),
 "ally_skips_the_asking_tank": (S,
   "        for (i = 0; i < (int16_t)simulation->tank_count; i++) {\n            int16_t other = (int16_t)(int8_t)simulation->tkteams[i];",
   "        for (i = 0; i < (int16_t)simulation->tank_count; i++) {\n            int16_t other = (int16_t)(int8_t)simulation->tkteams[i];\n\n            if (i == (int16_t)curtnk->index) {\n                continue;\n            }"),
 "ally_pair_slots_exchanged": (S,
   "    case 0x66: /* slot 102, alyact  (0x2B642) */\n        return omega_alyact(simulation, tank);\n    case 0x67: /* slot 103, alyinac (0x2B6DA) */\n        return omega_alyinac(simulation, tank);",
   "    case 0x66: /* slot 102, alyact  (0x2B642) */\n        return omega_alyinac(simulation, tank);\n    case 0x67: /* slot 103, alyinac (0x2B6DA) */\n        return omega_alyact(simulation, tank);"),

 # --- slots 93 / 94, the two key statements --------------------------------
 "keypres_clears_the_key": (S,
   "    return omega_ccl_if_then(&curtnk->vm, simulation->sim_key != 0);",
   "    {\n        OmegaCclResult r =\n            omega_ccl_if_then(&curtnk->vm, simulation->sim_key != 0);\n        simulation->sim_key = 0;\n        return r;\n    }"),
 "keypres_asks_for_a_cleared_key": (S,
   "    return omega_ccl_if_then(&curtnk->vm, simulation->sim_key != 0);",
   "    return omega_ccl_if_then(&curtnk->vm, simulation->sim_key == 0);"),
 "keyeq_does_not_consume_a_match": (S,
   "        simulation->sim_key = 0;\n        return omega_ccl_if_then(vm, true);",
   "        return omega_ccl_if_then(vm, true);"),
 "keyeq_consumes_a_mismatch_too": (S,
   "    return omega_ccl_if_then(vm, false);\n}\n\nvoid omega_simulation_set_key",
   "    simulation->sim_key = 0;\n    return omega_ccl_if_then(vm, false);\n}\n\nvoid omega_simulation_set_key"),
 "keyeq_operand_goes_through_opval": (S,
   "    c = (int8_t)(vm->program[vm->pc++] & 127);",
   "    {\n        uint16_t raw;\n        OmegaCclResult r = omega_ccl_read_operand(vm, &raw);\n\n        if (r != OMEGA_CCL_OK) {\n            return r;\n        }\n        c = (int8_t)(raw & 127);\n    }"),
 "keyeq_operand_is_not_masked": (S,
   "    c = (int8_t)(vm->program[vm->pc++] & 127);",
   "    c = (int8_t)vm->program[vm->pc++];"),
 "keyeq_is_case_sensitive": (S,
   "    if (low >= 97 && low <= 122) {\n        return (int16_t)(c - 32);\n    }\n    return c;",
   "    if (low >= 97 && low <= 122) {\n        return c;\n    }\n    return c;"),
 "key_toupper_adds_instead_of_subtracting": (S,
   "        return (int16_t)(c - 32);",
   "        return (int16_t)(c + 32);"),
 "key_toupper_folds_the_upper_case_half": (S,
   "    if (low >= 97 && low <= 122) {",
   "    if (low >= 65 && low <= 90) {"),
 "batlset_does_not_clear_the_key": (S,
   "    simulation->sim_key = 0;\n    simulation->curtank = 0;",
   "    simulation->curtank = 0;"),
 "key_pair_slots_exchanged": (S,
   "    case 0x5d: /* slot  93, keypres (0x2C3B2) */\n        return omega_keypres(simulation, tank);\n    case 0x5e: /* slot  94, keyeq   (0x2C3C2) */\n        return omega_keyeq(simulation, tank);",
   "    case 0x5d: /* slot  93, keypres (0x2C3B2) */\n        return omega_keyeq(simulation, tank);\n    case 0x5e: /* slot  94, keyeq   (0x2C3C2) */\n        return omega_keypres(simulation, tank);"),
}

def snapshot():
    return {f: (ROOT / f).read_text() for f in FILES}


def restore(snap):
    for f, t in snap.items():
        (ROOT / f).write_text(t)


def build_and_run():
    shutil.rmtree(ROOT / "build", ignore_errors=True)
    b = subprocess.run(["make", "test"], cwd=ROOT, capture_output=True, text=True)
    return b.returncode, (b.stdout + b.stderr)


snap = snapshot()
names = sys.argv[1:] or list(MUT)
bad = []
try:
    for name in names:
        f, old, new = MUT[name]
        path = ROOT / f
        text = snap[f]
        if text.count(old) != 1:
            print(f"{name}: ANCHOR NOT UNIQUE ({text.count(old)})", flush=True)
            bad.append(name)
            continue
        path.write_text(text.replace(old, new))
        rc, out = build_and_run()
        restore(snap)
        if rc == 0:
            print(f"{name}: *** STILL PASSES ***", flush=True)
            bad.append(name)
        else:
            line = [l for l in out.splitlines() if "Assertion" in l]
            if line:
                print(f"{name}: caught -> {line[0][:150]}", flush=True)
            else:
                err = [l for l in out.splitlines() if "error:" in l]
                print(f"{name}: COMPILER caught -> "
                      f"{(err[0] if err else out.strip().splitlines()[-1])[:150]}",
                      flush=True)
                bad.append(name + " (compiler, not a test)")
finally:
    restore(snap)
print()
print("UNCAUGHT:", bad or "none")
