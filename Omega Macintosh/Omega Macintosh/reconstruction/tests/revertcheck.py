#!/usr/bin/env python3
"""Revert-check one rule at a time against the named tests.

The driver is general; MUT below is the VIEWPORT revision's table -- the
geometry predicates the simulation depends on (vwtop 0x51F6, vwleft 0x51E0,
inview 0x5134, fldvis 0x542E, fldxy 0x5250, fldin 0x5636 = recon/omega's
vwtop.c, vwleft.c, inview.c, fldvis.c, fldxy.c, fldin.c), the option word
behind fldvis (optchk 0x5060, optset 0x5098, optinit 0x5034), setclip's own
arithmetic (0xA930 = setclip.c) and sndfx's return contract (0x4EA4 =
sndfx.c), plus tnkmov's one non-drawing repaint line (0x5EB8 = tnkmov.c).
Kept as the record of what that revision checked and as the pattern for the
next.

For each mutation: apply it to a pristine copy of the tree's sources,
`rm -rf build`, rebuild, run the suite, and report WHICH named test failed.
A mutation that still passes is a rule no test catches.

    revertcheck.py            run every mutation
    revertcheck.py NAME ...   run only these

A mutation the COMPILER catches is not caught by a test, and the driver says
so; where that happened the mutation was re-spelled as a pairwise exchange,
which compiles cleanly and is exactly the mistake the code can make.
"""
import pathlib, shutil, subprocess, sys

ROOT = pathlib.Path("/Users/sarnau/GitHub/Omega-AtariST-recon/Omega Macintosh/"
                    "Omega Macintosh/reconstruction")
FILES = ["src/ccl_vm.c", "src/simulation.c", "src/field.c", "src/viewport.c",
         "include/omega_ccl_vm.h", "include/omega_simulation.h",
         "include/omega_viewport.h"]

S = "src/simulation.c"
F = "src/field.c"
V = "src/ccl_vm.c"
W = "src/viewport.c"
H = "include/omega_ccl_vm.h"

