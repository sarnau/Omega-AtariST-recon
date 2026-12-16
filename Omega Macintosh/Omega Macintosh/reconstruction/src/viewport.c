/*
 * The tactical viewport's geometry and sndfx()'s return contract.
 *
 * Each function below was disassembled in `../OMEGA_flat.bin' and compared
 * statement by statement with the `recon/omega' module named in its comment;
 * `include/omega_viewport.h' lists the addresses together and says how each
 * one was resolved.  Nothing here draws anything: the scaler, the display
 * size and the sound samples are named seams.
 */
#include "omega_viewport.h"
#include "omega_simulation.h"

/*
 * max() -- recon/omega/minmax.c, Macintosh 0x14DC2, entry 386.
 *
 *   0x14DD2  cmpw %d6,%d7      d7 is argument one, d6 argument two
 *   0x14DD4  blts              a < b takes the second
 *   0x14DD6  movew %d7,%d0     and otherwise -- a TIE INCLUDED -- the first
 *
 * The tie rule is INERT BY CONSTRUCTION: equal arguments have equal values,
 * so no caller in the game can tell this spelling from the ST's `a > b ? a :
 * b'.  It is written the Macintosh's way because the Macintosh is the binary
 * this directory follows, and it is named here rather than counted as a
 * checked rule.
 */
int16_t omega_max(int16_t a, int16_t b)
{
    return a < b ? b : a;
}

/*
 * optchk() -- recon/omega/optchk.c, 0x5060, statement for statement:
 *
 *   0x5064  movew %a5@(-23412),%d0    the option word
 *   0x5068  andw %fp@(8),%d0
 *   0x506C  cmpw %fp@(8),%d0          and back against the WHOLE mask
 *   0x5070  seq / negb / extw         so the answer is 1 or 0
 *
 * `== mask' and not a bare test: a caller naming two bits is refused unless
 * both are set.  Every call site in the image names one bit, so the rule is
 * unobservable from play and is reproduced because it is what the image does.
 */
int16_t omega_optchk(const struct OmegaSimulation *simulation, int16_t mask)
{
    return (int16_t)((simulation->optword & mask) == mask);
}

/*
 * optset() -- recon/omega/optset.c, 0x5098.  The flag is read as the BYTE at
 * fp@(11), the low half of the second pushed word, so it is a BYTE in the
 * source and any non-zero value sets.
 */
void omega_optset(struct OmegaSimulation *simulation, int16_t bits, int8_t on)
{
    if (on) {
        simulation->optword = (int16_t)(simulation->optword | bits);
    } else {
        simulation->optword = (int16_t)(simulation->optword & ~bits);
    }
}

/*
 * optinit() -- recon/omega/optinit.c, 0x5034.  The display options at battle
 * start, and the only writer of the option word this directory has:
 *
 *   0x5034  clrw %a5@(-23412)     a direct clear, NOT through the setter
 *   0x5038  optset(OPT_B5, 1)
 *   0x5046  optset(OPT_B6, 1)     and these two ARE through the setter
 *   0x5054  clrb %a5@(-19304)     curtank = 0, a direct clear as well
 *
 * OPT_NOGRAPH IS LEFT CLEAR, so the game's own battle start has animation ON;
 * a headless host is the original with the player's option turned on, not
 * with the option optinit() leaves.  Nothing in either image reads OPT_B5 or
 * OPT_B6.
 */
void omega_optinit(struct OmegaSimulation *simulation)
{
    simulation->optword = 0;
    omega_optset(simulation, OMEGA_OPT_B5, 1);
    omega_optset(simulation, OMEGA_OPT_B6, 1);
    simulation->curtank = 0;
}

/*
 * vwtop() -- recon/omega/vwtop.c, 0x51F6, entry 76.
 *
 *   0x51F6  moveb %a5@(-19306),%d0 / extw    currow, SIGNED
 *   0x51FC  movew #-3,%sp@-                  pushed FIRST, so argument two
 *   0x5200  subqw #4,%d0                     MAPVIEW / 2
 *   0x5202  movew %d0,%sp@-                  pushed LAST, so argument ONE
 *   0x5204  jsr %a5@(3122)                   max, entry 386
 *
 * There is no second compare: the window is NOT clamped at the far edge and
 * runs off the bottom of the map.
 */
int16_t omega_vwtop(const struct OmegaSimulation *simulation)
{
    return omega_max((int16_t)(simulation->cur_row - OMEGA_MAPVIEW / 2),
                     OMEGA_VIEW_LOW_CLAMP);
}

/*
 * vwleft() -- recon/omega/vwleft.c, 0x51E0, entry 100.  The same eight
 * instructions over curcol (A5 -19305) at 0x51E0..0x5204, and the same
 * missing far clamp: the window runs off the RIGHT of the map.
 */
