#!/usr/bin/env python3
"""Revert-check one rule at a time against the named tests.

The driver is general; MUT below is the LAST-NINE revision's table -- optab
slots 0, 61, 81..85, 86 and 87: the fall-off-the-end RESUME, the five REPAIR
forms, TRANSMIT CODE <n> TO TEAM and the two SWITCH COMMLINK statements --
kept as the record of what that revision checked and as the pattern for the
next.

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
H = "include/omega_ccl_vm.h"

MUT = {
 # --- repair(), the shared helper behind slots 81..85 --------------------
 "repair_spends_the_kit_before_testing_the_part": (V,
   "        vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT] = (uint8_t)(n - 1);\n        if ((n = (int16_t)vm->system_variables[reg]) != 0) {",
   "        if ((n = (int16_t)vm->system_variables[reg]) != 0) {\n            vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT] =\n                (uint8_t)(vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT] - 1);"),
 "repair_needs_a_kit_at_all": (V,
   "    if ((n = (int16_t)vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT]) != 0) {",
   "    if (1) {\n        n = (int16_t)vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT];"),
 "repair_rolls_the_dice_twice": (V,
   "            n = (int16_t)(n - (int16_t)vm->random_bounded(\n                                  vm->random_context,\n                                  (uint16_t)(OMEGA_CCL_KIT_ROLL - 1)));\n            n = (int16_t)(n - (int16_t)vm->random_bounded(\n                                  vm->random_context,\n                                  (uint16_t)(OMEGA_CCL_KIT_ROLL - 1)));",
   "            n = (int16_t)(n - (int16_t)vm->random_bounded(\n                                  vm->random_context,\n                                  (uint16_t)(OMEGA_CCL_KIT_ROLL - 1)));"),
 "repair_kit_roll_is_sixteen": (H,
   "enum { OMEGA_CCL_KIT_ROLL = 16, OMEGA_CCL_KIT_BASE = 5 };",
   "enum { OMEGA_CCL_KIT_ROLL = 15, OMEGA_CCL_KIT_BASE = 5 };"),
 "repair_kit_base_is_five": (H,
   "enum { OMEGA_CCL_KIT_ROLL = 16, OMEGA_CCL_KIT_BASE = 5 };",
   "enum { OMEGA_CCL_KIT_ROLL = 16, OMEGA_CCL_KIT_BASE = 0 };"),
 "repair_floors_the_result_at_zero": (V,
   "            left = 0 >= n ? 0 : n;",
   "            left = n;"),
 "repair_charges_sixty_cycles": (H,
   "    OMEGA_CCL_CY_REPAIR = 60",
   "    OMEGA_CCL_CY_REPAIR = 50"),
 "repair_charges_nothing_for_an_intact_part": (V,
   "            vm->cooldown = OMEGA_CCL_CY_REPAIR;\n            omega_ccl_use_fuel(vm);\n            omega_ccl_use_fuel(vm);\n        }\n    }",
   "        }\n        vm->cooldown = OMEGA_CCL_CY_REPAIR;\n        omega_ccl_use_fuel(vm);\n        omega_ccl_use_fuel(vm);\n    }"),
 "repair_burns_fuel_twice": (V,
   "            omega_ccl_use_fuel(vm);\n            omega_ccl_use_fuel(vm);",
   "            omega_ccl_use_fuel(vm);"),
 "repair_is_not_gated_on_the_repair_kit_item": (V,
   "    if ((n = (int16_t)vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT]) != 0) {",
   "    if (vm->specials[OMEGA_CCL_SPECIAL_REPAIR] &&\n        (n = (int16_t)vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT]) != 0) {"),
 "repair_internal_and_armor_slots_exchanged": (V,
   "    case 0x51: /* slot  81, repintl (0x2C4BE) */\n        return execute_repair_internal(vm);\n    case 0x52: /* slot  82, reparmr (0x2C4B2) */\n        return execute_repair_armor(vm);",
   "    case 0x51: /* slot  81, repintl (0x2C4BE) */\n        return execute_repair_armor(vm);\n    case 0x52: /* slot  82, reparmr (0x2C4B2) */\n        return execute_repair_internal(vm);"),
 "repair_treads_and_scanner_slots_exchanged": (V,
   "    case 0x53: /* slot  83, reptred (0x2C4D6) */\n        return execute_repair_treads(vm);\n    case 0x54: /* slot  84, repscan (0x2C4CA) */\n        return execute_repair_scanner(vm);",
   "    case 0x53: /* slot  83, reptred (0x2C4D6) */\n        return execute_repair_scanner(vm);\n    case 0x54: /* slot  84, repscan (0x2C4CA) */\n        return execute_repair_treads(vm);"),
 "repair_weapon_and_treads_slots_exchanged": (V,
   "    case 0x53: /* slot  83, reptred (0x2C4D6) */\n        return execute_repair_treads(vm);\n    case 0x54: /* slot  84, repscan (0x2C4CA) */\n        return execute_repair_scanner(vm);\n    case 0x55: /* slot  85, repweap (0x2C4E2) */\n        return execute_repair_weapon(vm);",
   "    case 0x53: /* slot  83, reptred (0x2C4D6) */\n        return execute_repair_weapon(vm);\n    case 0x54: /* slot  84, repscan (0x2C4CA) */\n        return execute_repair_scanner(vm);\n    case 0x55: /* slot  85, repweap (0x2C4E2) */\n        return execute_repair_treads(vm);"),
 "repair_internal_names_register_seventeen": (V,
   "    return repair(vm, OMEGA_CCL_SYS_INTERNAL_DAMAGE);",
   "    return repair(vm, OMEGA_CCL_SYS_IS_DEAD);"),

 # --- slots 61 / 87, the two SWITCH COMMLINK statements -------------------
 "commlink_off_writes_zero_and_on_writes_one": (V,
   "    case 0x3d: /* slot  61, comoff  (0x2C638) */\n        return execute_commlink_off(vm);\n    case 0x57: /* slot  87, comon   (0x2C64C) */\n        return execute_commlink_on(vm);",
   "    case 0x3d: /* slot  61, comoff  (0x2C638) */\n        return execute_commlink_on(vm);\n    case 0x57: /* slot  87, comon   (0x2C64C) */\n        return execute_commlink_off(vm);"),
 "commlink_off_needs_the_item": (V,
   "    if (vm->specials[OMEGA_CCL_SPECIAL_COMMLINK]) {\n        vm->system_variables[OMEGA_CCL_SYS_COMMLINK] = 0;\n    }",
   "    {\n        vm->system_variables[OMEGA_CCL_SYS_COMMLINK] = 0;\n    }"),
 "commlink_on_needs_the_item": (V,
   "    if (vm->specials[OMEGA_CCL_SPECIAL_COMMLINK]) {\n        vm->system_variables[OMEGA_CCL_SYS_COMMLINK] = 1;\n    }",
   "    {\n        vm->system_variables[OMEGA_CCL_SYS_COMMLINK] = 1;\n    }"),
 "commlink_on_charges_no_cooldown": (V,
   "        vm->system_variables[OMEGA_CCL_SYS_COMMLINK] = 1;\n    }",
   "        vm->system_variables[OMEGA_CCL_SYS_COMMLINK] = 1;\n        vm->cooldown = OMEGA_CCL_CY_ROTATE;\n    }"),
 "commlink_off_burns_no_fuel": (V,
   "        vm->system_variables[OMEGA_CCL_SYS_COMMLINK] = 0;\n    }\n    return OMEGA_CCL_OK;\n}\n\nstatic OmegaCclResult execute_commlink_on",
   "        vm->system_variables[OMEGA_CCL_SYS_COMMLINK] = 0;\n        omega_ccl_use_fuel(vm);\n    }\n    return OMEGA_CCL_OK;\n}\n\nstatic OmegaCclResult execute_commlink_on"),

 # --- slot 0, the fall-off-the-end RESUME ---------------------------------
 "resume_zero_restarts_at_the_program_start": (V,
   "    if (vm->program_size == 0) {\n        return OMEGA_CCL_PROGRAM_OVERRUN;\n    }\n    vm->pc = 0;\n    return OMEGA_CCL_OK;\n}",
   "    if (vm->program_size == 0) {\n        return OMEGA_CCL_PROGRAM_OVERRUN;\n    }\n    return OMEGA_CCL_OK;\n}"),
 "resume_zero_pops_a_frame_when_there_is_one": (V,
   "    if (vm->return_depth != 0) {\n        return omega_ccl_return(vm);\n    }\n    if (vm->program_size == 0) {",
   "    if (vm->return_depth == 0) {\n        return omega_ccl_return(vm);\n    }\n    if (vm->program_size == 0) {"),
 "the_two_resume_slots_are_exchanged": (V,
   "    case 0x33:\n        return omega_ccl_return(vm);",
   "    case 0x33:\n        return execute_resume(vm);"),
 # Wiring slot 0 straight to omega_ccl_return() orphans execute_resume() and
 # -Werror does the catching, which is not a test; the same mis-reading --
 # "the two RESUMEs are one routine" -- is already covered from both sides by
 # resume_zero_restarts_at_the_program_start and the_two_resume_slots_are_
 # exchanged.  What is left to pin is the DEPTH TEST itself: a slot 0 that
 # always restarts loses the DO frame.
 "resume_zero_prefers_the_pop_to_the_restart": (V,
   "    if (vm->return_depth != 0) {\n        return omega_ccl_return(vm);\n    }\n    if (vm->program_size == 0) {",
   "    if (vm->program_size == 0) {"),

 # --- slot 86, TRANSMIT CODE <n> TO TEAM ----------------------------------
 "transmit_fetches_the_operand_first": (S,
   "    OmegaCclResult result = omega_ccl_read_operand(vm, &raw);\n\n    if (result != OMEGA_CCL_OK) {\n        return result;\n    }\n    code = (int16_t)raw;\n    if (vm->specials[OMEGA_CCL_SPECIAL_COMMLINK] == 0 ||",
   "    OmegaCclResult result;\n\n    if (vm->specials[OMEGA_CCL_SPECIAL_COMMLINK] == 0) {\n        return OMEGA_CCL_OK;\n    }\n    result = omega_ccl_read_operand(vm, &raw);\n    if (result != OMEGA_CCL_OK) {\n        return result;\n    }\n    code = (int16_t)raw;\n    if (vm->specials[OMEGA_CCL_SPECIAL_COMMLINK] == 0 ||"),
 "transmit_needs_the_senders_item": (S,
   "    if (vm->specials[OMEGA_CCL_SPECIAL_COMMLINK] == 0 ||\n        vm->system_variables[OMEGA_CCL_SYS_COMMLINK] == 0 ||",
   "    if (vm->system_variables[OMEGA_CCL_SYS_COMMLINK] == 0 ||"),
 "transmit_needs_the_senders_switch": (S,
   "        vm->system_variables[OMEGA_CCL_SYS_COMMLINK] == 0 ||\n        simulation->tkteams[simcur] == 0) {",
   "        simulation->tkteams[simcur] == 0) {"),
 # The outer roster-byte guard and the loop's second copy of it are MUTUALLY
 # redundant: removing either alone is unobservable, because the one that is
 # left refuses the same tanks.  So the rule is the PAIR, and the mutation
 # takes both out at once.
 "transmit_needs_the_sender_on_a_team": (S,
   "        simulation->tkteams[simcur] == 0) {\n        return OMEGA_CCL_OK;\n    }\n    for (i = 0; i < (int16_t)simulation->tank_count; i++) {\n        /*\n         * The second `simcpu.tkteams[simcur]' (0x2C6A8) is the image's and is\n         * kept; neither copy can change an answer the other has not already\n         * settled.\n         */\n        if (i == simcur || simulation->tkteams[simcur] == 0 ||",
   "        0) {\n        return OMEGA_CCL_OK;\n    }\n    for (i = 0; i < (int16_t)simulation->tank_count; i++) {\n        if (i == simcur ||"),
 "transmit_skips_the_sender_itself": (S,
   "        if (i == simcur || simulation->tkteams[simcur] == 0 ||",
   "        if (simulation->tkteams[simcur] == 0 ||"),
 "transmit_compares_the_two_team_nibbles": (S,
   "            (simulation->tkteams[i] & OMEGA_TM_TEAM) !=\n                (simulation->tkteams[simcur] & OMEGA_TM_TEAM) ||",
   "            (simulation->tkteams[i] >> OMEGA_TM_PLACE) !=\n                (simulation->tkteams[simcur] >> OMEGA_TM_PLACE) ||"),
 "transmit_needs_the_recipients_switch": (S,
   "            omega_invget(simulation, i, OMEGA_CCL_SYS_COMMLINK) == 0 ||\n            omega_invget(simulation, i, OMEGA_CCL_SYS_IS_DEAD) != 0 ||",
   "            omega_invget(simulation, i, OMEGA_CCL_SYS_IS_DEAD) != 0 ||"),
 "transmit_skips_a_dead_recipient": (S,
   "            omega_invget(simulation, i, OMEGA_CCL_SYS_IS_DEAD) != 0 ||\n            simulation->tanks[i].vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] ==\n                0) {",
   "            simulation->tanks[i].vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] ==\n                0) {"),
 "transmit_needs_the_recipients_item": (S,
   "            omega_invget(simulation, i, OMEGA_CCL_SYS_IS_DEAD) != 0 ||\n            simulation->tanks[i].vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] ==\n                0) {\n            continue;\n        }",
   "            omega_invget(simulation, i, OMEGA_CCL_SYS_IS_DEAD) != 0) {\n            continue;\n        }"),
 "transmit_pairs_ally_x_with_the_column": (S,
   "        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_X,\n                     (int16_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X]);\n        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_Y,\n                     (int16_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y]);",
   "        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_X,\n                     (int16_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y]);\n        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_Y,\n                     (int16_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X]);"),
 "transmit_points_the_ally_heading_at_the_sender": (S,
   "            (int16_t)omega_ccl_direction_from_yx(\n                omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_Y),\n                omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_X),\n                (int16_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y],\n                (int16_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X]));",
   "            (int16_t)omega_ccl_direction_from_yx(\n                (int16_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y],\n                (int16_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X],\n                omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_Y),\n                omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_X)));"),
 "transmit_sends_the_enemy_pair": (S,
   "        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_ENEMY_X,\n                     (int16_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]);\n        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_ENEMY_Y,\n                     (int16_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y]);",
   "        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_ENEMY_X,\n                     (int16_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y]);\n        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_ENEMY_Y,\n                     (int16_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]);"),
 "transmit_points_the_enemy_heading_from_the_recipient": (S,
   "            (int16_t)omega_ccl_direction_from_yx(\n                omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_Y),\n                omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_X),\n                (int16_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y],\n                (int16_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]));",
   "            (int16_t)omega_ccl_direction_from_yx(\n                (int16_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y],\n                (int16_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X],\n                (int16_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y],\n                (int16_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]));"),
 "transmit_sends_the_headquarters_only_on_a_column": (S,
   "        if (vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X]) {",
   "        if (1) {"),
 "transmit_guards_the_headquarters_on_the_column_not_the_row": (S,
   "        if (vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X]) {",
   "        if (vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y]) {"),
 # Dropping `code' leaves it set-but-not-used and -Werror catches it, which is
 # not a test, so this is spelled as an exchange of the two values the last
 # two INVSets carry.
 "transmit_sends_the_code_and_the_place_the_right_way_round": (S,
   "        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_CODE, code);\n        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_NUM,\n                     (int16_t)((int16_t)(int8_t)simulation->tkteams[simcur] >>\n                               OMEGA_TM_PLACE));",
   "        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_CODE,\n                     (int16_t)((int16_t)(int8_t)simulation->tkteams[simcur] >>\n                               OMEGA_TM_PLACE));\n        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_NUM, code);"),
 "transmit_sends_the_senders_place": (S,
   "                     (int16_t)((int16_t)(int8_t)simulation->tkteams[simcur] >>\n                               OMEGA_TM_PLACE));",
   "                     (int16_t)((int16_t)(int8_t)simulation->tkteams[simcur] &\n                               OMEGA_TM_TEAM));"),
 "transmit_measures_the_recipient": (S,
   "        omega_tnkdist(simulation, i);",
   "        omega_tnkdist(simulation, simcur);"),
 "transmit_slot_is_eighty_six": (S,
   "    case 0x56: /* slot  86, transmit (0x2C662) */\n        return omega_transmit(simulation, tank);",
   "    case 0x55: /* slot  86, transmit (0x2C662) */\n        return omega_transmit(simulation, tank);"),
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
