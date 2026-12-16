#!/usr/bin/env python3
"""Revert-check one rule at a time against the named tests.

The driver is general; MUT below is the heading revision's table, kept as
the record of what that revision checked and as the pattern for the next.

For each mutation: apply it to a pristine copy of the tree's three sources,
`rm -rf build`, rebuild, run the suite, and report WHICH named test failed.
A mutation that still passes is a rule no test catches.

    revertcheck.py            run every mutation
    revertcheck.py NAME ...   run only these
"""
import pathlib, shutil, subprocess, sys, os

ROOT = pathlib.Path("/Users/sarnau/GitHub/Omega-AtariST-recon/Omega Macintosh/"
                    "Omega Macintosh/reconstruction")
FILES = ["src/ccl_vm.c", "src/simulation.c", "include/omega_ccl_vm.h"]

# name -> (file, old, new)
MUT = {
 # --- dirto(): every answer, one at a time ---------------------------------
 "dirto_north_is_zero":        ("src/ccl_vm.c",
   "        return OMEGA_CCL_DIR_COUNT;\n    }\n    if (to_y > from_y) {",
   "        return OMEGA_CCL_NORTH;\n    }\n    if (to_y > from_y) {"),
 "dirto_same_square_is_north": ("src/ccl_vm.c",
   "    return -1;\n}\n\n/* Macintosh ccl_read_operand",
   "    return OMEGA_CCL_NORTH;\n}\n\n/* Macintosh ccl_read_operand"),
 "dirto_nw_becomes_ne":        ("src/ccl_vm.c",
   "        if (to_x < from_x) {\n            return OMEGA_CCL_NORTHWEST;",
   "        if (to_x < from_x) {\n            return OMEGA_CCL_NORTHEAST;"),
 "dirto_ne_becomes_nw":        ("src/ccl_vm.c",
   "        if (to_x > from_x) {\n            return OMEGA_CCL_NORTHEAST;",
   "        if (to_x > from_x) {\n            return OMEGA_CCL_NORTHWEST;"),
 "dirto_sw_becomes_se":        ("src/ccl_vm.c",
   "        if (to_x < from_x) {\n            return OMEGA_CCL_SOUTHWEST;",
   "        if (to_x < from_x) {\n            return OMEGA_CCL_SOUTHEAST;"),
 "dirto_se_becomes_sw":        ("src/ccl_vm.c",
   "        if (to_x > from_x) {\n            return OMEGA_CCL_SOUTHEAST;",
   "        if (to_x > from_x) {\n            return OMEGA_CCL_SOUTHWEST;"),
 "dirto_due_south_is_north":   ("src/ccl_vm.c",
   "        return OMEGA_CCL_SOUTH;\n    }\n    if (to_x < from_x) {",
   "        return OMEGA_CCL_NORTH;\n    }\n    if (to_x < from_x) {"),
 "dirto_west_becomes_east":    ("src/ccl_vm.c",
   "    if (to_x < from_x) {\n        return OMEGA_CCL_WEST;",
   "    if (to_x < from_x) {\n        return OMEGA_CCL_EAST;"),
 "dirto_east_becomes_west":    ("src/ccl_vm.c",
   "    if (to_x > from_x) {\n        return OMEGA_CCL_EAST;",
   "    if (to_x > from_x) {\n        return OMEGA_CCL_WEST;"),

 # --- the fold -------------------------------------------------------------
 "opturn_mask_dropped":        ("src/ccl_vm.c",
   "    uint8_t direction = (uint8_t)(requested_direction & OMEGA_CCL_DIR_MASK);\n\n    vm->cooldown = OMEGA_CCL_CY_ROTATE;\n    if (vm->system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE]",
   "    uint8_t direction = (uint8_t)requested_direction;\n\n    vm->cooldown = OMEGA_CCL_CY_ROTATE;\n    if (vm->system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE]"),
 "oprot_mask_dropped":         ("src/ccl_vm.c",
   "    uint8_t direction = (uint8_t)(requested_direction & OMEGA_CCL_DIR_MASK);\n    bool applied;",
   "    uint8_t direction = (uint8_t)requested_direction;\n    bool applied;"),

 # --- the helpers ----------------------------------------------------------
 "turnxy_reads_column_as_row": ("src/ccl_vm.c",
   """static OmegaCclResult turn_xy(OmegaCclVm *vm, int16_t row, int16_t col)
{
    return turn_tank(
        vm, (uint16_t)omega_ccl_dirto(
                (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y],
                (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X],""",
   """static OmegaCclResult turn_xy(OmegaCclVm *vm, int16_t row, int16_t col)
{
    return turn_tank(
        vm, (uint16_t)omega_ccl_dirto(
                (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X],
                (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y],"""),
 "rotxy_reads_column_as_row":  ("src/ccl_vm.c",
   """static OmegaCclResult rot_xy(OmegaCclVm *vm, int16_t row, int16_t col)
{
    return turn_scanner(
        vm, (uint16_t)omega_ccl_dirto(
                (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y],
                (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X],""",
   """static OmegaCclResult rot_xy(OmegaCclVm *vm, int16_t row, int16_t col)
{
    return turn_scanner(
        vm, (uint16_t)omega_ccl_dirto(
                (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X],
                (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y],"""),
 "turnxy_drives_the_turret":   ("src/ccl_vm.c",
   "static OmegaCclResult turn_xy(OmegaCclVm *vm, int16_t row, int16_t col)\n{\n    return turn_tank(",
   "static OmegaCclResult turn_xy(OmegaCclVm *vm, int16_t row, int16_t col)\n{\n    return turn_scanner("),
 "rotxy_drives_the_chassis":   ("src/ccl_vm.c",
   "static OmegaCclResult rot_xy(OmegaCclVm *vm, int16_t row, int16_t col)\n{\n    return turn_scanner(",
   "static OmegaCclResult rot_xy(OmegaCclVm *vm, int16_t row, int16_t col)\n{\n    return turn_tank("),

 # --- the operand order ----------------------------------------------------
 "trntoxy_row_first":          ("src/ccl_vm.c",
   "    return turn_xy(vm, (int16_t)y, (int16_t)x);",
   "    return turn_xy(vm, (int16_t)x, (int16_t)y);"),
 "rottoxy_row_first":          ("src/ccl_vm.c",
   "    return rot_xy(vm, (int16_t)y, (int16_t)x);",
   "    return rot_xy(vm, (int16_t)x, (int16_t)y);"),

 # --- the stored pairs -----------------------------------------------------
 "trnehq_pair_swapped":        ("src/ccl_vm.c",
   """    return turn_xy(
        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y],
        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X]);""",
   """    return turn_xy(
        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X],
        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y]);"""),
 "trnehq_reads_the_enemy":     ("src/ccl_vm.c",
   "        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y],\n        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X]);",
   "        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y],\n        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]);"),
 "trnenm_pair_swapped":        ("src/ccl_vm.c",
   """static OmegaCclResult execute_turn_to_enemy_tank(OmegaCclVm *vm)
{
    return turn_xy(
        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y],
        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]);""",
   """static OmegaCclResult execute_turn_to_enemy_tank(OmegaCclVm *vm)
{
    return turn_xy(
        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X],
        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y]);"""),
 "rotenm_pair_swapped":        ("src/ccl_vm.c",
   """static OmegaCclResult execute_rotate_to_enemy_tank(OmegaCclVm *vm)
{
    return rot_xy(
        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y],
        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]);""",
   """static OmegaCclResult execute_rotate_to_enemy_tank(OmegaCclVm *vm)
{
    return rot_xy(
        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X],
        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y]);"""),

 # --- R_DRAWDIR ------------------------------------------------------------
 "opturn_drops_drawdir":       ("src/ccl_vm.c",
   "    vm->system_variables[OMEGA_CCL_SYS_DRAW_DIR] = direction;\n    return OMEGA_CCL_OK;\n}\n\n/* Macintosh opcode 0x05 / 0x06 / 0x07",
   "    return OMEGA_CCL_OK;\n}\n\n/* Macintosh opcode 0x05 / 0x06 / 0x07"),
 "oprot_drops_drawdir":        ("src/ccl_vm.c",
   "    vm->system_variables[OMEGA_CCL_SYS_DRAW_DIR] = direction;\n    if (applied) {",
   "    if (applied) {"),
 "oprot_drawdir_is_vetoable":  ("src/ccl_vm.c",
   "    vm->system_variables[OMEGA_CCL_SYS_DRAW_DIR] = direction;\n    if (applied) {\n        /* oprot's own",
   "    if (applied) {\n        vm->system_variables[OMEGA_CCL_SYS_DRAW_DIR] = direction;\n        /* oprot's own"),
 "opturn_drawdir_is_vetoable": ("src/ccl_vm.c",
   """    if (vm->turn_tank(vm->turn_context, direction)) {
        vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = direction;
    }""",
   """    if (vm->turn_tank(vm->turn_context, direction)) {
        vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = direction;
    } else {
        return OMEGA_CCL_OK;
    }"""),
 "drawdir_written_before_the_guard": ("src/ccl_vm.c",
   """    uint8_t direction = (uint8_t)(requested_direction & OMEGA_CCL_DIR_MASK);\n\n    vm->cooldown = OMEGA_CCL_CY_ROTATE;\n    if (vm->system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE]""",
   """    uint8_t direction = (uint8_t)(requested_direction & OMEGA_CCL_DIR_MASK);\n\n    vm->cooldown = OMEGA_CCL_CY_ROTATE;\n    vm->system_variables[OMEGA_CCL_SYS_DRAW_DIR] = direction;\n    if (vm->system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE]"""),

  # --- the sinks ------------------------------------------------------------
 "no_hull_sink_installed":     ("src/simulation.c",
   "    omega_ccl_vm_set_turn_sink(&new_tank->vm, tnkturn_draws_the_hull,\n                               new_tank);",
   "    (void)tnkturn_draws_the_hull;"),
 "no_turret_sink_installed":   ("src/simulation.c",
   "    omega_ccl_vm_set_scanner_sink(&new_tank->vm, tnkrot_draws_the_turret,\n                                  new_tank);",
   "    (void)tnkrot_draws_the_turret;"),
 "the_hull_sink_vetoes":       ("src/simulation.c",
   "static bool tnkturn_draws_the_hull(void *context, uint8_t direction)\n{\n    (void)context;\n    (void)direction;\n    return true;",
   "static bool tnkturn_draws_the_hull(void *context, uint8_t direction)\n{\n    (void)context;\n    (void)direction;\n    return false;"),
 "the_turret_sink_vetoes":     ("src/simulation.c",
   "static bool tnkrot_draws_the_turret(void *context, uint8_t direction)\n{\n    (void)context;\n    (void)direction;\n    return true;",
   "static bool tnkrot_draws_the_turret(void *context, uint8_t direction)\n{\n    (void)context;\n    (void)direction;\n    return false;"),

 # --- the five optab slots, EXCHANGED in pairs so nothing is orphaned and
 #     the compiler cannot do the catching for a test -----------------------
 "slots_8_and_11_exchanged":  ("src/ccl_vm.c",
   "    case 0x08: /* slot   8, trntoxy (0x2C972) */\n        return execute_turn_to_xy(vm);\n    case 0x0b: /* slot  11, trnehq  (0x2C932) */\n        return execute_turn_to_enemy_hq(vm);",
   "    case 0x08: /* slot   8, trntoxy (0x2C972) */\n        return execute_turn_to_enemy_hq(vm);\n    case 0x0b: /* slot  11, trnehq  (0x2C932) */\n        return execute_turn_to_xy(vm);"),
 "slots_11_and_12_exchanged": ("src/ccl_vm.c",
   "    case 0x0b: /* slot  11, trnehq  (0x2C932) */\n        return execute_turn_to_enemy_hq(vm);\n    case 0x0c: /* slot  12, trnenm  (0x2C952) */\n        return execute_turn_to_enemy_tank(vm);",
   "    case 0x0b: /* slot  11, trnehq  (0x2C932) */\n        return execute_turn_to_enemy_tank(vm);\n    case 0x0c: /* slot  12, trnenm  (0x2C952) */\n        return execute_turn_to_enemy_hq(vm);"),
 "slots_56_and_57_exchanged": ("src/ccl_vm.c",
   "    case 0x38: /* slot  56, rottoxy (0x2C5D2) */\n        return execute_rotate_to_xy(vm);\n    case 0x39: /* slot  57, rotenm  (0x2C5B2) */\n        return execute_rotate_to_enemy_tank(vm);",
   "    case 0x38: /* slot  56, rottoxy (0x2C5D2) */\n        return execute_rotate_to_enemy_tank(vm);\n    case 0x39: /* slot  57, rotenm  (0x2C5B2) */\n        return execute_rotate_to_xy(vm);"),
 "slots_8_and_56_exchanged":  ("src/ccl_vm.c",
   "    case 0x08: /* slot   8, trntoxy (0x2C972) */\n        return execute_turn_to_xy(vm);",
   "    case 0x08: /* slot   8, trntoxy (0x2C972) */\n        return execute_rotate_to_xy(vm);\n    case 0x3f:\n        return execute_turn_to_xy(vm);"),
 "slots_12_and_57_exchanged": ("src/ccl_vm.c",
   "    case 0x0c: /* slot  12, trnenm  (0x2C952) */\n        return execute_turn_to_enemy_tank(vm);",
   "    case 0x0c: /* slot  12, trnenm  (0x2C952) */\n        return execute_rotate_to_enemy_tank(vm);\n    case 0x3f:\n        return execute_turn_to_enemy_tank(vm);"),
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
            print(f"{name}: ANCHOR NOT UNIQUE ({text.count(old)})"); bad.append(name); continue
        path.write_text(text.replace(old, new))
        rc, out = build_and_run()
        restore(snap)
        if rc == 0:
            print(f"{name}: *** STILL PASSES ***")
            bad.append(name)
        else:
            line = [l for l in out.splitlines() if "Assertion" in l or "error:" in l]
            print(f"{name}: caught -> {line[0][:160] if line else out.strip().splitlines()[-1][:160]}")
finally:
    restore(snap)
print()
print("UNCAUGHT:", bad or "none")