int16_t omega_vwleft(const struct OmegaSimulation *simulation)
{
    return omega_max((int16_t)(simulation->cur_col - OMEGA_MAPVIEW / 2),
                     OMEGA_VIEW_LOW_CLAMP);
}

/*
 * inview() -- recon/omega/inview.c, 0x5134.
 *
 *   0x5138  trow = vwtop()   -> fp@(-2)       called ONCE
 *   0x5140  lcol = vwleft()  -> fp@(-4)       called ONCE
 *   0x5148  row >= trow                       blts to false
 *   0x5152  trow + 9 <= row                   bles to false
 *   0x5160  col >= lcol
 *   0x516A  lcol + 9 > col                    bgts to true
 *
 * The two origins are cached in the frame and the `+ MAPVIEW' halves reload
 * the local rather than calling again -- so a window that moved between the
 * four tests could not make this routine disagree with itself.  The row is
 * argument one.
 */
int16_t omega_inview(const struct OmegaSimulation *simulation, int16_t row,
                     int16_t col)
{
    int16_t trow;
    int16_t lcol;

    trow = omega_vwtop(simulation);
    lcol = omega_vwleft(simulation);
    return (int16_t)(row >= trow && row < trow + OMEGA_MAPVIEW &&
                     col >= lcol && col < lcol + OMEGA_MAPVIEW);
}

/*
 * fldvis() -- recon/omega/fldvis.c, 0x542E.
 *
 *   0x5432  optchk(OPT_NOGRAPH)
 *   0x543C  tstw %d0 / bnes       set: answer 0 WITHOUT asking inview
 *   0x5440  inview(y, x)          clear: inview decides
 *
 * With OPT_NOGRAPH set this answers 0 for every square on the board, which is
 * why the whole of the original's repaint traffic -- both movers' animation,
 * explode()'s five frames, the blast glyph at the end of tnkfire() -- stops
 * dead when the player turns animation off, and why a headless reconstruction
 * that does none of it is the original rather than a reduction of it.
 */
int16_t omega_fldvis(const struct OmegaSimulation *simulation, int16_t y,
                     int16_t x)
{
    return (int16_t)(!omega_optchk(simulation, OMEGA_OPT_NOGRAPH) &&
                     omega_inview(simulation, y, x));
}

/*
 * fldxy() -- recon/omega/fldxy.c, 0x5250.
 *
 *   0x5254  vwleft()
 *   0x5258  d1 = x - vwleft()                 the COLUMN statement first
 *   0x525E  aslw #3,%d1                       * 8
 *   0x5260  addiw #8008,%d1  -> *px
 *   0x526A  vwtop()
 *   0x526E  d1 = y - vwtop()
 *   0x5274  addqw #1,%d1                      AND THE ROW GETS A +1
 *   0x5276  aslw #3,%d1
 *   0x5278  addiw #8013,%d1  -> *py
 *
 * So the y is the square's LOWER edge and the x its LEFT edge.  Nothing here
 * corrects that: the callers are what put the 4s back, and tnkfire() puts
 * them back the other way round for the glyph it finishes with.
 */
void omega_fldxy(const struct OmegaSimulation *simulation, int16_t y,
                 int16_t x, int16_t *py, int16_t *px)
{
    *px = (int16_t)(OMEGA_VIEW_LEFT +
                    (x - omega_vwleft(simulation)) * OMEGA_VIEW_CELL);
    *py = (int16_t)(OMEGA_VIEW_TOP +
                    (y - omega_vwtop(simulation) + 1) * OMEGA_VIEW_CELL);
}

/*
 * fldin() -- recon/omega/fldin.c, 0x5636.  The four constants are inline and
 * the function calls nothing and reads nothing:
 *
 *   0x563A  sy >= 8013      blts to false
 *   0x5642  sy <  8085      bges to false
 *   0x564A  sx >= 8008
 *   0x5652  sx <  8080      blts to true
 *
 * Both upper bounds are EXCLUSIVE, so a point exactly on the pane's bottom or
 * right edge is out.
 */
int16_t omega_fldin(int16_t sy, int16_t sx)
{
    return (int16_t)(sy >= OMEGA_VIEW_TOP && sy < OMEGA_VIEW_BOTTOM &&
                     sx >= OMEGA_VIEW_LEFT && sx < OMEGA_VIEW_RIGHT);
}

