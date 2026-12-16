#!/usr/bin/env python3
"""Revert-check one rule at a time against the named tests.

The driver is general; MUT below is the SERIES revision's table (batlset,
fldrnd, savesim, simval, rstbatl and simidle's between-battle half), kept as
the record of what that revision checked and as the pattern for the next.

For each mutation: apply it to a pristine copy of the tree's sources,
`rm -rf build`, rebuild, run the suite, and report WHICH named test failed.
A mutation that still passes is a rule no test catches.

    revertcheck.py            run every mutation
    revertcheck.py NAME ...   run only these

Result for the series revision: 80 of the 81 below were caught by a NAMED
test.  The one that is not, `rstbatl_does_not_reset_the_panel', is INERT BY
CONSTRUCTION and is named as such beside the line it mutates -- batlset's own
tail clears the very two words rstbatl's simval(3) clears, three instructions
earlier, so no state separates the two spellings.  simidle's simval(3) is a
different call on a different arm and IS caught.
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
 # --- batlset: the register wipe and what survives it ---------------------
 "wins_not_saved": (S,
   "        n = (int16_t)vm->system_variables[OMEGA_CCL_SYS_WINS];\n",
   "        n = 0;\n"),
 "wins_not_written_back": (S,
   "        vm->system_variables[OMEGA_CCL_SYS_WINS] = (uint8_t)n;\n",
   "        vm->system_variables[OMEGA_CCL_SYS_WINS] = (uint8_t)(n * 0);\n"),
 "wipe_misses_the_user_variables": (S,
   "        memset(vm->user_variables, 0, sizeof(vm->user_variables));\n",
   ""),
 "wipe_misses_the_system_registers": (S,
   "        memset(vm->system_variables, 0, sizeof(vm->system_variables));\n",
   ""),
 "pc_not_reset": (S, "        vm->pc = 0;\n        vm->cooldown = 0;",
                     "        vm->cooldown = 0;"),
 "cooldown_not_reset": (S, "        vm->cooldown = 0;\n        vm->return_depth = 0;",
                           "        vm->return_depth = 0;"),
 "depth_not_reset": (S, "        vm->return_depth = 0;\n        /*\n         * THE REGISTER WIPE",
                        "        /*\n         * THE REGISTER WIPE"),

 # --- batlset: the scanner ------------------------------------------------
 "scanner_part_ten_takes_the_formula": (S,
   "        if (n == 10) {\n            vm->system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 4;\n        } else {",
   "        if (n == 0) {\n            vm->system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 4;\n        } else {"),
 "scanner_angle_formula_off_by_one": (S,
   "                (uint8_t)((n - 1) % 3 + 1);",
   "                (uint8_t)(n % 3 + 1);"),
 "scanner_range_second_band": (S,
   "            (uint8_t)(n < 4 ? 20 : n < 7 ? 35 : 50);",
   "            (uint8_t)(n < 4 ? 20 : n < 8 ? 35 : 50);"),
 "scanner_range_first_band": (S,
   "            (uint8_t)(n < 4 ? 20 : n < 7 ? 35 : 50);\n",
   "            (uint8_t)(n < 3 ? 20 : n < 7 ? 35 : 50);\n"),
 "angle_and_range_registers_exchanged": (S,
   "            vm->system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] =\n                (uint8_t)((n - 1) % 3 + 1);",
   "            vm->system_variables[OMEGA_CCL_SYS_SCAN_RANGE] =\n                (uint8_t)((n - 1) % 3 + 1);"),

 # --- batlset: the square -------------------------------------------------
 "saved_square_never_taken": (S,
   "        if (simulation->posrow[i] < OMEGA_MAP_SIZE) {",
   "        if (simulation->posrow[i] < 0) {"),
 "saved_square_not_marked": (S,
   "            omega_fldocc(&simulation->field, simulation->posrow[i],\n                         simulation->poscol[i]);\n",
   ""),
 "saved_square_axes_exchanged": (S,
   "            omega_invset(simulation, i, OMEGA_CCL_SYS_TANK_Y,\n                         simulation->posrow[i]);",
   "            omega_invset(simulation, i, OMEGA_CCL_SYS_TANK_Y,\n                         simulation->poscol[i]);"),
 "a_failed_placement_carries_on": (S,
   "             * the last battle left in its registers.\n             */\n            return false;",
   "             * the last battle left in its registers.\n             */\n            continue;"),
 "positions_start_at_row_zero": (S,
   "        simulation->posrow[i] = OMEGA_POS_NONE;",
   "        simulation->posrow[i] = 0;"),

 # --- batlset: clrdest, the derived registers and the team ----------------
 "clrdest_dropped": (S,
   "        vm->system_variables[OMEGA_CCL_SYS_DESTINATION_Y] =\n            vm->system_variables[OMEGA_CCL_SYS_TANK_Y];\n",
   ""),
 "tank_num_takes_the_team_nibble": (S,
   "            (uint8_t)((simulation->tkteams[i] >> OMEGA_TM_PLACE) &\n                      OMEGA_TM_TEAM);",
   "            (uint8_t)(simulation->tkteams[i] & OMEGA_TM_TEAM);"),
 "tank_weapon_dropped": (S,
   "        vm->system_variables[OMEGA_CCL_SYS_TANK_WEAPON] =\n            vm->parts[OMEGA_CCL_PART_WEAPON];",
   "        vm->system_variables[OMEGA_CCL_SYS_TANK_WEAPON] =\n            vm->parts[OMEGA_CCL_PART_SCANNER];"),
 "kits_are_not_gated_on_the_item": (S,
   "        if (vm->specials[OMEGA_CCL_SPECIAL_REPAIR]) {",
   "        if (1) {"),
 "remotes_are_not_gated_on_the_item": (S,
   "        if (vm->specials[OMEGA_CCL_SPECIAL_LAUNCHER]) {",
   "        if (1) {"),
 "kits_count_is_three": ("include/omega_ccl_vm.h", "enum { OMEGA_CCL_KITS_START = 4, OMEGA_CCL_REMOTES_START = 4 };",
                           "enum { OMEGA_CCL_KITS_START = 3, OMEGA_CCL_REMOTES_START = 4 };"),
 "remotes_count_is_three": ("include/omega_ccl_vm.h", "enum { OMEGA_CCL_KITS_START = 4, OMEGA_CCL_REMOTES_START = 4 };",
                               "enum { OMEGA_CCL_KITS_START = 4, OMEGA_CCL_REMOTES_START = 3 };"),
 "team_test_uses_the_nibble_not_the_byte": (S,
   "        if (simulation->tkteams[i]) {\n            n = (int16_t)((simulation->tkteams[i] & OMEGA_TM_TEAM) - 1);",
   "        if (curtnk->team) {\n            n = (int16_t)((simulation->tkteams[i] & OMEGA_TM_TEAM) - 1);"),
 "ally_hq_axes_exchanged": (S,
   "                vm->system_variables[OMEGA_CCL_SYS_ALLY_HQ_Y] =\n                    simulation->start_y[n];\n                vm->system_variables[OMEGA_CCL_SYS_ALLY_HQ_X] =\n                    simulation->start_x[n];",
   "                vm->system_variables[OMEGA_CCL_SYS_ALLY_HQ_Y] =\n                    simulation->start_x[n];\n                vm->system_variables[OMEGA_CCL_SYS_ALLY_HQ_X] =\n                    simulation->start_y[n];"),
 "ally_hq_slot_not_offset": (S,
   "                vm->system_variables[OMEGA_CCL_SYS_ALLY_HQ_Y] =\n                    simulation->start_y[n];\n",
   "                vm->system_variables[OMEGA_CCL_SYS_ALLY_HQ_Y] =\n                    simulation->start_y[n ? 0 : 1];\n"),
 "commlink_not_switched_on": (S,
   "            vm->system_variables[OMEGA_CCL_SYS_COMMLINK] = 1;\n        } else {",
   "        } else {"),
 "unteamed_tank_not_counted": (S,
   "        } else {\n            ++simulation->team_live[OMEGA_SIM_TEAM_NONE];\n        }",
   "        } else {\n            (void)0;\n        }"),
 "team_counter_off_by_one": (S,
   "                ++simulation->team_live[n + 1];",
   "                ++simulation->team_live[n];"),

 # --- batlset: the tail ---------------------------------------------------
 "tmlive_not_zeroed_first": (S,
   "    simulation->team_live[OMEGA_SIM_TEAM_NONE] = 0;\n    simulation->team_live[OMEGA_SIM_TEAM_1] = 0;\n    simulation->team_live[OMEGA_SIM_TEAM_2] = 0;\n",
   ""),
 "seltank_does_not_follow_tank_zero": (S,
   "    simulation->curtank = 0;\n    simulation->live_count",
   "    simulation->live_count"),
 "numlive_not_reset": (S,
   "    simulation->live_count = simulation->tank_count;\n", ""),
 "stall_not_cleared": (S, "    simulation->stall_time = 0;\n    simulation->del_col = 0;",
                          "    simulation->del_col = 0;"),
 "blip_deltas_not_cleared": (S,
   "    simulation->del_col = 0;\n    simulation->del_row = 0;\n    simulation->alternate_pass = false;",
   "    simulation->alternate_pass = false;"),
 "pass_flag_not_reset": (S, "    simulation->alternate_pass = false;\n    return true;\n}",
                            "    return true;\n}"),

 # --- the fuel write ------------------------------------------------------
 "battle_start_fuel_is_clamped": (V,
   "    vm->system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] = (uint8_t)level;",
   "    vm->system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] =\n        (uint8_t)(level > 100 ? 100 : level);"),

 # --- fldrnd --------------------------------------------------------------
 "fldrnd_rand_plus_one_dropped": (F,
   "        row = (int16_t)(omega_simulation_rand(simulation, 62) + 1);",
   "        row = (int16_t)omega_simulation_rand(simulation, 62);"),
 "fldrnd_rand_limit_is_sixtythree": (F,
   "        col = (int16_t)(omega_simulation_rand(simulation, 62) + 1);",
   "        col = (int16_t)(omega_simulation_rand(simulation, 63) + 1);"),
 "fldrnd_draws_no_darts": (F, "    for (i = ok = 0; i < OMEGA_FLDRND_DARTS && !ok; i++) {",
                              "    for (i = ok = 0; i < 0 && !ok; i++) {"),
 "fldrnd_asks_fldok_about_this_tank": (F,
   "        ok = omega_fldok(simulation, row, col, -1);",
   "        ok = omega_fldok(simulation, row, col, n);"),
 "fldrnd_sweep_starts_at_the_border": (F,
   "        for (row = 1; row < OMEGA_MAP_LAST; row++) {\n            for (col = 1; col < OMEGA_MAP_LAST; col++) {",
   "        for (row = 0; row < OMEGA_MAP_LAST; row++) {\n            for (col = 0; col < OMEGA_MAP_LAST; col++) {"),
 "fldrnd_sweep_asks_about_this_tank": (F,
   "                if ((ok = omega_fldok(simulation, row, col, -1)) != 0) {",
   "                if ((ok = omega_fldok(simulation, row, col, n)) != 0) {"),
 "fldrnd_does_not_mark_the_square": (F,
   "            simulation->field.cell[row][col] |= OMEGA_FM_TANK;\n", ""),
 "fldrnd_axes_exchanged": (F,
   "            omega_invset(simulation, n, OMEGA_CCL_SYS_TANK_Y, row);\n            omega_invset(simulation, n, OMEGA_CCL_SYS_TANK_X, col);",
   "            omega_invset(simulation, n, OMEGA_CCL_SYS_TANK_Y, col);\n            omega_invset(simulation, n, OMEGA_CCL_SYS_TANK_X, row);"),
 "fldrnd_negative_index_wrong": (F,
   "                                              (unsigned)(-1 - n),",
   "                                              (unsigned)(-n),"),
 "fldrnd_start_square_axes_exchanged": (F,
   "                                              (uint8_t)row, (uint8_t)col);",
   "                                              (uint8_t)col, (uint8_t)row);"),
 "fldrnd_negative_marks_the_square_too": (F,
   "                                              (uint8_t)row, (uint8_t)col);\n        } else {",
   "                                              (uint8_t)row, (uint8_t)col);\n            simulation->field.cell[row][col] |= OMEGA_FM_TANK;\n        } else {"),
 "fldrnd_writes_even_when_it_failed": (F,
   "    if (ok) {\n        if (n < 0) {", "    if (1) {\n        if (n < 0) {"),

 # --- savesim -------------------------------------------------------------
 "savesim_places_start_at_zero": (S, "    i = 0;\n    b = c = 1;", "    i = 0;\n    b = c = 0;"),
 "savesim_shares_one_counter": (S,
   "            simulation->tkteams[i] |= (uint8_t)(c << OMEGA_TM_PLACE);\n            c++;",
   "            simulation->tkteams[i] |= (uint8_t)(b << OMEGA_TM_PLACE);\n            b++;"),
 "savesim_place_shift_is_one": (S,
   "            simulation->tkteams[i] |= (uint8_t)(b << OMEGA_TM_PLACE);",
   "            simulation->tkteams[i] |= (uint8_t)(b << 1);"),
 "savesim_numbers_an_unteamed_tank": (S,
   "        if (simulation->tkteams[i] == OMEGA_SIM_TEAM_1) {",
   "        if (simulation->tkteams[i] != OMEGA_SIM_TEAM_2) {"),
 "savesim_does_not_wipe_the_ranks": (S,
   "    memset(simulation->tkranks, 0, sizeof(simulation->tkranks));\n", ""),
 "savesim_wipes_only_the_roster": (S,
   "    memset(simulation->tkranks, 0, sizeof(simulation->tkranks));",
   "    memset(simulation->tkranks, 0, simulation->tank_count * OMEGA_SIM_PLACES);"),
 "savesim_does_not_clear_numbatl": (S, "    simulation->numbatl = 0;\n    if (simulation->write_sim", "    if (simulation->write_sim"),
 "savesim_also_clears_the_wins": (S,
   "    memset(simulation->tkranks, 0, sizeof(simulation->tkranks));",
   "    memset(simulation->tkranks, 0, sizeof(simulation->tkranks));\n    omega_invset(simulation, 0, OMEGA_CCL_SYS_WINS, 0);"),
 "savesim_does_not_write": (S,
   "    if (simulation->write_sim != NULL) {\n        return simulation->write_sim(simulation->write_sim_context);\n    }\n    return true;\n}",
   "    return true;\n}"),

 # --- simval --------------------------------------------------------------
 "simval_case_three_does_not_reset": (S,
   "        simulation->del_col = 0;\n        simulation->del_row = 0;\n        break;",
   "        break;"),
 "simval_cases_one_and_two_exchanged": (S,
   "    case 1:\n        return simulation->del_row;\n    case 2:\n        return simulation->del_col;",
   "    case 1:\n        return simulation->del_col;\n    case 2:\n        return simulation->del_row;"),
 "simval_case_zero_is_not_numlive": (S,
   "    case 0:\n        return (int16_t)simulation->live_count;",
   "    case 0:\n        return simulation->stall_time;"),
 "simval_case_three_clears_numlive_too": (S,
   "        simulation->del_col = 0;\n        simulation->del_row = 0;\n        break;",
   "        simulation->del_col = 0;\n        simulation->del_row = 0;\n        simulation->live_count = 0;\n        break;"),
 "simval_default_resets": (S,
   "    default:\n        break;\n    }\n    return 0;\n}",
   "    default:\n        simulation->del_col = 0;\n        simulation->del_row = 0;\n        break;\n    }\n    return 0;\n}"),

 # --- rstbatl -------------------------------------------------------------
 "rstbatl_ignores_a_failed_reload": (S,
   "        !simulation->load_field(simulation->load_field_context,\n                                &simulation->field)) {\n        return;\n    }",
   "        !simulation->load_field(simulation->load_field_context,\n                                &simulation->field)) {\n        (void)0;\n    }"),
 "rstbatl_stamps_a_team_with_no_square": (S,
   "    if (simulation->start_y[0]) {\n        omega_fldset(simulation, simulation->start_y[0],",
   "    if (1) {\n        omega_fldset(simulation, simulation->start_y[0],"),
 "rstbatl_stamps_the_wrong_code": (S,
   "                     simulation->start_x[0], OMEGA_TR_HQ);",
   "                     simulation->start_x[0], OMEGA_TR_HQRUIN);"),
 "rstbatl_stamps_only_one_team": (S,
   "    if (simulation->start_y[1]) {\n        omega_fldset(simulation, simulation->start_y[1],\n                     simulation->start_x[1], OMEGA_TR_HQ);\n    }\n",
   ""),
 "rstbatl_stamp_axes_exchanged": (S,
   "        omega_fldset(simulation, simulation->start_y[1],\n                     simulation->start_x[1], OMEGA_TR_HQ);",
   "        omega_fldset(simulation, simulation->start_x[1],\n                     simulation->start_y[1], OMEGA_TR_HQ);"),
 "rstbatl_does_not_set_the_battle_up": (S,
   "    (void)omega_batlset(simulation);\n    simulation->simrun = -1;",
   "    simulation->simrun = -1;"),
 "rstbatl_leaves_the_run_flag_clear": (S,
   "    (void)omega_batlset(simulation);\n    simulation->simrun = -1;",
   "    (void)omega_batlset(simulation);\n    simulation->simrun = 0;"),
 "rstbatl_does_not_read_the_menu": (S,
   "        simulation->simstep =\n            (int8_t)simulation->menu_query(simulation->menu_query_context,",
   "        simulation->simstep = (int8_t)0 *\n            (int8_t)simulation->menu_query(simulation->menu_query_context,"),
 "rstbatl_does_not_reset_the_panel": (S,
   "    (void)omega_simval(simulation, 3);\n}", "}"),

 # --- the series ----------------------------------------------------------
 "series_runs_one_battle_too_many": (S,
   "        if (simulation->batlcur < simulation->batltot) {",
   "        if (simulation->batlcur <= simulation->batltot) {"),
 "series_endings_exchanged": (S,
   "        } else if (simulation->simmode == OMEGA_SM_EVAL) {",
   "        } else if (simulation->simmode != OMEGA_SM_EVAL) {"),
 "series_completed_does_not_stop_the_run": (S,
   "            simulation->simrun = 0;\n            simulation->simstep = 0;",
   "            (void)0;"),
 "series_write_ignores_prtkind": (S,
   "        if (simulation->prtkind == OMEGA_PK_SIM &&\n            simulation->simmode != OMEGA_SM_TEST &&",
   "        if (simulation->simmode != OMEGA_SM_TEST &&"),
 "series_write_ignores_the_test_screen": (S,
   "            simulation->simmode != OMEGA_SM_TEST &&\n            simulation->write_sim != NULL) {",
   "            simulation->write_sim != NULL) {"),
 "series_write_calls_savesim": (S,
   "            (void)simulation->write_sim(simulation->write_sim_context);",
   "            (void)omega_savesim(simulation);"),
 "launscn_team_test_uses_the_nibble": (S,
   "                (simulation->tkteams[i] == 0 ||\n                 simulation->tanks[i].team != curtnk->team)) {",
   "                (simulation->tanks[i].team == 0 ||\n                 simulation->tanks[i].team != curtnk->team)) {"),
 "set_tank_team_does_not_write_the_raw_byte": (S,
   "    simulation->tkteams[tank->index] = team;",
   "    (void)0;"),
 "series_does_not_reset_the_panel": (S,
   "        (void)omega_simval(simulation, 3);\n        /*\n         * `if (prtkind == PK_SIM",
   "        /*\n         * `if (prtkind == PK_SIM"),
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
