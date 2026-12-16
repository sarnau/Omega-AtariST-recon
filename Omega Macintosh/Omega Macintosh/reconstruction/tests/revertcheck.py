#!/usr/bin/env python3
"""Revert-check one rule at a time against the named tests.

The driver is general; MUT below is the LAST-TWO revision's table -- optab
slots 66 and 67, `IF <value> <rel> <value> + <value> THEN' and its minus
form (Macintosh ifadd 0x2BE34 and ifsub 0x2BE7E = recon/omega/ifops.c), plus
the shared evaluator ccl_compare 0x2A336 (= recon/omega/operand.c `oprel'),
whose byte mask and false-by-default arm this revision read off the switch
table and put right.  Kept as the record of what that revision checked and
as the pattern for the next.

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
 # --- ccl_compare (0x2A336) = recon/omega/operand.c `oprel' ---------------
 # NOT in the table, and INERT BY CONSTRUCTION rather than untested: the
 # `andiw #255,%fp@(8)' on the LEFT operand.  The original needs it because
 # opval() sign-extends a register byte, so a register of 200 arrives there
 # as 0xFFC8; this directory's registers and literals are uint8_t and 0..127,
 # so no program can hand ccl_compare a left operand outside 0..255 and no
 # fixture can separate the two spellings.  Dropping it still passes, which
 # is why it is named here instead of counted.  The RIGHT operand's mask is
 # a different matter -- slots 66 and 67 put a WORD sum through it -- and is
 # checked below.
 "compare_masks_the_right_operand_to_a_byte": (V,
   "    lhs = (uint16_t)(lhs & 0xffu);\n    rhs = (uint16_t)(rhs & 0xffu);",
   "    lhs = (uint16_t)(lhs & 0xffu);"),
 "an_unknown_relation_is_false": (V,
   "    case 5: /* <= */\n        return lhs <= rhs;\n    default:\n        return false;",
   "    case 5: /* <= */\n        return lhs <= rhs;\n    default:\n        return true;"),
 "the_relation_encodings_keep_their_order": (V,
   "    case 2: /* <  */\n        return lhs < rhs;\n    case 3: /* >  */\n        return lhs > rhs;",
   "    case 2: /* <  */\n        return lhs > rhs;\n    case 3: /* >  */\n        return lhs < rhs;"),
 # --- slots 66 and 67, ifadd 0x2BE34 and ifsub 0x2BE7E --------------------
 "if_sub_subtracts_the_second_operand_from_the_first": (V,
   "                    subtract ? (uint16_t)(first - second)\n                             : (uint16_t)(first + second)));",
   "                    subtract ? (uint16_t)(second - first)\n                             : (uint16_t)(first + second)));"),
 # Dropping the second read outright leaves it set-but-not-used and -Werror
 # does the catching, which is not a test, so the sum is spelled as using
 # only the operand it parked -- which still consumes both bytes.
 "the_sum_adds_the_second_operand": (V,
   "                    subtract ? (uint16_t)(first - second)\n                             : (uint16_t)(first + second)));",
   "                    subtract ? (uint16_t)(first - second)\n                             : first));"),
 "the_relation_is_a_raw_byte_and_not_an_operand": (V,
   "    uint16_t second;\n    uint8_t op;\n    OmegaCclResult result = omega_ccl_read_operand(vm, &lhs);\n    if (result != OMEGA_CCL_OK) {\n        return result;\n    }\n    result = read_byte(vm, &op);",
   "    uint16_t second;\n    uint16_t decoded;\n    uint8_t op;\n    OmegaCclResult result = omega_ccl_read_operand(vm, &lhs);\n    if (result != OMEGA_CCL_OK) {\n        return result;\n    }\n    result = omega_ccl_read_operand(vm, &decoded);\n    op = (uint8_t)decoded;"),
 "the_relation_is_not_masked_to_seven_bits": (V,
   "    /* The operand fetched FIRST is the minuend; ccl_compare masks the rest. */\n    return omega_ccl_if_then(",
   "    op = (uint8_t)(op & 0x7fu);\n    return omega_ccl_if_then("),
 "the_relation_is_read_after_the_first_operand": (V,
   "    OmegaCclResult result = omega_ccl_read_operand(vm, &lhs);\n    if (result != OMEGA_CCL_OK) {\n        return result;\n    }\n    result = read_byte(vm, &op);\n    if (result != OMEGA_CCL_OK) {\n        return result;\n    }\n    result = omega_ccl_read_operand(vm, &first);",
   "    OmegaCclResult result = read_byte(vm, &op);\n    if (result != OMEGA_CCL_OK) {\n        return result;\n    }\n    result = omega_ccl_read_operand(vm, &lhs);\n    if (result != OMEGA_CCL_OK) {\n        return result;\n    }\n    result = omega_ccl_read_operand(vm, &first);"),
 "the_two_statements_end_in_if_then": (V,
   "    /* The operand fetched FIRST is the minuend; ccl_compare masks the rest. */\n    return omega_ccl_if_then(\n        vm, compare(lhs, op,\n                    subtract ? (uint16_t)(first - second)\n                             : (uint16_t)(first + second)));",
   "    (void)compare(lhs, op,\n                  subtract ? (uint16_t)(first - second)\n                           : (uint16_t)(first + second));\n    return OMEGA_CCL_OK;"),
 "the_two_statements_charge_no_cooldown": (V,
   "    /* The operand fetched FIRST is the minuend; ccl_compare masks the rest. */\n    return omega_ccl_if_then(",
   "    vm->cooldown = 5;\n    return omega_ccl_if_then("),
 # A handler cannot be told from its twin by a direct call, so the slot
 # numbers are checked as a pairwise exchange of the two optab cases.
 "slots_sixty_six_and_sixty_seven_are_not_exchanged": (V,
   "    case 0x42: /* slot  66, ifadd   (0x2BE34) */\n        return execute_if_compare_sum(vm, false);\n    case 0x43: /* slot  67, ifsub   (0x2BE7E) */\n        return execute_if_compare_sum(vm, true);",
   "    case 0x42: /* slot  66, ifadd   (0x2BE34) */\n        return execute_if_compare_sum(vm, true);\n    case 0x43: /* slot  67, ifsub   (0x2BE7E) */\n        return execute_if_compare_sum(vm, false);"),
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