/*
 * setclip() -- recon/omega/setclip.c, 0xA930, entry 285.  See the header for
 * the instruction-by-instruction reading.  The three routines it calls are
 * the SCALER and the DISPLAY SIZE and are seams; what is here is the clamping
 * and the degenerate rule.
 *
 * Note the asymmetry, which is the original's: the near corner is clamped
 * only from below and the far corner only from above, so a rectangle that
 * lies wholly off the top of the screen comes out of the four clamps with a
 * negative bottom still in it -- and it is the `>=' test, not a clamp, that
 * turns such a rectangle into four zeroes.
 *
 * THE TWO MISSING CLAMPS ARE INERT BY CONSTRUCTION and are named here rather
 * than counted as rules.  Adding `if (top > scrhigh()) top = scrhigh()' and
 * its left twin, or `if (bottom < 0) bottom = 0' and its right twin, changes
 * no answer: any rectangle that would reach either of them fails the
 * degenerate test afterwards and is emptied either way.  Both were tried
 * against the whole suite and both still pass.  They are left out because
 * the image leaves them out.
 */
void omega_setclip(const OmegaScreenSeams *screen, OmegaClipRect *clip,
                   int16_t y1, int16_t x1, int16_t y2, int16_t x2)
{
    if (screen == NULL || screen->scalexy == NULL || screen->scrhigh == NULL ||
        screen->scrwide == NULL) {
        /* HOST ADAPTATION: nothing to scale with, so nothing is stored.  The
           original always has all three. */
        return;
    }
    screen->scalexy(screen->context, y1, x1, &clip->top, &clip->left);
    screen->scalexy(screen->context, y2, x2, &clip->bottom, &clip->right);
    if (clip->top < 0) {
        clip->top = 0;
    }
    if (clip->left < 0) {
        clip->left = 0;
    }
    if (clip->bottom > screen->scrhigh(screen->context)) {
        clip->bottom = screen->scrhigh(screen->context);
    }
    if (clip->right > screen->scrwide(screen->context)) {
        clip->right = screen->scrwide(screen->context);
    }
    if (clip->top >= clip->bottom || clip->left >= clip->right) {
        clip->top = clip->left = clip->bottom = clip->right = 0;
    }
}

/*
 * sndfx() -- recon/omega/sndfx.c, 0x4EA4, entry 80.  See the header for the
 * nine arms and their sample parameters, all nine read out of the dense
 * switch's own displacement table.
 *
 * WHAT WAS SETTLED ABOUT THE ANSWER, because it is a real question and not an
 * assumption.  Six callers in either image, and five of them DISCARD what
 * comes back -- `addql #2,%sp' and no test: tnkfire's beam and projectile
 * sounds (0x5930, 0x59EC), tnkrot's turret notch (0x5B90), tnkturn's hull
 * notch (0x5C58) and simsfx (0x2CBC2, the simulation layer's own gate,
 * `if (curtank == simcur && !dspmode()) sndfx(fx)').  Exactly ONE reads it:
 *
 *   0x5A9C  movew #4,%sp@-          SFX_BLAST
 *   0x5AA0  jsr %pc@(0x4ea4)
 *   0x5AA6  tstb %d0                read as a BYTE, which is the (BYTE) -1
 *   0x5AA8  bnes 0x5AB4
 *   0x5AAA  pea 0x20 / delay(32L)   the delay STANDS IN for the sound
 *
 * and that caller is INSIDE tnkfire, inside `if (fldvis(row, col))' (0x5A70).
 * SO THE ANSWER IS NOT OBSERVABLE IN A HEADLESS HOST, twice over: tnkfire
 * returns at its own `optchk(OPT_NOGRAPH)' (0x57D0) before it reaches
 * anything, and even if it did not, fldvis() answers 0 for every square while
 * that option is set.  The contract is reconstructed here because it is the
 * routine's whole content and because a host that draws will need it; the
 * delay it feeds is a seam, and no rule in this directory turns on the
 * answer.  That is stated rather than hidden: it is a SEAM, not a rule.
 */
int8_t omega_sndfx(struct OmegaSimulation *simulation, int16_t n)
{
    int16_t item;

    if (simulation->menu_query == NULL) {
        /* HOST ADAPTATION: no menu to ask, so sound is off. */
        return 0;
    }
    /* `simmode == SM_SIM' -- a compare straight on the global (0x4EA8). */
    item = simulation->simmode == OMEGA_SM_SIM ? OMEGA_SN_SOUND
                                               : OMEGA_EV_SOUND;
    if (!simulation->menu_query(simulation->menu_query_context, OMEGA_RS_MENU,
                                item, OMEGA_MA_CHECK)) {
        return 0;
    }
    if (n >= OMEGA_SFX_FIRST && n <= OMEGA_SFX_LAST) {
        if (simulation->sound_fx != NULL) {
            simulation->sound_fx(simulation->sound_fx_context, n);
        }
    } else {
        /* The default arm: Error("no sound effect %d", n), a seam -- and it
           falls into the same `moveq #-1' as the nine that played. */
    }
    return (int8_t)-1;
}