MUT = {
 # --- vwtop (0x51F6) and vwleft (0x51E0) ----------------------------------
 # NOT in the table, and INERT BY CONSTRUCTION rather than untested: Origin's
 # max lets the FIRST argument win a tie (`cmpw %d6,%d7 / blts' at 0x14DD2),
 # where the ST's committed minmax.c lets the second.  A tie means the two
 # values are equal, so no caller in the game -- and no test -- can separate
 # `a < b ? b : a' from `a > b ? a : b'.  Exchanging omega_max's two arms
 # still passes, which is why it is named here instead of counted.
 #
 # Also NOT in the table, for the same reason: the SIGN of currow/curcol.
 # Both readers widen with `moveb / extw', but every writer in the game puts
 # a square from 0..63 there, so int8_t and uint8_t agree on every reachable
 # value.
 "the_near_clamp_is_minus_three": (W,
   "    return omega_max((int16_t)(simulation->cur_row - OMEGA_MAPVIEW / 2),\n                     OMEGA_VIEW_LOW_CLAMP);",
   "    return omega_max((int16_t)(simulation->cur_row - OMEGA_MAPVIEW / 2),\n                     0);"),
 "there_is_no_far_clamp_on_the_top_row": (W,
   "    return omega_max((int16_t)(simulation->cur_row - OMEGA_MAPVIEW / 2),\n                     OMEGA_VIEW_LOW_CLAMP);",
   "    int16_t top = omega_max((int16_t)(simulation->cur_row - OMEGA_MAPVIEW / 2),\n                     OMEGA_VIEW_LOW_CLAMP);\n    if (top > OMEGA_MAP_SIZE - OMEGA_MAPVIEW) {\n        top = OMEGA_MAP_SIZE - OMEGA_MAPVIEW;\n    }\n    return top;"),
 "there_is_no_far_clamp_on_the_left_column": (W,
   "    return omega_max((int16_t)(simulation->cur_col - OMEGA_MAPVIEW / 2),\n                     OMEGA_VIEW_LOW_CLAMP);",
   "    int16_t left = omega_max((int16_t)(simulation->cur_col - OMEGA_MAPVIEW / 2),\n                     OMEGA_VIEW_LOW_CLAMP);\n    if (left > OMEGA_MAP_SIZE - OMEGA_MAPVIEW) {\n        left = OMEGA_MAP_SIZE - OMEGA_MAPVIEW;\n    }\n    return left;"),
 "the_half_window_is_subtracted_from_the_centre": (W,
   "    return omega_max((int16_t)(simulation->cur_row - OMEGA_MAPVIEW / 2),\n                     OMEGA_VIEW_LOW_CLAMP);",
   "    return omega_max((int16_t)(simulation->cur_row - OMEGA_MAPVIEW),\n                     OMEGA_VIEW_LOW_CLAMP);"),
 # The two origins read different globals; a pairwise exchange is what a
 # reader can actually get wrong and it compiles cleanly.
 "the_two_origins_are_not_exchanged": (W,
   "    return omega_max((int16_t)(simulation->cur_row - OMEGA_MAPVIEW / 2),\n                     OMEGA_VIEW_LOW_CLAMP);\n}",
   "    return omega_max((int16_t)(simulation->cur_col - OMEGA_MAPVIEW / 2),\n                     OMEGA_VIEW_LOW_CLAMP);\n}"),
 # --- inview (0x5134) -----------------------------------------------------
 # NOT in the table, and INERT BY CONSTRUCTION: inview caches vwtop()'s and
 # vwleft()'s answers in its frame and calls each ONCE (`linkw %fp,#-4',
 # 0x5138 and 0x5140), where the `+ MAPVIEW' halves could have called again.
 # Neither origin can change between the four tests in a single-threaded
 # host, so calling twice is the same function; it is reproduced because it
 # is what the frame shows.
 "the_window_is_nine_squares_each_way": (W,
   "    return (int16_t)(row >= trow && row < trow + OMEGA_MAPVIEW &&\n                     col >= lcol && col < lcol + OMEGA_MAPVIEW);",
   "    return (int16_t)(row >= trow && row < trow + OMEGA_MAPVIEW - 1 &&\n                     col >= lcol && col < lcol + OMEGA_MAPVIEW);"),
 "the_near_bounds_are_inclusive": (W,
   "    return (int16_t)(row >= trow && row < trow + OMEGA_MAPVIEW &&\n                     col >= lcol && col < lcol + OMEGA_MAPVIEW);",
   "    return (int16_t)(row > trow && row < trow + OMEGA_MAPVIEW &&\n                     col >= lcol && col < lcol + OMEGA_MAPVIEW);"),
 "the_far_bounds_are_exclusive": (W,
   "    return (int16_t)(row >= trow && row < trow + OMEGA_MAPVIEW &&\n                     col >= lcol && col < lcol + OMEGA_MAPVIEW);",
   "    return (int16_t)(row >= trow && row <= trow + OMEGA_MAPVIEW &&\n                     col >= lcol && col < lcol + OMEGA_MAPVIEW);"),
 "inview_takes_the_row_first": (W,
   "    return (int16_t)(row >= trow && row < trow + OMEGA_MAPVIEW &&\n                     col >= lcol && col < lcol + OMEGA_MAPVIEW);",
   "    return (int16_t)(col >= trow && col < trow + OMEGA_MAPVIEW &&\n                     row >= lcol && row < lcol + OMEGA_MAPVIEW);"),
 # --- optchk (0x5060), optset (0x5098), optinit (0x5034) ------------------
 # `== mask' and not a bare test.  Observable only to a caller that names two
 # bits, and no caller in either image does, so the rule is INERT FROM PLAY;
 # the test reaches it by calling omega_optchk() directly, which is a thing a
 # host can do, and it is counted because it is caught.
 "optchk_demands_the_whole_mask": (W,
   "    return (int16_t)((simulation->optword & mask) == mask);",
   "    return (int16_t)((simulation->optword & mask) != 0);"),
 "optset_clears_on_a_false_flag": (W,
   "        simulation->optword = (int16_t)(simulation->optword & ~bits);",
   "        simulation->optword = (int16_t)(simulation->optword | bits);"),
 "option_init_clears_the_word_before_it_sets_the_two_bits": (W,
   "    simulation->optword = 0;\n    omega_optset(simulation, OMEGA_OPT_B5, 1);",
   "    omega_optset(simulation, OMEGA_OPT_B5, 1);"),
 "option_init_sets_both_spare_bits": (W,
   "    omega_optset(simulation, OMEGA_OPT_B5, 1);\n    omega_optset(simulation, OMEGA_OPT_B6, 1);",
   "    omega_optset(simulation, OMEGA_OPT_B5, 1);"),
 "option_init_puts_the_display_back_on_tank_zero": (W,
   "    omega_optset(simulation, OMEGA_OPT_B6, 1);\n    simulation->curtank = 0;",
   "    omega_optset(simulation, OMEGA_OPT_B6, 1);"),
 # --- fldvis (0x542E) -----------------------------------------------------
 "nothing_is_visible_while_the_graphics_bit_is_set": (W,
   "    return (int16_t)(!omega_optchk(simulation, OMEGA_OPT_NOGRAPH) &&\n                     omega_inview(simulation, y, x));",
   "    return (int16_t)(omega_inview(simulation, y, x));"),
 "fldvis_negates_the_option": (W,
   "    return (int16_t)(!omega_optchk(simulation, OMEGA_OPT_NOGRAPH) &&\n                     omega_inview(simulation, y, x));",
   "    return (int16_t)(omega_optchk(simulation, OMEGA_OPT_NOGRAPH) &&\n                     omega_inview(simulation, y, x));"),
 "fldvis_asks_about_the_graphics_bit_and_not_the_satellite_view": (W,
   "    return (int16_t)(!omega_optchk(simulation, OMEGA_OPT_NOGRAPH) &&\n                     omega_inview(simulation, y, x));",
   "    return (int16_t)(!omega_optchk(simulation, OMEGA_OPT_SATVIEW) &&\n                     omega_inview(simulation, y, x));"),
 "fldvis_hands_inview_the_row_first": (W,
   "    return (int16_t)(!omega_optchk(simulation, OMEGA_OPT_NOGRAPH) &&\n                     omega_inview(simulation, y, x));",
   "    return (int16_t)(!omega_optchk(simulation, OMEGA_OPT_NOGRAPH) &&\n                     omega_inview(simulation, x, y));"),
 # --- fldxy (0x5250) ------------------------------------------------------
 "the_row_gets_a_plus_one_and_the_column_does_not": (W,
   "    *py = (int16_t)(OMEGA_VIEW_TOP +\n                    (y - omega_vwtop(simulation) + 1) * OMEGA_VIEW_CELL);",
   "    *py = (int16_t)(OMEGA_VIEW_TOP +\n                    (y - omega_vwtop(simulation)) * OMEGA_VIEW_CELL);"),
 "the_plus_one_is_not_on_the_column": (W,
   "    *px = (int16_t)(OMEGA_VIEW_LEFT +\n                    (x - omega_vwleft(simulation)) * OMEGA_VIEW_CELL);",
   "    *px = (int16_t)(OMEGA_VIEW_LEFT +\n                    (x - omega_vwleft(simulation) + 1) * OMEGA_VIEW_CELL);"),
 "fldxy_takes_the_row_from_vwtop_and_the_column_from_vwleft": (W,
   "    *px = (int16_t)(OMEGA_VIEW_LEFT +\n                    (x - omega_vwleft(simulation)) * OMEGA_VIEW_CELL);\n    *py = (int16_t)(OMEGA_VIEW_TOP +\n                    (y - omega_vwtop(simulation) + 1) * OMEGA_VIEW_CELL);",
   "    *px = (int16_t)(OMEGA_VIEW_LEFT +\n                    (x - omega_vwtop(simulation)) * OMEGA_VIEW_CELL);\n    *py = (int16_t)(OMEGA_VIEW_TOP +\n                    (y - omega_vwleft(simulation) + 1) * OMEGA_VIEW_CELL);"),
 "the_two_pane_bases_are_not_exchanged": (W,
   "    *px = (int16_t)(OMEGA_VIEW_LEFT +\n                    (x - omega_vwleft(simulation)) * OMEGA_VIEW_CELL);\n    *py = (int16_t)(OMEGA_VIEW_TOP +",
   "    *px = (int16_t)(OMEGA_VIEW_TOP +\n                    (x - omega_vwleft(simulation)) * OMEGA_VIEW_CELL);\n    *py = (int16_t)(OMEGA_VIEW_LEFT +"),
 "a_square_is_eight_units_each_way": (W,
   "    *py = (int16_t)(OMEGA_VIEW_TOP +\n                    (y - omega_vwtop(simulation) + 1) * OMEGA_VIEW_CELL);",
   "    *py = (int16_t)(OMEGA_VIEW_TOP +\n                    (y - omega_vwtop(simulation) + 1) * 4);"),
 "fldxy_writes_the_row_through_its_third_parameter": (W,
   "                 int16_t x, int16_t *py, int16_t *px)",
   "                 int16_t x, int16_t *px, int16_t *py)"),
 # --- fldin (0x5636) ------------------------------------------------------
 "the_panes_far_bounds_are_exclusive": (W,
   "    return (int16_t)(sy >= OMEGA_VIEW_TOP && sy < OMEGA_VIEW_BOTTOM &&\n                     sx >= OMEGA_VIEW_LEFT && sx < OMEGA_VIEW_RIGHT);",
   "    return (int16_t)(sy >= OMEGA_VIEW_TOP && sy <= OMEGA_VIEW_BOTTOM &&\n                     sx >= OMEGA_VIEW_LEFT && sx <= OMEGA_VIEW_RIGHT);"),
 "the_panes_near_bounds_are_inclusive": (W,
   "    return (int16_t)(sy >= OMEGA_VIEW_TOP && sy < OMEGA_VIEW_BOTTOM &&\n                     sx >= OMEGA_VIEW_LEFT && sx < OMEGA_VIEW_RIGHT);",
   "    return (int16_t)(sy > OMEGA_VIEW_TOP && sy < OMEGA_VIEW_BOTTOM &&\n                     sx > OMEGA_VIEW_LEFT && sx < OMEGA_VIEW_RIGHT);"),
 "fldin_takes_the_pixel_row_first": (W,
   "    return (int16_t)(sy >= OMEGA_VIEW_TOP && sy < OMEGA_VIEW_BOTTOM &&\n                     sx >= OMEGA_VIEW_LEFT && sx < OMEGA_VIEW_RIGHT);",
   "    return (int16_t)(sx >= OMEGA_VIEW_TOP && sx < OMEGA_VIEW_BOTTOM &&\n                     sy >= OMEGA_VIEW_LEFT && sy < OMEGA_VIEW_RIGHT);"),
 # --- setclip (0xA930) ----------------------------------------------------
 # NOT in the table, and INERT BY CONSTRUCTION: the two clamps the original
 # does NOT have.  The near corner is never pulled DOWN to the screen and the
 # far corner never pulled UP to zero, but a rectangle that would need either
 # fails the `>=' test and is emptied, so adding the missing clamp gives the
 # same four zeroes.  Both were tried and both still pass.
 "the_near_corner_is_clamped_at_zero": (W,
   "    if (clip->top < 0) {\n        clip->top = 0;\n    }\n    if (clip->left < 0) {\n        clip->left = 0;\n    }",
   "    if (clip->left < 0) {\n        clip->left = 0;\n    }"),
 "the_far_corner_is_clamped_at_the_screen": (W,
   "    if (clip->bottom > screen->scrhigh(screen->context)) {\n        clip->bottom = screen->scrhigh(screen->context);\n    }",
   "    if (clip->bottom > 32000) {\n        clip->bottom = screen->scrhigh(screen->context);\n    }"),
 "the_height_bounds_the_bottom_and_the_width_the_right": (W,
   "    if (clip->bottom > screen->scrhigh(screen->context)) {\n        clip->bottom = screen->scrhigh(screen->context);\n    }\n    if (clip->right > screen->scrwide(screen->context)) {\n        clip->right = screen->scrwide(screen->context);\n    }",
   "    if (clip->bottom > screen->scrwide(screen->context)) {\n        clip->bottom = screen->scrwide(screen->context);\n    }\n    if (clip->right > screen->scrhigh(screen->context)) {\n        clip->right = screen->scrhigh(screen->context);\n    }"),
 "a_degenerate_rectangle_becomes_four_zeroes": (W,
   "    if (clip->top >= clip->bottom || clip->left >= clip->right) {\n        clip->top = clip->left = clip->bottom = clip->right = 0;\n    }",
   "    if (clip->top > clip->bottom || clip->left > clip->right) {\n        clip->top = clip->left = clip->bottom = clip->right = 0;\n    }"),
 "every_one_of_the_four_words_is_emptied": (W,
   "        clip->top = clip->left = clip->bottom = clip->right = 0;",
   "        clip->top = clip->left = clip->bottom = 0;"),
 "the_first_pair_is_the_near_corner": (W,
   "    screen->scalexy(screen->context, y1, x1, &clip->top, &clip->left);\n    screen->scalexy(screen->context, y2, x2, &clip->bottom, &clip->right);",
   "    screen->scalexy(screen->context, y2, x2, &clip->top, &clip->left);\n    screen->scalexy(screen->context, y1, x1, &clip->bottom, &clip->right);"),
 # --- sndfx (0x4EA4) ------------------------------------------------------
 "sound_off_answers_zero": (W,
   "                                item, OMEGA_MA_CHECK)) {\n        return 0;\n    }",
   "                                item, OMEGA_MA_CHECK)) {\n        return (int8_t)-1;\n    }"),
 "sound_off_plays_nothing": (W,
   "    if (!simulation->menu_query(simulation->menu_query_context, OMEGA_RS_MENU,\n                                item, OMEGA_MA_CHECK)) {\n        return 0;\n    }",
   "    (void)simulation->menu_query(simulation->menu_query_context,\n                                 OMEGA_RS_MENU, item, OMEGA_MA_CHECK);\n    if (0) {\n        return 0;\n    }"),
 "a_played_effect_answers_minus_one": (W,
   "    return (int8_t)-1;\n}",
   "    return (int8_t)1;\n}"),
 # Spelled as the refusal a reader would ADD, not as a disabled arm: dropping
 # the `else' outright leaves nothing for the compiler to object to but also
 # nothing to observe, and `n != n' is caught by -Wtautological-compare,
 # which is the compiler doing the catching and not a test.
 "an_unknown_effect_still_answers_that_it_played": (W,
   "    } else {\n        /* The default arm: Error(\"no sound effect %d\", n), a seam -- and it\n           falls into the same `moveq #-1' as the nine that played. */\n    }",
   "    } else {\n        return 0;\n    }"),
 "the_switch_runs_from_zero_to_eight": (W,
   "    if (n >= OMEGA_SFX_FIRST && n <= OMEGA_SFX_LAST) {",
   "    if (n >= OMEGA_SFX_FIRST + 1 && n <= OMEGA_SFX_LAST - 1) {"),
 "the_item_is_seven_in_a_simulation_and_three_otherwise": (W,
   "    item = simulation->simmode == OMEGA_SM_SIM ? OMEGA_SN_SOUND\n                                               : OMEGA_EV_SOUND;",
   "    item = simulation->simmode == OMEGA_SM_SIM ? OMEGA_EV_SOUND\n                                               : OMEGA_SN_SOUND;"),
 "only_the_simulation_screen_uses_the_other_item": (W,
   "    item = simulation->simmode == OMEGA_SM_SIM ? OMEGA_SN_SOUND\n                                               : OMEGA_EV_SOUND;",
   "    item = simulation->simmode == OMEGA_SM_TEST ? OMEGA_SN_SOUND\n                                                : OMEGA_EV_SOUND;"),
 "the_menu_asked_is_the_simulation_menus_check_attribute": (W,
   "    if (!simulation->menu_query(simulation->menu_query_context, OMEGA_RS_MENU,\n                                item, OMEGA_MA_CHECK)) {",
   "    if (!simulation->menu_query(simulation->menu_query_context, OMEGA_MA_CHECK,\n                                item, OMEGA_RS_MENU)) {"),
 # --- tnkmov's repaint arm (0x5EB8) ---------------------------------------
 "the_window_follows_only_the_followed_tank": (F,
   "    } else if (t == (int16_t)simulation->curtank) {\n        simulation->cur_row = (int8_t)row;\n        simulation->cur_col = (int8_t)col;",
   "    } else if (t != (int16_t)simulation->curtank + 1) {\n        simulation->cur_row = (int8_t)row;\n        simulation->cur_col = (int8_t)col;"),
 "the_satellite_view_takes_the_other_arm": (F,
   "    if (omega_optchk(simulation, OMEGA_OPT_SATVIEW)) {\n        /* mapcell(orow, ocol); mapcell(row, col) -- rendering, seams. */\n    } else if (t == (int16_t)simulation->curtank) {",
   "    if (omega_optchk(simulation, OMEGA_OPT_NUMBERS)) {\n        /* mapcell(orow, ocol); mapcell(row, col) -- rendering, seams. */\n    } else if (t == (int16_t)simulation->curtank) {"),
 "the_window_keeps_the_row_and_the_column_on_their_axes": (F,
   "        simulation->cur_row = (int8_t)row;\n        simulation->cur_col = (int8_t)col;",
   "        simulation->cur_row = (int8_t)col;\n        simulation->cur_col = (int8_t)row;"),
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
