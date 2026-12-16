#include "omega_simulation.h"

#include <stdio.h>
#include <string.h>

void omega_simulation_init(OmegaSimulation *simulation)
{
    memset(simulation, 0, sizeof(*simulation));
    /*
     * The loop at 0x2D094: `for (i = 0; i < 15; i++) posrow[i] = POS_NONE'.
     * It has to run here because the memset above would otherwise leave every
     * saved start row at 0, which is BELOW MAPSIZE and so reads as "this tank
     * has a fixed square, at row 0" -- the wall border, where fldset() would
     * put the whole roster.  In the original the screen dispatcher calls this
     * loop immediately before batlset for the same reason.
     */
    omega_simulation_clear_positions(simulation);
    /* batlset.c's tail clears the status record (0x2D30E..0x2D336, with
       simstat.stalltm = 0 at 0x2D326); the memset above is that. */
    /* It also zeroes the scoreboard -- tkranks[], numbatl, batlcur -- which
       batlset.c does NOT: those are CUMULATIVE across the battles of a
       series.  In the original it is savesim() (recon/omega/savesim.c,
       Macintosh 0x80C8) that clears the first two, just before it writes a
       fresh `.SIM', with `memset(simcpu.tkranks, sizeof(simcpu.tkranks), 0)'
       -- Origin's (p, n, c) memset, the same reversed signature as its
       memchr -- and NOTHING ELSE IN THE GAME clears either: tkranks[] has
       exactly three references in OMEGA_flat.bin and numbatl three writers'
       worth of sites, counted in omega_savesim()'s comment.  omega_savesim()
       is in as of the series revision; only the file write is a seam. */
    /* rndinit() seeds rseed from XBIOS Random(); a fixed start keeps the
       reconstruction reproducible.  A zero seed would stick at 1 for one
       call and is not what the original ever holds. */
    simulation->rseed = 1;
}

/*
 * rand() -- recon/omega/rand.c, Macintosh 0x2EAAC, statement for statement:
 * the n <= 1 shortcut, lim = (0x3fffffff + n) / n, the seed step by 27941
 * (0x6D25 at 0x2EADC) and the masked quotient.
 */
int16_t omega_rand(int32_t *seed, int16_t n)
{
    int32_t lim;

    if (n <= 1) {
        return 0;
    }
    lim = (int32_t)((0x3fffffffL + n) / n);
    *seed = (int32_t)((uint32_t)*seed * 27941u + 1u);
    return (int16_t)((*seed & 0x3fffffffL) / lim);
}

/*
 * The simulation layer's rand(), with the test override in front of it.  It
 * is not static because the random placer (omega_fldrnd, src/field.c) is in
 * CODE 2 while rand() itself is in the library segment: the original reaches
 * it through the A5 jump table (`jsr %a5@(1522)' at 0x6086 and 0x6096, entry
 * 186 = 0x2EAAC), which is the same single generator over the same seed.
 */
int16_t omega_simulation_rand(OmegaSimulation *simulation, int16_t n)
{
    if (simulation->random_bounded != NULL) {
        if (n <= 1) {
            return 0;
        }
        return (int16_t)simulation->random_bounded(simulation->random_context,
                                                   (uint16_t)(n - 1));
    }
    return omega_rand(&simulation->rseed, n);
}

void omega_simulation_set_seed(OmegaSimulation *simulation, int32_t seed)
{
    simulation->rseed = seed;
}

void omega_simulation_set_random_source(OmegaSimulation *simulation,
                                        OmegaCclRandomBounded random_bounded,
                                        void *context)
{
    simulation->random_bounded = random_bounded;
    simulation->random_context = context;
}

void omega_simulation_set_start_square(OmegaSimulation *simulation,
                                       unsigned which, uint8_t y, uint8_t x)
{
    if (which >= OMEGA_START_SQUARES) {
        return;
    }
    simulation->start_y[which] = y;
    simulation->start_x[which] = x;
}

/*
 * INVGet / INVSet -- recon/omega/invget.c, Macintosh 0x83AC and 0x8410.  The
 * bounds test is `t < 0 || t >= simcpu.numtank || r < 0 || r >= 98'; the
 * original reports it and carries on, which is not reproducible on a host.
 */
static bool register_in_range(const OmegaSimulation *simulation, int16_t t,
                              int16_t r)
{
    return t >= 0 && (size_t)t < simulation->tank_count && r >= 0 &&
           r < OMEGA_CCL_REGISTER_COUNT;
}

int16_t omega_invget(const OmegaSimulation *simulation, int16_t t, int16_t r)
{
    const OmegaCclVm *vm;
    uint8_t value;

    if (!register_in_range(simulation, t, r)) {
        return 0;
    }
    vm = &simulation->tanks[t].vm;
    value = r < OMEGA_CCL_REGISTER_USER
                ? vm->system_variables[r]
                : vm->user_variables[r - OMEGA_CCL_REGISTER_USER];
    /* tr_reg[] is a signed BYTE and INVGet sign-extends it. */
    return (int16_t)(int8_t)value;
}

void omega_invset(OmegaSimulation *simulation, int16_t t, int16_t r,
                  int16_t v)
{
    OmegaCclVm *vm;
    uint8_t *slot;

    if (!register_in_range(simulation, t, r)) {
        return;
    }
    vm = &simulation->tanks[t].vm;
    slot = r < OMEGA_CCL_REGISTER_USER
               ? &vm->system_variables[r]
               : &vm->user_variables[r - OMEGA_CCL_REGISTER_USER];
    if (v > OMEGA_CCL_DAMAGE_MAX) {
        v = OMEGA_CCL_DAMAGE_MAX;
    }
    if (v < 0) {
        v = 0;
    }
    *slot = (uint8_t)v;
}

/*
 * tnkhurt() -- recon/omega/usefuel.c, Macintosh 0x2A4B8, line for line:
 *
 *   0x2A4C4  tnkptr[] at A5 -1814, tank * 4, then tr_part[0] at +9
 *   0x2A4D2  clsred[] at A5 -584, loaded as moveb %a0@(-1),%d1 -- the -1
 *   0x2A4E0  asrw %d1,%d0            amt >>= clsred[class - 1]
 *   0x2A4EA  rand(amt), then addqw #1
 *   0x2A4FE  INVGet(tank, reg), added in
 *   0x2A50E  min(DMG_MAX, ...) -- 100 pushed second, so it is the left arg
 *   0x2A524  INVSet(tank, reg, amt)
 *   0x2A52A  amt >= 100, and reg is 17 or 25, and register 61 still clear
 *   0x2A560  INVSet(tank, 61, 1)
 */
void omega_tnkhurt(OmegaSimulation *simulation, int16_t tank, int16_t reg,
                   int16_t amt)
{
    uint8_t chassis = 0;

    if (tank >= 0 && (size_t)tank < simulation->tank_count) {
        chassis = simulation->tanks[tank].vm.parts[OMEGA_CCL_PART_CLASS];
    }
    amt = (int16_t)(amt >> omega_ccl_class_damage_shift(chassis));
    amt = (int16_t)(omega_simulation_rand(simulation, amt) + 1);
    amt = (int16_t)(amt + omega_invget(simulation, tank, reg));
    /*
     * min(DMG_MAX, ...).  It is kept because the source has it, but it is
     * the one line here with no test: INVSet clamps to 0..100 as well, and
     * the `amt >= DMG_MAX' test below is true either way, so removing it
     * changes nothing observable.  That is true of the original too -- the
     * two clamps are redundant in the ST C and in the Macintosh image.
     */
    if (amt > OMEGA_CCL_DAMAGE_MAX) {
        amt = OMEGA_CCL_DAMAGE_MAX;
    }
    omega_invset(simulation, tank, reg, amt);
    if (amt >= OMEGA_CCL_DAMAGE_MAX &&
        (reg == OMEGA_CCL_SYS_INTERNAL_DAMAGE ||
         reg == OMEGA_CCL_SYS_ARMOR_DAMAGE) &&
        !omega_invget(simulation, tank, OMEGA_CCL_SYS_IS_DEAD)) {
        omega_invset(simulation, tank, OMEGA_CCL_SYS_IS_DEAD,
                     OMEGA_CCL_DEAD_HIT);
    }
}

/*
 * hittnk() -- recon/omega/usefuel.c, Macintosh 0x2A56A, line for line:
 *
 *   0x2A576  tank = tnkhere(row, col) -- jsr %pc@(0x2A976); row is fp@(8),
 *            which the fldmap index at 0x2A58C (`asll #6') confirms
 *   0x2A584  tstw / bges past the whole Error() arm
 *   0x2A5A6  Error("Tank not found at %d %d %x", row, col, fldmap[row][col])
 *            -- pea 0x3320 / jsr %a5@(1498), jump-table entry 183 (0x2ECA0)
 *   0x2A5BC  tnkhere(row, col) again, into the same frame slot
 *   0x2A5CA  wpn = curtnk->tr_part[PART_WEAPON] - 1 (A5 -780, offset 12)
 *   0x2A5DE  dmg = hitdmg[i][wpn] (A5 -574, the row scaled by `asll #3')
 *   0x2A5F8  INVGet(tank, R_SHIELDUP) -- jsr %a5@(1082), entry 131
 *   0x2A60A  dmg >>= shldsft[wpn] (A5 -592), `asrw %d1,%d0'
 *   0x2A61E  tnkhurt(tank, hitreg[i], dmg) (A5 -534) -- jsr %pc@(0x2A4B8)
 *   0x2A63E  cmpiw #5: the loop test is at the bottom
 */
void omega_hittnk(OmegaSimulation *simulation, OmegaSimTank *curtnk,
                  int16_t row, int16_t col)
{
    int16_t tank;
    int16_t i;
    int16_t wpn;
    int16_t dmg;

    tank = omega_tnkhere(simulation, row, col);
    if (tank < 0) {
        /*
         * Error() is a host seam.  The SECOND lookup is not: the original
         * really does ask the same question again, and really does get the
         * same answer, because nothing between the two calls can change the
         * roster.  Reproduced so that the -1 reaches tnkhurt() exactly as it
         * does in the image -- where INVGet answers 0 and INVSet drops the
         * write, and the only trace left is five rolls of rand().
         */
        tank = omega_tnkhere(simulation, row, col);
    }
    wpn = (int16_t)(curtnk->vm.parts[OMEGA_CCL_PART_WEAPON] - 1);
    for (i = 0; i < OMEGA_CCL_HIT_ROWS; i++) {
        dmg = (int16_t)omega_ccl_hit_damage((unsigned)i, wpn);
        /*
         * INERT, and said so: the shield is asked INSIDE the loop, once per
         * row, because the image asks it there (0x2A5F8 is inside the body
         * the `blts' at 0x2A644 closes).  Hoisting it out would be
         * indistinguishable -- tnkhurt() writes only the five registers
         * hitreg[] names, and register 60 is not one of them, so nothing in
         * the loop can change the answer.  No test can catch the difference.
         */
        if (omega_invget(simulation, tank, OMEGA_CCL_SYS_SHIELD_UP)) {
            dmg = (int16_t)(dmg >> omega_ccl_shield_shift(wpn));
        }
        omega_tnkhurt(simulation, tank,
                      (int16_t)omega_ccl_hit_register((unsigned)i), dmg);
    }
}

/*
 * hitfld() -- recon/omega/usefuel.c, Macintosh 0x2A64A, line for line:
 *
 *   0x2A64E  t = fldmap[row][col] (A5 -23402), read `moveb / extw' and
 *            UNMASKED -- hitfld()'s only caller has already established that
 *            FM_TANK is clear, so the byte is a bare terrain code
 *   0x2A670  cmpib #6,terrtyp[t] / beqw -- TT_WALL, and it is `==', not `>='
 *   0x2A680  cmpib #2,terrtyp[t] / beqw -- TT_WATER, the same shape
 *   0x2A688  the switch on t, through jsr %a5@(42), jump-table entry 1 --
 *            the SPARSE helper, whose table at 0x2A690 is a count of three, a
 *            default displacement, three (displacement, value) pairs and
 *            nothing else.  Each displacement is relative to its own word:
 *            0x2A692 + 0x0E = 0x2A6A0 for 83, 0x2A696 + 0x34 = 0x2A6CA for
 *            90, 0x2A69A + 0x30 = 0x2A6CA for 91 and 0x2A69E + 0x34 =
 *            0x2A6D2 for the default.  So 90 and 91 really do share an arm.
 *   0x2A6A0  simcpu.strty[0] == row (A5 -2013) and strtx[0] == col (-2011)
 *   0x2A6B8  tmlive[TEAM_1] = 0 (A5 -842) or tmlive[TEAM_2] = 0 (A5 -840)
 *   0x2A6E4  fldset(row, col, sq) -- jsr %a5@(666), jump-table entry 79
 *
 * The three tiles: 84 is the ruined headquarters, 52 is water (terrtyp[52] is
 * TT_WATER), and 79 is the crater.  Codes 90 and 91 are the two tiles that
 * leave water when they are destroyed, which is what a bridge or a dock does;
 * they are left as bare numbers here because the ST source leaves them bare
 * and nothing in either binary names them.
 *
 * WHICH SIDE LOSES.  The comparison is against start square 0 only, so a
 * headquarters that is not on it wipes TEAM_2 whatever it is -- including a
 * code-83 square that is neither side's base.  That is the original's logic
 * and is reproduced; simover() is what acts on the two words.
 */
void omega_hitfld(OmegaSimulation *simulation, int16_t row, int16_t col)
{
    int16_t t;
    int16_t sq;

    /*
     * INERT, and said so: the cell byte is read sign-extended and UNMASKED,
     * as the image reads it (0x2A660, `moveb / extw' with no `andi').  No
     * test can catch either choice, because hitfld()'s only caller has
     * already established that FM_TANK is clear -- a square with a tank on it
     * goes to hittnk() instead -- so the byte is always a bare 0..95 code and
     * masking it or reading it unsigned gives the same number.
     */
    t = (int16_t)(int8_t)simulation->field.cell[row][col];
    if (omega_terrtyp((uint8_t)t) == OMEGA_TT_WALL) {
        return;
    }
    if (omega_terrtyp((uint8_t)t) == OMEGA_TT_WATER) {
        return;
    }
    switch (t) {
    case OMEGA_TR_HQ:
        if ((int16_t)simulation->start_y[0] == row &&
            (int16_t)simulation->start_x[0] == col) {
            simulation->team_live[OMEGA_SIM_TEAM_1] = 0;
        } else {
            simulation->team_live[OMEGA_SIM_TEAM_2] = 0;
        }
        sq = OMEGA_TR_HQRUIN;
        break;
    case 90:
    case 91:
        sq = 52;
        break;
    default:
        sq = OMEGA_TR_CRATER;
        break;
    }
    omega_fldset(simulation, row, col, (int8_t)sq);
}

/*
 * recon/omega/usefuel.c, the three lines simkill() also uses: the tank comes
 * out of its side's count in tmlive[], its number goes on the end of
 * killist[] at slot numtank - numlive, and numlive drops.  R_ISDEAD is NOT
 * set, so the tank is still on the map and still runs its program.  On the
 * Macintosh this is 0x2A466..0x2A49A, inside usefuel at 0x2A3C6.
 */
static void book_out_of_battle(OmegaSimTank *tank)
{
    OmegaSimulation *simulation = tank->simulation;
    size_t slot;

    if (simulation == NULL || simulation->live_count == 0) {
        return;
    }
    if (tank->team < OMEGA_SIM_TEAM_COUNT &&
        simulation->team_live[tank->team] > 0) {
        --simulation->team_live[tank->team];
    }
    slot = simulation->tank_count - simulation->live_count;
    if (slot < OMEGA_SIMULATION_MAX_TANKS) {
        simulation->killist[slot] = tank->index;
    }
    --simulation->live_count;
    tank->booked_out = true;
}

/* The ran-dry sink's signature over the same three lines (usefuel, 0x2A466). */
static void ran_dry_books_out(void *context)
{
    book_out_of_battle(context);
}

/*
 * The VM's random source over the simulation's single rand() -- the two GET
 * RANDOM statements and tnkhurt() draw from one stream in the original, and
 * this is what keeps them on one here.  The seam's contract is 0..inclusive
 * max, so rand()'s own argument is one more than it is handed; the n <= 1
 * shortcut is applied by both callers before it is reached.
 */
static uint8_t tank_random(void *context, uint16_t inclusive_max)
{
    OmegaSimTank *tank = context;

    return (uint8_t)omega_simulation_rand(tank->simulation,
                                    (int16_t)(inclusive_max + 1u));
}

/*
 * simkill() -- recon/omega/simkill.c, Macintosh 0x2C9B0, line for line:
 *
 *   0x2C9B0  simcur = 0 (A5 -782), the simulator's own current-tank global
 *   0x2C9B8  curtnk = tnkptr[simcur] (A5 -1814, simcur * 4; A5 -780)
 *   0x2C9CE  tstb %a0@(131) / bles -- tr_reg[R_ISDEAD] > DEAD_NO, SIGNED, so
 *            DEAD_HIT (1) qualifies and DEAD_GONE (-1) does not
 *   0x2C9D8  moveq #-1 / moveb %d0,%a0@(131) -- tr_reg[R_ISDEAD] = DEAD_GONE,
 *            a DIRECT store: INVSet clamps to 0..100 and would write 0
 *   0x2C9DE  explode(simcur, (BYTE) -1) through jsr %a5@(690), jump-table
 *            entry (690 - 34) / 8 = 82, which is 0x5F34 in CODE 2
 *   0x2C9F0  tstb %a0@(88) -- tr_reg[R_FUELLEVEL]: only an operational tank
 *            is booked out, so a tank that had already run dry (usefuel's
 *            path, which left the register at 0) is NOT booked out twice
 *   0x2C9F6  tmlive[tkteams[simcur] & 15]-- (A5 -2037, A5 -844)
 *   0x2CA16  killist[numtank - numlive] = simcur (A5 -2176, -838, -798)
 *   0x2CA2A  numlive--
 *
 * The three booking lines are the same three usefuel() uses at
 * 0x2A466..0x2A49A, which is why they are one function here.
 *
 * WHEN it runs is the point of it: the scheduler calls it once, at 0x2D4E4,
 * after the whole roster has had its pass and before the pass flag flips --
 * not inside tnkhurt(), and not inside the SELF DESTRUCT opcode.  So a tank
 * that is doomed part way through a pass finishes that pass: the scheduler's
 * own non-zero test stops it running again, while tnkat()/tnkhere()'s signed
 * test still has it blocking its square and taking hits until the sweep.
 */
void omega_simkill(OmegaSimulation *simulation)
{
    int16_t simcur;

    for (simcur = 0; simcur < (int16_t)simulation->tank_count; simcur++) {
        OmegaSimTank *curtnk = &simulation->tanks[simcur];

        if ((int8_t)curtnk->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] >
            OMEGA_CCL_DEAD_NO) {
            curtnk->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] =
                (uint8_t)OMEGA_CCL_DEAD_GONE;
            omega_explode(simulation, simcur, (int8_t)-1);
            if (curtnk->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL]) {
                book_out_of_battle(curtnk);
            }
        }
    }
}

/*
 * simover() -- recon/omega/simctl.c, Macintosh 0x2D540.  A leaf with no stack
 * frame reading five words of simstat and nothing else:
 *
 *   0x2D540  cmpiw #1,%a5@(-838)  / bles yes   numlive <= 1
 *   0x2D548  cmpiw #5120,%a5@(-846) / bges yes stalltm >= STALL_MAX
 *   0x2D550  tstw %a5@(-844) / bgts no         tmlive[TEAM_NONE] > 0
 *   0x2D556  tstw %a5@(-842) / bles yes        tmlive[TEAM_1] <= 0
 *   0x2D55C  tstw %a5@(-840) / bles yes        tmlive[TEAM_2] <= 0
 *
 * The three tmlive[] words are read separately and in that order, which is
 * what identified the record; -846 is simstat + 0, the stall counter.
 *
 * The original's three `<= 0' are written `== 0' here because this
 * reconstruction's counts are unsigned and stop at zero, where the
 * original's WORDs could in principle go negative; the answer is the same.
 */
bool omega_simover(const OmegaSimulation *simulation)
{
    return simulation->live_count <= 1 ||
           simulation->stall_time >= OMEGA_STALL_MAX ||
           (simulation->team_live[OMEGA_SIM_TEAM_NONE] == 0 &&
            (simulation->team_live[OMEGA_SIM_TEAM_1] == 0 ||
             simulation->team_live[OMEGA_SIM_TEAM_2] == 0));
}

/*
 * memchr() -- recon/omega/mem.c, Macintosh 0x15036, jump-table entry 369
 * (`jsr %a5@(2986)' at 0x2D612; (2986 - 34) / 8 = 369, and
 * ../omega_symbols.txt numbers entry 369 at 0x15036).
 *
 * THIS IS NOT THE STANDARD memchr.  Origin's own library takes
 * (pointer, LENGTH, value) -- not (pointer, value, length) -- and answers an
 * INDEX rather than a pointer, or the length itself when the value is absent.
 * See the header for the instruction-by-instruction reading; the shape of it
 * is:
 *
 *   0x1504A  moveq #0,%d5                    i = 0
 *   0x15050  cmpw %d6,%d5 / bges out         while (i < n)      -- SIGNED
 *   0x15054  lea %a4@,%a0 / addql #1,%a4 /
 *            cmpb %a0@,%d7 / bnes 0x1504E         && c != *s++, then i++
 *   0x1505C  movew %d5,%d0                   return i
 *
 * It has twelve call sites in the Macintosh image (`jsr %a5@(2986)` at
 * 0x02000, 0x023D0, 0x03740, 0x17BB2, 0x1D142, 0x1D808, 0x26B80, 0x281B2,
 * 0x2D612, 0x2E1D8, 0x2E7E6 and 0x2E830); 0x2D612 is endbatl()'s and the
 * only one reconstructed here.
 *
 * so n <= 0 answers 0 without reading the pointer at all, which is exactly
 * the case endbatl() meets on a battle nobody died in.
 */
int16_t omega_memchr(const uint8_t *s, int16_t n, int16_t c)
{
    int16_t i = 0;

    /*
     * The value is the low BYTE of the WORD parameter (0x15046,
     * `moveb %fp@(15),%d7'), and the comparison is `cmpb'.
     *
     * INERT BY CONSTRUCTION, and no test catches it: the only caller here is
     * endbatl(), whose value is a tank number in 0..14 and whose array holds
     * tank numbers, so the truncation can never bite.  Writing
     * `c != (int16_t)*s++' passes the whole suite.  It is kept because the
     * routine is shared with strsearch.c, which is not reconstructed, and
     * because it is what the image does.
     */
    while (i < n && (uint8_t)c != *s++) {
        ++i;
    }
    return i;
}

/*
 * endbatl() -- recon/omega/endbatl.c, Macintosh 0x2D56A..0x2D678, 272 bytes
 * and one `linkw %fp,#-4' frame (i at fp@(-2), n at fp@(-4)).  It is the
 * routine immediately after simover() and immediately before simval()
 * (0x2D67A) in both images, which is the file order endbatl.c records.
 *
 * Disassembled line for line:
 *
 *   0x2D56E  cmpiw #5120,%a5@(-846) / bgew 0x2D5F6 -- the stalemate guard,
 *            the SAME word and the SAME literal simover() tests at 0x2D548,
 *            so the test that ends the battle and the test that refuses to
 *            pay for it are one number
 *   0x2D578  clrw %fp@(-2), then the test at 0x2D5EA:
 *            moveb %a5@(-2176),%d0 / extw / cmpw %fp@(-2),%d0 / bgts
 *            -- i < simcpu.numtank, numtank being a BYTE sign-extended
 *   0x2D580  INVGet(i, 61) through jsr %a5@(1082) = entry 131 = 0x83AC,
 *            tstw / bnes -- skip any tank whose R_ISDEAD is set.  INVGet
 *            sign-extends, so DEAD_GONE (-1) is non-zero here as well
 *   0x2D592  INVGet(i, 18) / tstw / beqs -- and any tank with no fuel
 *   0x2D5A4  lea %a5@(-2037),%a0 / addaw i / moveb / andiw #15 --
 *            TEAMOF(i), the low nibble of simcpu.tkteams[i]
 *   0x2D5BA  addl %d0,%d0 / lea %a5@(-844),%a0 / addal / tstw / beqs --
 *            simstat.tmlive[TEAMOF(i)], a WORD index into the three-word
 *            array: a tank whose whole side is gone is not paid either
 *   0x2D5C6  INVSet(i, 40, INVGet(i, 40) + 1) -- jsr %a5@(1058) = entry
 *            128 = 0x8410.  THROUGH INVSet, so the 0..100 clamp applies
 *   0x2D5F6  clrw %fp@(-2) and the second loop, same bound
 *   0x2D5FE  d0 = numtank - simstat.numlive (A5 -838) -- the length of the
 *            kill roll
 *   0x2D608  memchr(killist, that length, i) -- pea %a5@(-798) is pushed
 *            LAST and so is parameter one, the length second and i third;
 *            jsr %a5@(2986) = entry 369 = 0x15036
 *   0x2D61C  the length recomputed, cmpw %fp@(-4) / bgts -- `n >= length'
 *            means memchr ran off the end, so the tank never died
 *   0x2D62C  clrw %fp@(-4)            ... and finished FIRST, place 0
 *   0x2D632  d0 = numtank - n - 1, then min(6, d0) -- jsr %a5@(2930) =
 *            entry 362 = 0x14DA0, with #6 pushed last and so the left
 *            argument.  The cap is 6 because tkranks[] has seven columns
 *   0x2D64E  mulsw #7,%d0 / lea %a5@(-2009),%a0 / addal / addaw n /
 *            addqb #1,%a0@ -- simcpu.tkranks[i][n]++, a BYTE
 *   0x2D672  addqb #1,%a5@(-2174) -- simcpu.numbatl++, also a BYTE
 *
 * The four A5 offsets of simcpu are what confirm commons.h's record: with
 * numtank at -2176, tkteams (+139) is -2037, tkranks (+167) is -2009 and
 * numbatl (+2) is -2174, and all four appear here.  killist[] at -798 is
 * simstat + 48, immediately past the status record, which is a Macintosh
 * layout accident -- on the ST the two are 0x36eee and 0x392aa -- and is
 * corroboration of the record's 48-byte size rather than a rule.
 *
 * WHAT IS NOT HERE.  The original does not reset anything: stalltm,
 * numlive, tmlive[] and killist[] are all left exactly as the battle left
 * them, because rstbatl() is what clears them for the next one and
 * rstbatl() is a seam.  So calling this twice scores the same battle twice,
 * as it would in the original.
 */
void omega_endbatl(OmegaSimulation *simulation)
{
    int16_t numtank = (int16_t)simulation->tank_count;
    int16_t i;
    int16_t n;

    if (simulation->stall_time < OMEGA_STALL_MAX) {
        for (i = 0; i < numtank; i++) {
            /*
             * TEAMOF(i) is `tkteams[i] & 15', so the original can index
             * tmlive[] with 0..15 where only three words exist; the host's
             * team is held to 0..2 by omega_simulation_set_tank_team, which
             * is the same range batlset.c writes.  Nothing is clamped here.
             */
            uint8_t team = simulation->tanks[i].team;

            if (!omega_invget(simulation, i, OMEGA_CCL_SYS_IS_DEAD) &&
                omega_invget(simulation, i, OMEGA_CCL_SYS_FUEL_LEVEL) &&
                simulation->team_live[team]) {
                omega_invset(simulation, i, OMEGA_CCL_SYS_WINS,
                             (int16_t)(omega_invget(simulation, i,
                                                    OMEGA_CCL_SYS_WINS) +
                                       1));
            }
        }
    }
    for (i = 0; i < numtank; i++) {
        int16_t dead = (int16_t)(numtank - (int16_t)simulation->live_count);

        n = omega_memchr(simulation->killist, dead, i);
        if (n >= dead) {
            n = 0;
        } else {
            /*
             * min(6, numtank - n - 1) -- the library's WORD routine,
             * jump-table entry 362 (0x14DA0), reached as `jsr %a5@(2930)'
             * with #6 pushed LAST and so the left argument.  The tank that
             * died j-th finished numtank - j - 1, so the FIRST to die comes
             * LAST; the cap is 6 because tkranks[] has seven columns, the
             * seven prnsim.c prints, so everybody past seventh is counted in
             * the seventh.
             */
            n = (int16_t)(numtank - n - 1);
            if (n > (int16_t)(OMEGA_SIM_PLACES - 1)) {
                n = (int16_t)(OMEGA_SIM_PLACES - 1);
            }
        }
        /*
         * No bound check, and none is needed: min() caps n at 6, and the
         * other end cannot go negative because memchr answered an index
         * below `dead', which makes numtank - n - 1 at least numlive.  The
         * original checks nothing either.
         */
        ++simulation->tkranks[i][n];
    }
    ++simulation->numbatl;
}

/*
 * simstat.posrow[] -- the loop at 0x2D094, fifteen `moveb #127' into A5 -830
 * and the columns left alone.  A function of its own in the image, whose one
 * job is to say "nobody has a fixed start square" before batlset runs.
 */
void omega_simulation_clear_positions(OmegaSimulation *simulation)
{
    int i;

    for (i = 0; i < OMEGA_SIMULATION_MAX_TANKS; i++) {
        simulation->posrow[i] = OMEGA_POS_NONE;
    }
}

/* What the start-position screen writes; UI in the original. */
void omega_simulation_set_tank_position(OmegaSimulation *simulation,
                                        unsigned which, uint8_t y, uint8_t x)
{
    if (which >= OMEGA_SIMULATION_MAX_TANKS) {
        return;
    }
    simulation->posrow[which] = y;
    simulation->poscol[which] = x;
}

/* setbatl()'s `nbattle = batltot = batlsel + 1'; the dialog is UI. */
void omega_simulation_set_battle_count(OmegaSimulation *simulation,
                                       int16_t battles)
{
    simulation->batltot = battles;
}

/*
 * batlset() -- recon/omega/batlset.c, Macintosh 0x2D0BA..0x2D33A.  The
 * per-tank setup loop; see include/omega_simulation.h for the whole
 * instruction-by-instruction reading.
 */
bool omega_batlset(OmegaSimulation *simulation)
{
    int16_t numtank = (int16_t)simulation->tank_count;
    int16_t i;
    int16_t n;

    /*
     * `tmlive[TEAM_NONE] = tmlive[TEAM_1] = tmlive[TEAM_2] = 0'.  The
     * Macintosh clears them TEAM_2 first (0x2D0BE, -840) because that is the
     * order a C assignment chain stores in; the three are counted up again
     * below, one tank at a time.
     */
    simulation->team_live[OMEGA_SIM_TEAM_NONE] = 0;
    simulation->team_live[OMEGA_SIM_TEAM_1] = 0;
    simulation->team_live[OMEGA_SIM_TEAM_2] = 0;
    for (i = 0; i < numtank; i++) {
        OmegaSimTank *curtnk = &simulation->tanks[i];
        OmegaCclVm *vm = &curtnk->vm;

        /*
         * `curtnk->tr_pc = curtnk->tr_mem' -- the program counter back to the
         * start of the tank's own code area, which here is offset 0 of the
         * program the host handed omega_simulation_add_tank().
         */
        vm->pc = 0;
        vm->cooldown = 0;
        vm->return_depth = 0;
        /*
         * THE REGISTER WIPE, AND THE ONE THING THAT SURVIVES IT.  R_WINS is
         * read into a local, the WHOLE 98-byte register file is memset to
         * zero, and R_WINS is written back -- and because the write back is
         * `moveb %fp@(-3)' (0x2D12A) it is the LOW BYTE of the WORD that was
         * saved, which cannot matter because INVSet clamped it to 0..100 when
         * endbatl() wrote it.
         *
         * NREG is 98: 66 system registers and 32 user variables, which the
         * reconstruction keeps as two arrays, so the single memset is two
         * here.  Everything else a tank learned -- every scan, every lock,
         * every user variable, its damage, its fuel -- is gone.
         */
        n = (int16_t)vm->system_variables[OMEGA_CCL_SYS_WINS];
        memset(vm->system_variables, 0, sizeof(vm->system_variables));
        memset(vm->user_variables, 0, sizeof(vm->user_variables));
        vm->system_variables[OMEGA_CCL_SYS_WINS] = (uint8_t)n;
        /*
         * THE SQUARE.  `simstat.posrow[i] < MAPSIZE' is `cmpib #64 / bges' on
         * a signed byte, so POS_NONE (127) and anything else from 64 up sends
         * the tank to the random placer.  The fixed arm writes the pair
         * through INVSet and marks the square with fldocc(); the placer's own
         * arm writes it and sets the bit by hand -- see omega_fldrnd().
         */
        if (simulation->posrow[i] < OMEGA_MAP_SIZE) {
            omega_invset(simulation, i, OMEGA_CCL_SYS_TANK_Y,
                         simulation->posrow[i]);
            omega_invset(simulation, i, OMEGA_CCL_SYS_TANK_X,
                         simulation->poscol[i]);
            omega_fldocc(&simulation->field, simulation->posrow[i],
                         simulation->poscol[i]);
        } else if (!omega_fldrnd(simulation, i)) {
            /*
             * A FAILED PLACEMENT ABORTS SETUP MID-ROSTER, and that is
             * reproduced rather than tidied into an all-or-nothing: the tanks
             * already placed keep their squares and their wiped registers,
             * and the rest of the roster is never initialised at all -- no
             * scanner, no fuel, no destination, and still holding whatever
             * the last battle left in its registers.
             */
            return false;
        }
        /*
         * THE SCANNER'S ANGLE AND RANGE ARE DERIVED, NOT STORED.  Both come
         * out of tr_part[PART_SCANNER] and nothing else, and the scanning
         * revision derived exactly the same two from this same routine.
         */
        n = (int16_t)vm->parts[OMEGA_CCL_PART_SCANNER];
        if (n == 10) {
            vm->system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 4;
        } else {
            vm->system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] =
                (uint8_t)((n - 1) % 3 + 1);
        }
        vm->system_variables[OMEGA_CCL_SYS_SCAN_RANGE] =
            (uint8_t)(n < 4 ? 20 : n < 7 ? 35 : 50);
        /* Register 18 and tkclock[i]; see omega_ccl_vm_load_fuel(). */
        omega_ccl_vm_load_fuel(vm);
        /*
         * clrdest() (0x2CBA4): registers 21 and 20 take 23 and 22, two direct
         * byte moves and no INVSet.  It makes the tank's destination the
         * square it stands on, which is what stops it moving before its
         * program asks.  The host flag below mirrors the same answer
         * simexec() computes from the four registers.
         */
        vm->system_variables[OMEGA_CCL_SYS_DESTINATION_Y] =
            vm->system_variables[OMEGA_CCL_SYS_TANK_Y];
        vm->system_variables[OMEGA_CCL_SYS_DESTINATION_X] =
            vm->system_variables[OMEGA_CCL_SYS_TANK_X];
        curtnk->at_destination = true;
        /*
         * PLACEOF(i) & TM_TEAM -- the tank's place in its team, out of the
         * high nibble of the RAW roster byte.  The mask is redundant after
         * the shift of a byte, and the original writes it anyway.
         */
        vm->system_variables[OMEGA_CCL_SYS_TANK_NUM] =
            (uint8_t)((simulation->tkteams[i] >> OMEGA_TM_PLACE) &
                      OMEGA_TM_TEAM);
        vm->system_variables[OMEGA_CCL_SYS_TANK_WEAPON] =
            vm->parts[OMEGA_CCL_PART_WEAPON];
        /*
         * FOUR KITS AND FOUR REMOTES, each gated on its special item and
         * neither given otherwise -- so a tank without the Launcher answers
         * IF REMOTE SCANNER IS UNAVAILABLE for the whole battle.
         */
        if (vm->specials[OMEGA_CCL_SPECIAL_REPAIR]) {
            vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT] =
                OMEGA_CCL_KITS_START;
        }
        if (vm->specials[OMEGA_CCL_SPECIAL_LAUNCHER]) {
            vm->system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] =
                OMEGA_CCL_REMOTES_START;
        }
        /*
         * THE TEAM BOOKKEEPING, and the test is on the RAW tkteams[] byte
         * (`tstb %a0@' at 0x2D2A0) rather than on the team nibble.  A tank on
         * a team takes its OWN side's headquarters into registers 58 and 57,
         * is counted into tmlive[TEAMOF(i)] and has its Comm-Link switched
         * on; a tank with no team is counted into tmlive[TEAM_NONE] and gets
         * neither.  The index into strty[]/strtx[] is TEAMOF(i) - 1, so team
         * one reads slot 0, and the counter is `(&tmlive[1])[n]', which is
         * the same slot one further along.
         */
        if (simulation->tkteams[i]) {
            n = (int16_t)((simulation->tkteams[i] & OMEGA_TM_TEAM) - 1);
            /*
             * TEAMOF(i) can be 0..15 and the original bounds neither
             * subscript: a tank with a PLACE but no TEAM comes in here with
             * n == -1 and reads the byte in front of strty[] and bumps the
             * word in front of tmlive[1], which is tmlive[0].  savesim() is
             * what writes a place, so the combination is reachable.  Reading
             * off the end is not reproducible on a host, so an out-of-range
             * team answers what team one would -- the same adaptation
             * omega_terrtyp() and the operand tables make -- and the counter
             * it bumps is the TEAM_NONE word, which is what the original's
             * `(&tmlive[1])[-1]' happens to be.
             */
            if (n < 0 || n >= OMEGA_START_SQUARES) {
                vm->system_variables[OMEGA_CCL_SYS_ALLY_HQ_Y] =
                    simulation->start_y[0];
                vm->system_variables[OMEGA_CCL_SYS_ALLY_HQ_X] =
                    simulation->start_x[0];
                ++simulation->team_live[OMEGA_SIM_TEAM_NONE];
            } else {
                vm->system_variables[OMEGA_CCL_SYS_ALLY_HQ_Y] =
                    simulation->start_y[n];
                vm->system_variables[OMEGA_CCL_SYS_ALLY_HQ_X] =
                    simulation->start_x[n];
                ++simulation->team_live[n + 1];
            }
            vm->system_variables[OMEGA_CCL_SYS_COMMLINK] = 1;
        } else {
            ++simulation->team_live[OMEGA_SIM_TEAM_NONE];
        }
        /*
         * The two host mirrors of the roster byte, which carry no information
         * batlset reads: the tank's own number (simcur) and the team nibble
         * OmegaSimTank::team keeps decoded.
         */
        curtnk->index = (uint8_t)i;
        curtnk->team = (uint8_t)(simulation->tkteams[i] & OMEGA_TM_TEAM);
        curtnk->booked_out = false;
    }
    /*
     * THE TAIL.  `simstat.simkey = 0' (`clrb %a5@(-832)' at 0x2D30E) is the
     * first of it -- the key a tank's program can read, cleared so that a
     * keystroke from the screen before this one cannot be seen by the first
     * pass of the new battle.  The WRITER is still a seam (setkey(), 0x2D502,
     * is UI), but the clear is not, and it is what makes the two IF LAST KEY
     * statements testable end to end.  seltank(0, 0) is the display's own, of
     * which the one observable line is `curtank = 0'.  Then numlive takes
     * numtank, the stall counter and the two blip deltas are cleared (delcol
     * first, as the chain stores them) and the alternate-pass flag is reset.
     */
    simulation->sim_key = 0;
    simulation->curtank = 0;
    simulation->live_count = simulation->tank_count;
    simulation->stall_time = 0;
    simulation->del_col = 0;
    simulation->del_row = 0;
    simulation->alternate_pass = false;
    return true;
}

/*
 * savesim() -- recon/omega/savesim.c, Macintosh 0x80C8, CODE 2, entry 129.
 * The in-memory half; the file is a seam.  See include/omega_simulation.h.
 */
bool omega_savesim(OmegaSimulation *simulation)
{
    int16_t numtank = (int16_t)simulation->tank_count;
    int16_t i;
    int16_t b;
    int16_t c;

    i = 0;
    b = c = 1;
    while (i < numtank) {
        if (simulation->tkteams[i] == OMEGA_SIM_TEAM_1) {
            simulation->tkteams[i] |= (uint8_t)(b << OMEGA_TM_PLACE);
            b++;
        }
        /*
         * NOT AN `else'.  The Macintosh re-loads the byte at 0x80FE, after
         * the branch above may have or-ed a place into it, and compares it
         * with 2 again.  It is safe only because TM_PLACE is 4: a TEAM_1 tank
         * leaves 0x11, 0x21, ... and never 2.  Written as the original has
         * it, so that anyone who "tidies" it into an else-if has changed the
         * program rather than its spelling.
         */
        if (simulation->tkteams[i] == OMEGA_SIM_TEAM_2) {
            simulation->tkteams[i] |= (uint8_t)(c << OMEGA_TM_PLACE);
            c++;
        }
        i++;
    }
    /*
     * memset(simcpu.tkranks, sizeof(simcpu.tkranks), 0) and numbatl = 0 --
     * the only reset of the scoreboard anywhere in the game.  105 bytes, 15
     * rows of 7, which is what the Macintosh pushes as the length.
     */
    memset(simulation->tkranks, 0, sizeof(simulation->tkranks));
    simulation->numbatl = 0;
    if (simulation->write_sim != NULL) {
        return simulation->write_sim(simulation->write_sim_context);
    }
    return true;
}

/*
 * simval() -- recon/omega/simval.c, Macintosh 0x2D67A.  Read display value n,
 * and case 3 is the panel's reset, which is the one arm that is not a read.
 */
int16_t omega_simval(OmegaSimulation *simulation, int16_t which)
{
    switch (which) {
    case 0:
        return (int16_t)simulation->live_count;
    case 1:
        return simulation->del_row;
    case 2:
        return simulation->del_col;
    case 3:
        /* `delrow = delcol = 0' -- one zero stored twice, delcol first. */
        simulation->del_col = 0;
        simulation->del_row = 0;
        break;
    default:
        break;
    }
    return 0;
}

/*
 * rstbatl() -- recon/omega/rstbatl.c, Macintosh 0x27902..0x27A38.  The
 * simulation half: the two headquarters stamped back onto the reloaded grid,
 * batlset(), and the three flags.  See include/omega_simulation.h for what
 * stays a seam and why.
 */
void omega_rstbatl(OmegaSimulation *simulation)
{
    /*
     * `if (ldfld(simmode == SM_EVAL ? 1 : 2, fname))' (0x27978, 0x27988).
     * The reload is what WIPES the last battle -- its craters, its wrecks and
     * every occupancy bit -- and the whole of the rest of this function is
     * behind it, so a battlefield that cannot be read leaves the battle
     * standing exactly as it was.  Building the name and reading the file are
     * host work; with no sink installed the grid is left as it stands and
     * setup goes ahead, which is the host adaptation.
     */
    if (simulation->load_field != NULL &&
        !simulation->load_field(simulation->load_field_context,
                                &simulation->field)) {
        return;
    }
    /*
     * optchk(OPT_NOGRAPH) / optset(OPT_NOGRAPH, (BYTE) -1) around the two
     * stamps, and the saved value restored afterwards.  INERT HERE AND SAID
     * SO: the only thing the option suppresses is fldset()'s own fldrdw()
     * repaint, which is already a seam in this directory, so there is no
     * state to save and nothing to restore.  It is named rather than written
     * because a host that later grows a repaint must put it back.
     */
    /*
     * `if (simcpu.strty[i]) fldset(strty[i], strtx[i], TR_HQ)' -- a start row
     * of 0 means the team has no square and is not stamped.  The column is
     * not tested, so a team with a row and no column stamps row, 0, which is
     * the wall border.  fldset()'s own exception for code 83 is what keeps
     * FM_TANK off the square it writes.
     */
    if (simulation->start_y[0]) {
        omega_fldset(simulation, simulation->start_y[0],
                     simulation->start_x[0], OMEGA_TR_HQ);
    }
    if (simulation->start_y[1]) {
        omega_fldset(simulation, simulation->start_y[1],
                     simulation->start_x[1], OMEGA_TR_HQ);
    }
    /*
     * batlset()'s answer is DISCARDED -- there is no `tstb %d0' after
     * `jsr %pc@(0x2d0ba)' at 0x27A02 -- so a battlefield with no free square
     * leaves the run going with a half-initialised roster.  Reproduced.
     */
    (void)omega_batlset(simulation);
    simulation->simrun = -1;
    if (simulation->menu_query != NULL) {
        simulation->simstep =
            (int8_t)simulation->menu_query(simulation->menu_query_context,
                                           OMEGA_RS_MENU, OMEGA_DB_STEP,
                                           OMEGA_MA_CHECK);
    }
    /*
     * simval(3) (0x27A22).  INERT BY CONSTRUCTION AND SAID SO HERE: batlset's
     * own tail has already cleared the very two words it clears, three
     * instructions earlier (`clrw %a5@(-834) / clrw %a5@(-836)' at 0x2D32A and
     * 0x2D32E against simval's own pair at 0x2D6A6 and 0x2D6AA), so no state
     * separates a rstbatl that makes this call from one that does not.  It is
     * written because the original writes it, and it is NOT inert in
     * simidle(), which calls simval(3) on an arm that never reaches here --
     * that one IS pinned by a test.
     */
    (void)omega_simval(simulation, 3);
}

/*
 * simidle() -- recon/omega/simchar.c, Macintosh 0x26D36..0x26E14, the battle
 * screen's idle step, and the ONE caller of endbatl() in the image: the
 * single `jsr %pc@(0x2d56a)' is at 0x26D5C.
 *
 *   0x26D3E  cmpiw #3,%a5@(-1750) / seq / neg / ext -- simmode == SM_TEST,
 *            the trace flag, which is a seam (the pass takes no such
 *            argument here)
 *   0x26D4C  jsr %pc@(0x2d33e)   simexec()
 *   0x26D52  jsr %pc@(0x2d540)   simover(), its answer read as a BYTE
 *   0x26D5C  jsr %pc@(0x2d56a)   endbatl()
 *   0x26D60  cmpiw #99,%a5@(-1824) / bges 0x26D6E -- batlcur++, or 0 past 99
 *   0x26D72  jsr %pc@(0x2d67a)   simval(3)
 *   0x26D7C  jsr %pc@(0x273d4)   statdrw() -- a seam
 *   0x26D80  the `.SIM' rewrite, gated on prtkind and the screen
 *   0x26DAA  the series: another battle, or one of the two endings
 *
 * statdrw(), drwdisp(), mapblnk(), msgwait() and `nxtscr' are UI and are
 * seams; the branch itself is not.
 */
OmegaCclResult omega_simidle_series(OmegaSimulation *simulation, bool *over,
                                    bool *promotion, bool *completed)
{
    OmegaCclResult result;

    if (over != NULL) {
        *over = false;
    }
    if (promotion != NULL) {
        *promotion = false;
    }
    if (completed != NULL) {
        *completed = false;
    }
    result = omega_simulation_step(simulation);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    if (omega_simover(simulation)) {
        omega_endbatl(simulation);
        if (simulation->batlcur < 99) {
            ++simulation->batlcur;
        } else {
            simulation->batlcur = 0;
        }
        (void)omega_simval(simulation, 3);
        /*
         * `if (prtkind == PK_SIM && simmode != SM_TEST) fileact(DISK_USER,
         * simname, FA_CREATE, wrtsim, 0)'.  Note it is wrtsim DIRECTLY and
         * not savesim(): the cumulative rankings are written out between
         * battles, but the place renumbering and the two wipes belong to
         * savesim() alone and do not happen here.
         */
        if (simulation->prtkind == OMEGA_PK_SIM &&
            simulation->simmode != OMEGA_SM_TEST &&
            simulation->write_sim != NULL) {
            (void)simulation->write_sim(simulation->write_sim_context);
        }
        /*
         * THE SERIES.  `batlcur < batltot' means another battle; the counter
         * has already been stepped above, so a run of n battles plays
         * 0..n - 1 and ends when batlcur reaches n.
         */
        if (simulation->batlcur < simulation->batltot) {
            omega_rstbatl(simulation);
            /* drwdisp() (0x618A) follows it, and is a seam. */
        } else if (simulation->simmode == OMEGA_SM_EVAL) {
            /* nxtscr = SCR_PROMO -- the promotion board, promo.c's screen. */
            if (promotion != NULL) {
                *promotion = true;
            }
        } else {
            /* msgwait("Simulation Completed", ...), and then both flags. */
            simulation->simrun = 0;
            simulation->simstep = 0;
            if (completed != NULL) {
                *completed = true;
            }
        }
        if (over != NULL) {
            *over = true;
        }
    }
    return result;
}

OmegaCclResult omega_simidle(OmegaSimulation *simulation, bool *over)
{
    return omega_simidle_series(simulation, over, NULL, NULL);
}

/*
 * THE TURN SINK -- tnkturn (0x5BF4) and tnkrot (0x5B42), CODE 2, jump-table
 * entries 92 and 102, = recon/omega/tnkturn.c and recon/omega/tnkrot.c.
 *
 * What is left of the two movers once their register writes are taken out is
 * `tnkcur(tank); if (fldvis(tnkrow, tnkcol)) { sndfx(); drwtank(); delay();
 * ... }' -- the sound and the sprite, one step of heading at a time, and
 * nothing else.  Both of them put every INVSet OUTSIDE that visibility
 * guard, so an off-screen tank's registers move exactly as a watched tank's
 * do and the whole of the difference is pixels.  The VM layer therefore owns
 * the register half (see turn_tank()/turn_scanner() in src/ccl_vm.c) and
 * these two are the drawing: a seam, like every other repaint here.
 *
 * The sink's `true' is the faithful answer and the only one the original can
 * give.  The VM has already applied opturn's and oprot's own three guards --
 * the damage register, the part and the fuel -- before it calls, and past
 * them the original always turns; `false' exists for a host that has a world
 * layer of its own and wants to refuse, and nothing in this directory
 * returns it.  Until this revision NOTHING installed either sink, so all
 * THIRTEEN heading statements stopped a battle pass with
 * OMEGA_CCL_NO_TURN_SINK -- eight of them were implemented and none of them
 * could run.
 */
static bool tnkturn_draws_the_hull(void *context, uint8_t direction)
{
    (void)context;
    (void)direction;
    return true;
}

static bool tnkrot_draws_the_turret(void *context, uint8_t direction)
{
    (void)context;
    (void)direction;
    return true;
}

OmegaCclResult omega_simulation_add_tank(OmegaSimulation *simulation,
                                         const uint8_t *program,
                                         size_t program_size,
                                         OmegaSimTank **tank)
{
    OmegaSimTank *new_tank;

    if (simulation->tank_count == OMEGA_SIMULATION_MAX_TANKS) {
        return OMEGA_CCL_BAD_TARGET;
    }
    new_tank = &simulation->tanks[simulation->tank_count];
    memset(new_tank, 0, sizeof(*new_tank));
    new_tank->at_destination = true;
    new_tank->index = (uint8_t)simulation->tank_count;
    new_tank->simulation = simulation;
    new_tank->team = OMEGA_SIM_TEAM_NONE;
    omega_ccl_vm_init(&new_tank->vm, program, program_size);
    omega_ccl_vm_set_ran_dry_sink(&new_tank->vm, ran_dry_books_out, new_tank);
    /*
     * THE ORIGINAL HAS ONE rand(), over one seed at A5 -17508, and the two
     * GET RANDOM statements call it exactly as tnkhurt() does.  Until this
     * revision the VM's own handle was left unset, so a program containing
     * GET RANDOM stopped the pass with OMEGA_CCL_NO_RANDOM_SOURCE instead of
     * rolling a number.  Routing it through tank_random() below puts both
     * back on the single stream, and keeps the test override that
     * omega_simulation_set_random_source() installs in front of both.
     */
    omega_ccl_vm_set_random_source(&new_tank->vm, tank_random, new_tank);
    omega_ccl_vm_set_turn_sink(&new_tank->vm, tnkturn_draws_the_hull,
                               new_tank);
    omega_ccl_vm_set_scanner_sink(&new_tank->vm, tnkrot_draws_the_turret,
                                  new_tank);
    /* batlset.c: numlive is numtank, and a tank with no team counts in
       tmlive[TEAM_NONE]. */
    ++simulation->tank_count;
    ++simulation->live_count;
    ++simulation->team_live[OMEGA_SIM_TEAM_NONE];
    if (tank != NULL) {
        *tank = new_tank;
    }
    return OMEGA_CCL_OK;
}

void omega_simulation_set_tank_team(OmegaSimulation *simulation,
                                    OmegaSimTank *tank, uint8_t team)
{
    if (team >= OMEGA_SIM_TEAM_COUNT || team == tank->team) {
        return;
    }
    if (!tank->booked_out) {
        if (simulation->team_live[tank->team] > 0) {
            --simulation->team_live[tank->team];
        }
        ++simulation->team_live[team];
    }
    tank->team = team;
    /*
     * And the RAW roster byte with it, which is what batlset(), doscan() and
     * launscn() read.  A PLAIN ASSIGNMENT, so the place nibble goes: that is
     * what the game's own writers of this byte do -- recon/omega/neweval.c's
     * `simcpu.tkteams[0] = simcpu.tkteams[1] = TEAM_NONE' -- and savesim() is
     * the only thing that ever puts a place back.  (recon/omega/loadsim.c
     * strips one on the way in with `simcpu.tkteams[i] &= TM_TEAM', which is
     * the other half of the same convention; reading a `.SIM' is file work
     * and a seam here.)  A test that wants a place without a team writes the
     * byte itself.
     */
    simulation->tkteams[tank->index] = team;
}

void omega_simulation_set_post_tick(OmegaSimulation *simulation,
                                    OmegaSimulationPostTick post_tick,
                                    void *context)
{
    simulation->post_tick = post_tick;
    simulation->post_tick_context = context;
}

void omega_simulation_set_draw_shot(OmegaSimulation *simulation,
                                    OmegaSimulationDrawShot draw_shot,
                                    void *context)
{
    simulation->draw_shot = draw_shot;
    simulation->draw_shot_context = context;
}

void omega_simulation_set_beep(OmegaSimulation *simulation,
                               OmegaSimulationBeep beep, void *context)
{
    simulation->beep = beep;
    simulation->beep_context = context;
}

void omega_simulation_set_sound_fx(OmegaSimulation *simulation,
                                   OmegaSimulationSoundFx sound_fx,
                                   void *context)
{
    simulation->sound_fx = sound_fx;
    simulation->sound_fx_context = context;
}

void omega_simulation_set_menu_item(OmegaSimulation *simulation,
                                    OmegaSimulationMenuItem menu_item,
                                    void *context)
{
    simulation->menu_item = menu_item;
    simulation->menu_item_context = context;
}

void omega_simulation_set_menu_query(OmegaSimulation *simulation,
                                     OmegaSimulationMenuQuery menu_query,
                                     void *context)
{
    simulation->menu_query = menu_query;
    simulation->menu_query_context = context;
}

void omega_simulation_set_write_sim(OmegaSimulation *simulation,
                                    OmegaSimulationWriteSim write_sim,
                                    void *context)
{
    simulation->write_sim = write_sim;
    simulation->write_sim_context = context;
}

void omega_simulation_set_load_field(OmegaSimulation *simulation,
                                     OmegaSimulationLoadField load_field,
                                     void *context)
{
    simulation->load_field = load_field;
    simulation->load_field_context = context;
}

/*
 * BEEP and BREAK -- optab slots 106 and 107, Macintosh opbeep 0x2B1F2 and
 * opbreak 0x2B204 = recon/omega/fireops.c `opbeep' and `opbreak'.  See
 * omega_simulation.h for the two instruction streams.
 *
 * Both are gated on `simcur == curtank', so they are the only two statements
 * in this directory whose effect depends on WHICH tank the player happens to
 * be watching; that is why they are here and not in the VM layer, which has
 * no roster and no display.  `simcur' is the running tank's own number,
 * which OmegaSimTank::index carries.
 *
 * The `extw' on curtank is reproduced and is INERT: a tank number is 0..14
 * and picktnk() -- the UI that moves it, a seam here -- cannot put anything
 * else there.  So is the ORDER of BREAK's two flag writes, simstep before
 * simrun: nothing reads either between them.
 */
void omega_opbeep(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    if ((int16_t)(int8_t)simulation->curtank == (int16_t)curtnk->index) {
        if (simulation->beep != NULL) {
            simulation->beep(simulation->beep_context);
        }
    }
}

void omega_opbreak(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    if ((int16_t)(int8_t)simulation->curtank == (int16_t)curtnk->index &&
        simulation->simmode == OMEGA_SM_TEST) {
        simulation->simstep = -1;
        simulation->simrun = 0;
        if (simulation->menu_item != NULL) {
            simulation->menu_item(simulation->menu_item_context, OMEGA_RS_MENU,
                                  OMEGA_DB_STEP, OMEGA_MA_CHECK);
        }
    }
}

/*
 * clrdest() -- recon/omega/clrdest.c, Macintosh 0x2CBA4: the destination
 * pair is set back to the tank's own square, so the next pass fetches an
 * opcode again.
 */
static void clrdest(OmegaSimTank *tank)
{
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] =
        tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y];
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] =
        tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X];
    tank->at_destination = true;
}

/*
 * tnkmove() -- recon/omega/tnkmove.c, Macintosh 0x2CBE8, disassembled for
 * this revision and matched statement by statement.  The frame's five words
 * are row, col, drow and the triple-duty `t', and the correspondence is:
 *
 *   0x2CBEC  row/col/drow/t out of registers 23, 22, 21, 20 (tank + 93..90)
 *   0x2CC24  both pairs equal: return 0, destination reached
 *   0x2CC42  tread damage >= 100 (tank + 94), or no drive part (tank + 11):
 *            clrdest() and return 0, with NOTHING spent
 *   0x2CC6E  stepto(&row, &col, drow, t) at 0x2A742
 *   0x2CC7A  simsfx(SFX_MOVE)                     -- seam
 *   0x2CC80  usefuel(), twice, BEFORE the square is looked at
 *   0x2CC88  simstat.stalltm = 0 (A5 -846)        -- seam
 *   0x2CC8C  tr_wait = 40 + mvcost[class] + cpuadj[drive], into tank + 68
 *   0x2CCC2  t = fldmap[row][col] (A5 -23402)
 *   0x2CCDC  btst #7: another tank.  Both sides take damage -- the mover
 *            3/2/1 and the tank already standing there 7/4/2 -- and the
 *            move is abandoned.  tnkhere() at 0x2A976 names the other tank.
 *   0x2CD6E  t = terrtyp[t] (A5 -740), then the switch at 0x2CD82, whose
 *            inline table has bounds 2..6: classes 0 and 1 are free going.
 *   0x2CDA4  water: a chassis amphib[] does not mark takes 2/25/4
 *   0x2CD96  debris: a noise, nothing else
 *   0x2CDF4  trees: 5/2/3, then rand(4) -- NON-ZERO stops the tank, so the
 *            square is flattened to 80 only one time in four
 *   0x2CE62  house: 3/2/2, the same roll, then the dead TR_HQ test below
 *   0x2CF10  wall: 9/7/6 plus 3 on the scanner and 3 on the weapon, and the
 *            tank is stopped outright
 *   0x2CF7C  tnkmov(simcur, row, col) at A5 786, then registers 23 and 22
 *
 * THE ORIGINAL'S OWN BUG, reproduced deliberately: at 0x2CEBA the house arm
 * compares 83 against the frame slot at -8 -- the slot `t' lives in, which
 * by then holds the terrain CLASS, never more than 6.  So the test never
 * matches, a crushed headquarters becomes crater 79 like any other building
 * and the strty/strtx comparison and tmlive[] wipe behind it are dead code.
 * This is in the Macintosh image exactly as recon/omega/tnkmove.c describes
 * it for the ST.  test_crushed_hq_becomes_a_plain_crater pins it.
 */
int8_t omega_simulation_advance_tank(OmegaSimulation *simulation,
                                     OmegaSimTank *tank)
{
    int16_t row = (int16_t)tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y];
    int16_t col = (int16_t)tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X];
    int16_t drow =
        (int16_t)tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y];
    int16_t t = (int16_t)tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X];
    int16_t simcur = (int16_t)tank->index;
    int16_t other;

    if (row == drow && col == t) {
        tank->at_destination = true;
        return 0;
    }
    if (tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] >=
            OMEGA_CCL_DAMAGE_MAX ||
        tank->vm.parts[OMEGA_CCL_PART_DRIVE] == 0) {
        clrdest(tank);
        return 0;
    }
    /* stepto (cansee.c, 0x2A742): one square on each axis that disagrees. */
    if (col < t) {
        ++col;
    } else if (col > t) {
        --col;
    }
    if (row < drow) {
        ++row;
    } else if (row > drow) {
        --row;
    }
    omega_ccl_use_fuel(&tank->vm);
    omega_ccl_use_fuel(&tank->vm);
    /*
     * simstat.stalltm = 0 (0x2CC88, `clrw %a5@(-846)').  It sits between the
     * two usefuel() calls and the tr_wait recharge, and so BEFORE the square
     * is read: a step that a wall, a building or another tank turns back has
     * still happened as far as the stall counter is concerned.  Only the two
     * refusals above stepto() -- destroyed treads and no drive -- leave it
     * alone, because they return before this line.
     */
    simulation->stall_time = 0;
    tank->vm.cooldown = (uint8_t)
        (OMEGA_CCL_CY_MOVE +
         omega_ccl_move_cost(tank->vm.parts[OMEGA_CCL_PART_CLASS]) +
         omega_ccl_cpu_adjust(tank->vm.parts[OMEGA_CCL_PART_DRIVE]));
    t = (int16_t)simulation->field.cell[row][col];
    if (t & OMEGA_FM_TANK) {
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_ARMOR_DAMAGE, 3);
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_INTERNAL_DAMAGE, 2);
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_TREAD_DAMAGE, 1);
        other = omega_tnkhere(simulation, row, col);
        omega_tnkhurt(simulation, other, OMEGA_CCL_SYS_ARMOR_DAMAGE, 7);
        omega_tnkhurt(simulation, other, OMEGA_CCL_SYS_INTERNAL_DAMAGE, 4);
        omega_tnkhurt(simulation, other, OMEGA_CCL_SYS_TREAD_DAMAGE, 2);
        clrdest(tank);
        return 0;
    }
    t = (int16_t)omega_terrtyp((uint8_t)t);
    switch (t) {
    case OMEGA_TT_DEBRIS:
        /* simsfx(SFX_CRASH) only. */
        break;
    case OMEGA_TT_WATER:
        if (!omega_ccl_amphibious(tank->vm.parts[OMEGA_CCL_PART_CLASS])) {
            omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_ARMOR_DAMAGE, 2);
            omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_INTERNAL_DAMAGE,
                          25);
            omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_TREAD_DAMAGE, 4);
        }
        break;
    case OMEGA_TT_TREES:
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_ARMOR_DAMAGE, 5);
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_INTERNAL_DAMAGE, 2);
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_TREAD_DAMAGE, 3);
        if (omega_simulation_rand(simulation, 4)) {
            clrdest(tank);
            return 0;
        }
        omega_fldset(simulation, row, col, OMEGA_TR_STUMPS);
        break;
    case OMEGA_TT_HOUSE:
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_ARMOR_DAMAGE, 3);
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_INTERNAL_DAMAGE, 2);
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_TREAD_DAMAGE, 2);
        if (omega_simulation_rand(simulation, 4)) {
            clrdest(tank);
            return 0;
        }
        if (t == OMEGA_TR_HQ) {
            /*
             * Never taken: `t' holds the terrain class here, not the code.
             * Kept because the original has it, and because the arm behind
             * it -- the start-square comparison and simstat.tmlive[] going
             * to zero -- is what a working HQ crush would do.
             */
            omega_fldset(simulation, row, col, OMEGA_TR_HQRUIN);
            if (simulation->start_y[0] == row &&
                simulation->start_x[0] == col) {
                simulation->team_live[OMEGA_SIM_TEAM_1] = 0;
            } else {
                simulation->team_live[OMEGA_SIM_TEAM_2] = 0;
            }
        } else {
            omega_fldset(simulation, row, col, OMEGA_TR_CRATER);
        }
        break;
    case OMEGA_TT_WALL:
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_ARMOR_DAMAGE, 9);
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_INTERNAL_DAMAGE, 7);
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_TREAD_DAMAGE, 6);
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_SCANNER_DAMAGE, 3);
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_WEAPON_DAMAGE, 3);
        clrdest(tank);
        return 0;
    default:
        break;
    }
    omega_tnkmov(simulation, simcur, row, col);
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = (uint8_t)row;
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = (uint8_t)col;
    tank->at_destination =
        row == drow &&
        col == (int16_t)tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X];
    return (int8_t)-1;
}

/*
 * unlscn() -- recon/omega/trnface.c, Macintosh 0x2C992 -- has moved into
 * src/ccl_vm.c as omega_ccl_unlscn(), because it is BOTH optab slot 25's
 * whole body and the helper scnlock() drops a broken lock through, and the
 * original has one function for the two.  Its three Macintosh call sites
 * inside scnlock() are 0x2CB54, 0x2CB5C and 0x2CB64, and the fourth
 * reference is the optab entry itself.  The seam the scanning revision
 * recorded here -- "the opcode table does not reach it" -- is closed.
 */
static void unlscn(OmegaSimTank *curtnk)
{
    omega_ccl_unlscn(&curtnk->vm);
}

/*
 * scnlock() -- recon/omega/scnlock.c, Macintosh 0x2CA42, statement for
 * statement.  The frame's five words are lock at -4, slot at -2, tank at -6,
 * x at -8 and y at -10:
 *
 *   0x2CA4A  lock = curtnk->tr_reg[R_SCANLOCK] -- offset 129, moveb/extw,
 *            so the lock word is read SIGNED
 *   0x2CA54  tstw / beqw: nothing locked, answer 0 and charge nothing
 *   0x2CA5C  btst #7,%fp@(-3): FT_TANK set means it was not a tank
 *   0x2CA66  tank = lock & 15
 *   0x2CA74  asrw #4 into the switch helper at A5 + 58 (jump-table entry 3),
 *            whose inline table at 0x2CA7A is bounds 2, 2, a default
 *            displacement and one case.  So LK_ENEMY >> LK_SHIFT is the only
 *            named case (slot = 12 at 0x2CA82) and LK_OBJECT -- and every
 *            other mode -- lands on the default (slot = 8 at 0x2CA8A).
 *   0x2CA98  tstb %a0@(70 + slot): the type register still holds something
 *   0x2CAA8  INVGet(tank, R_ISDEAD): and the tank is not gone
 *   0x2CAB4  x = INVGet(tank, 22), y = INVGet(tank, 23)
 *   0x2CAF8  cansee(tr_reg[23], tr_reg[22], y, x) -- jsr %pc@(0x2A8F4)
 *   0x2CB0A  tr_reg[slot - 3] = x, tr_reg[slot - 2] = y -- DIRECT stores
 *   0x2CB1E  simcur == curtank: only the followed tank scrolls the view
 *   0x2CB3A  delrow = y - tr_reg[23], delcol = x - tr_reg[22]
 *   0x2CB8C  tr_reg[R_SCANDIR] = calcdir(tr_reg[23], tr_reg[22], y, x)
 *   0x2CB9A  moveq #-1: the answer that makes the scheduler run tnkdist()
 *
 * Three of the four refusals and the write pair are DIRECT register
 * accesses, not INVGet()/INVSet(): the lock word has to be readable with its
 * bit 7 set, and the X/Y it copies in are a tank's own square, which INVSet
 * would clamp to 0..100 -- the same reason simkill() stores DEAD_GONE
 * directly.  Only the three reads of the OTHER tank go through INVGet().
 */
int8_t omega_scnlock(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    int16_t slot;
    int16_t lock;
    int16_t tank;
    int16_t x;
    int16_t y;

    /*
     * `moveb / extw': the lock word is sign-extended, like every other
     * register read.  No test catches the cast on its own -- `lock' is only
     * ever tested for zero, for bit 7 and, once bit 7 is known clear, shifted
     * -- so the sign makes no difference to any answer.  It is here because
     * the image reads it that way.
     */
    lock = (int16_t)(int8_t)
        curtnk->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK];
    if (lock) {
        if (!(lock & OMEGA_FT_TANK)) {
            tank = (int16_t)(lock & OMEGA_FT_WHO);
            switch (lock >> OMEGA_LK_SHIFT) {
            case OMEGA_LK_ENEMY >> OMEGA_LK_SHIFT:
                slot = OMEGA_CCL_SYS_ENEMY_TYPE;
                break;
            default:
                slot = OMEGA_CCL_SYS_OBJECT_TYPE;
                break;
            }
            if (curtnk->vm.system_variables[slot] &&
                !omega_invget(simulation, tank, OMEGA_CCL_SYS_IS_DEAD)) {
                x = omega_invget(simulation, tank, OMEGA_CCL_SYS_TANK_X);
                y = omega_invget(simulation, tank, OMEGA_CCL_SYS_TANK_Y);
                if (omega_cansee(&simulation->field,
                                 (int16_t)(int8_t)curtnk->vm.system_variables
                                     [OMEGA_CCL_SYS_TANK_Y],
                                 (int16_t)(int8_t)curtnk->vm.system_variables
                                     [OMEGA_CCL_SYS_TANK_X],
                                 y, x)) {
                    /*
                     * Direct stores (0x2CB0A, 0x2CB18), not INVSet()s --
                     * and no test separates the two, because a square is
                     * 0..63 and INVSet's clamp is 0..100.  The distinction
                     * is the image's and is kept for the same reason
                     * simkill()'s DEAD_GONE store is.
                     */
                    curtnk->vm.system_variables[slot - 3] = (uint8_t)x;
                    curtnk->vm.system_variables[slot - 2] = (uint8_t)y;
                    if (curtnk->index == simulation->curtank) {
                        simulation->del_row = (int16_t)
                            (y - (int16_t)(int8_t)curtnk->vm.system_variables
                                     [OMEGA_CCL_SYS_TANK_Y]);
                        simulation->del_col = (int16_t)
                            (x - (int16_t)(int8_t)curtnk->vm.system_variables
                                     [OMEGA_CCL_SYS_TANK_X]);
                    }
                } else {
                    unlscn(curtnk);
                    return 0;
                }
            } else {
                unlscn(curtnk);
                return 0;
            }
        } else {
            unlscn(curtnk);
            return 0;
        }
        curtnk->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] =
            (uint8_t)omega_ccl_direction_from_yx(
                (int16_t)(int8_t)
                    curtnk->vm.system_variables[OMEGA_CCL_SYS_TANK_Y],
                (int16_t)(int8_t)
                    curtnk->vm.system_variables[OMEGA_CCL_SYS_TANK_X],
                y, x);
        return (int8_t)-1;
    }
    return 0;
}

/*
 * distreg[] -- recon/omega/operand.c, defined by tnkdist.c.  The eight DIST
 * registers, in the table's own order, each the third member of an
 * (X, Y, DIST) triple: 5/6/7, 9/10/11, 13/14/15, 29/30/31, 33/34/35,
 * 48/49/50, 52/53/54 and 42/43/44 -- OBJ, ENEMY, OBSTACLE, ALLY, ALLYENEMY,
 * COPY, COPYENEMY and ENEMYHQ.
 *
 * EVIDENCE, and its limit.  The Macintosh code pins the SHAPE of the table
 * exactly: tnkdist (0x2CFA8) walks a BYTE array at A5 -59 until it reads a
 * zero, and addresses each entry's X as `- 2' and its Y as `- 1' (0x2CFC0,
 * 0x2CFEE, 0x2D02C).  The eight VALUES come from the ST module: the
 * Macintosh A5 initialised data is a separate DATA resource and is not in
 * `../OMEGA_flat.bin', so they cannot be read out of the image the way
 * terrtyp[] and the part tables were.  The register numbering they rest on
 * is confirmed many times over by the code that is in the image.
 */
static const uint8_t distreg[] = {
    7, 11, 15, 31, 35, 50, 54, 44, 0
};

uint8_t omega_distreg(unsigned i)
{
    if (i >= sizeof(distreg) / sizeof(distreg[0])) {
        return 0;
    }
    return distreg[i];
}

/*
 * tnkdist() -- recon/omega/tnkdist.c, Macintosh 0x2CFA8, statement for
 * statement.  Its frame is i at -2, d at -4 and three spill slots:
 *
 *   0x2CFB4  distreg[i] (A5 -59), then INVGet(t, distreg[i] - 2)
 *   0x2CFD0  a zero X: d = 0 (0x2D05E `clrw %fp@(-4)')
 *   0x2CFD4  INVGet(t, R_TANKX) parked at -6, then INVGet(t, distreg[i] - 2)
 *            again -- the subscript is re-read and the register re-fetched
 *   0x2D008  abs() through jump-table entry 365 (0x14DE4)
 *   0x2D00E  the same again for R_TANKY and distreg[i] - 1
 *   0x2D052  max() through entry 386 (0x14DC2), with the COLUMN difference
 *            pushed first, so it is max(dcol, drow)
 *   0x2D078  INVSet(t, distreg[i], d)
 *   0x2D082  the loop test is at the BOTTOM: `for (i = 0; distreg[i]; i++)'
 *
 * The answer is the Chebyshev distance, the same metric getdist() (0x2B434)
 * writes into R_XYDIST -- but reached a different way, and clamped by
 * INVSet() to 0..100 where a 64 x 64 board can only produce 0..63 anyway.
 */
void omega_tnkdist(OmegaSimulation *simulation, int16_t t)
{
    int16_t i;
    int16_t d;

    for (i = 0; distreg[i]; i++) {
        if (omega_invget(simulation, t, (int16_t)(distreg[i] - 2)) != 0) {
            int16_t dcol = (int16_t)
                (omega_invget(simulation, t, OMEGA_CCL_SYS_TANK_X) -
                 omega_invget(simulation, t, (int16_t)(distreg[i] - 2)));
            int16_t drow = (int16_t)
                (omega_invget(simulation, t, OMEGA_CCL_SYS_TANK_Y) -
                 omega_invget(simulation, t, (int16_t)(distreg[i] - 1)));

            if (dcol < 0) {
                dcol = (int16_t)-dcol;
            }
            if (drow < 0) {
                drow = (int16_t)-drow;
            }
            d = dcol >= drow ? dcol : drow;
        } else {
            d = 0;
        }
        omega_invset(simulation, t, (int16_t)distreg[i], d);
    }
}

/*
 * dofire() -- recon/omega/dofire.c, Macintosh 0x2B04C, statement for
 * statement.  The frame's seven words are r at -2, c at -4, sr at -6, sc at
 * -8, i at -10, kind at -12 and t at -14:
 *
 *   0x2B050  usefuel(), twice, BEFORE anything is tested (jsr %pc@(0x2A3C6))
 *   0x2B05C  cmpib #100,%a0@(98) / bgew -- tr_reg[R_WEAPDAMAGE], SIGNED
 *   0x2B06A  tstb %a0@(12)  / beqw -- tr_part[PART_WEAPON] (tank + 9 + 3)
 *   0x2B076  tstb %a0@(88)  / beqw -- tr_reg[R_FUELLEVEL]
 *   0x2B082  tstb %a0@(130) / bnew -- tr_reg[R_SHIELDUP]: the tank's OWN
 *   0x2B08A  clrw %a5@(-846) -- simstat.stalltm = 0
 *   0x2B098  the switch on the weapon, jsr %a5@(58), entry 3, dense table at
 *            0x2B09C: bounds 1 and 8, cases 1/2/3/8 -> 0x2B0B2 (50, kind 0),
 *            4/5 -> 0x2B0C2 (30, kind 3), 6/7 -> 0x2B0D4 (40, kind wpn - 5)
 *   0x2B0EE  sr = r = tr_reg[R_TANKY] (offset 93), DIRECT and sign-extended
 *   0x2B100  sc = c = tr_reg[R_TANKX] (offset 92)
 *   0x2B112  fldclip(&row, &col) -- pea fp@(10) / pea fp@(8), so it clamps
 *            dofire's OWN parameters, which is why both are pea'd
 *   0x2B126  stpline(sr, sc, &r, &c, row, col) -- jsr %pc@(0x2A79E)
 *   0x2B146  t = fldmap[r][c] (A5 -23402)
 *   0x2B160  btst #7,%fp@(-13): a tank ends the walk
 *   0x2B168  t = terrtyp[t] (A5 -740), `cmpiw #3 / bges': TT_DEBRIS and up
 *   0x2B182  cmpiw #4,%fp@(-10): FOUR steps, and then it fires anyway
 *   0x2B19A  tnkfire(simcur, r, c, kind) -- jsr %a5@(738), entry 88, 0x57C0
 *   0x2B1A0  btst #7 again on the same byte: hittnk (0x2A56A) or hitfld
 *            (0x2A64A)
 *
 * TWO THINGS THE SHAPE DECIDES, both reproduced:
 *
 *   The walk's four steps are a CAP, not a test.  A target ten squares off
 *   is shot at from four squares along the line -- full cost, no refusal,
 *   and whatever is standing there takes the round.
 *
 *   A tank that fires at its OWN square shoots itself.  stpline() writes
 *   nothing when the walk has already arrived, so (r, c) stays on the
 *   tank, that cell carries FM_TANK, and hittnk() hands the whole five-row
 *   table to tnkhere()'s answer -- which is the firing tank.  Nothing in
 *   dofire() excludes it.
 */
void omega_dofire(OmegaSimulation *simulation, OmegaSimTank *curtnk,
                  int16_t row, int16_t col)
{
    int16_t r;
    int16_t c;
    int16_t sr;
    int16_t sc;
    int16_t i;
    int16_t kind;
    int16_t t;

    /*
     * `kind' is a frame slot the original leaves to the switch, and it is not
     * initialised here either.
     *
     * The switch at 0x2B09C covers weapons 1..8 and its DEFAULT
     * displacement jumps straight past all three arms, so a
     * weapon part outside 1..8 leaves `kind' -- and tr_wait -- exactly as the
     * frame found them.  A tank built in the designer cannot reach that (part
     * 0 is refused four lines up and the table has eight entries), so the arm
     * is only reachable from a corrupt `.TNK'; the address is taken below so
     * that C does not make the read undefined where the 68000 merely makes it
     * stale, which is the same device simexec()'s `chg' uses.
     */
    (void)&kind;

    omega_ccl_use_fuel(&curtnk->vm);
    omega_ccl_use_fuel(&curtnk->vm);
    /*
     * The weapon-damage test is SIGNED, as `cmpib #100 / bge' is -- and that
     * cast is INERT, because INVSet() and tnkhurt() between them keep the
     * register inside 0..100 and nothing writes a damage register directly.
     * It is here because the image has it; no test can catch it.
     */
    if ((int8_t)curtnk->vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] >=
            OMEGA_CCL_DAMAGE_MAX ||
        !curtnk->vm.parts[OMEGA_CCL_PART_WEAPON] ||
        !curtnk->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] ||
        curtnk->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP]) {
        return;
    }
    simulation->stall_time = 0;
    switch (curtnk->vm.parts[OMEGA_CCL_PART_WEAPON]) {
    case OMEGA_CCL_WP_PIERCING:
    case OMEGA_CCL_WP_EXPLOSIVE:
    case OMEGA_CCL_WP_HEAT:
    case OMEGA_CCL_WP_NUKE:
        curtnk->vm.cooldown = OMEGA_CCL_CY_SHELL;
        kind = OMEGA_CCL_SH_SHELL;
        break;
    case OMEGA_CCL_WP_LASER:
    case OMEGA_CCL_WP_TURBOLASER:
        curtnk->vm.cooldown = OMEGA_CCL_CY_BEAM;
        kind = OMEGA_CCL_SH_BEAM;
        break;
    case OMEGA_CCL_WP_GAUSS:
    case OMEGA_CCL_WP_PLASMA:
        curtnk->vm.cooldown = OMEGA_CCL_CY_GAUSS;
        kind = (int16_t)(curtnk->vm.parts[OMEGA_CCL_PART_WEAPON] -
                         (OMEGA_CCL_WP_GAUSS - OMEGA_CCL_SH_GAUSS));
        break;
    }
    /*
     * The line starts on the tank's OWN square, read directly out of
     * registers 23 and 22 (0x2B0EE, 0x2B100) rather than through INVGet().
     * The two (int8_t) casts are INERT -- a square is 0..63, so the sign can
     * never be set -- and are here only because the image reads the bytes
     * with `moveb / extw'; this is the same inertness scnlock()'s reads of
     * the same two registers have.
     */
    sr = r = (int16_t)(int8_t)
        curtnk->vm.system_variables[OMEGA_CCL_SYS_TANK_Y];
    sc = c = (int16_t)(int8_t)
        curtnk->vm.system_variables[OMEGA_CCL_SYS_TANK_X];
    omega_fldclip(&row, &col);
    for (i = 0; i < OMEGA_CCL_FIRE_RANGE; i++) {
        omega_stpline(sr, sc, &r, &c, row, col);
        /* The (int8_t) here is INERT too: `t & FM_TANK' answers the same
           either way, and the terrtyp[] index is masked back to a byte. */
        t = (int16_t)(int8_t)simulation->field.cell[r][c];
        /*
         * The ST source writes the second test `(BYTE)(t = terrtyp[t]) >=
         * TT_DEBRIS', and the cast is load-bearing THERE -- it is the second
         * ext.w, and dofire.c is two bytes shorter without it.  It makes no
         * numeric difference on either platform, because a terrain class is
         * 0..6; what matters here is only that `t' keeps the RAW cell byte
         * when FM_TANK short-circuits the `||', and the terrain class when it
         * does not.  Both readings are used again after the loop.
         */
        if ((t & OMEGA_FM_TANK) != 0 ||
            (t = (int16_t)omega_terrtyp((uint8_t)t)) >= OMEGA_TT_DEBRIS) {
            break;
        }
    }
    if (simulation->draw_shot != NULL) {
        simulation->draw_shot(simulation->draw_shot_context,
                              (int16_t)curtnk->index, r, c, kind);
    }
    if ((t & OMEGA_FM_TANK) != 0) {
        omega_hittnk(simulation, curtnk, r, c);
    } else {
        omega_hitfld(simulation, r, c);
    }
}

/*
 * THE SEVEN FIRE STATEMENTS -- recon/omega/fireops.c, optab slots 3, 30, 53,
 * 90, 91, 92 and 99.  Each is the whole handler: there is no test, no charge
 * and no register write in any of them, because dofire() owns all of that.
 *
 * The four stored-square forms are three instructions and a call each, and
 * the Macintosh shape is the same in all four -- `moveal %a5@(-780),%a0' for
 * curtnk, `moveb %a0@(70 + X),%d0 / extw / movew %d0,%sp@-' for the column,
 * the same again for the row, then `jsr %pc@(0x2B04C) / addql #4,%sp'.  The
 * X register is pushed first and so arrives as the SECOND parameter; 68000 C
 * pushes right to left, so the last push is parameter one, and dofire's own
 * body fixes parameter one as the row (`asll #6' on fp@(8) at 0x2B146).
 *
 *   firobj  0x2B30C  offsets 75, 76   = registers  5,  6  (OBJ)
 *   firetnk 0x2B3A0  offsets 79, 80   = registers  9, 10  (ENEMY)
 *   firobs  0x2B32C  offsets 83, 84   = registers 13, 14  (OBSTACLE)
 *   firehq  0x2B2EC  offsets 112, 113 = registers 42, 43  (ENEMYHQ)
 *
 * The register reads are DIRECT, not INVGet()s -- the handlers never load the
 * accessor's jump-table entry -- and sign-extended with `extw'.  That cast is
 * INERT in all four: a scanned square is 0..63 and INVSet's clamp is 0..100,
 * so the sign bit cannot be set.  It is here because the image reads the
 * bytes that way, which is the same inertness dofire()'s own reads of
 * registers 23 and 22 have.
 */
void omega_firobj(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    omega_dofire(simulation, curtnk,
                 (int16_t)(int8_t)
                     curtnk->vm.system_variables[OMEGA_CCL_SYS_OBJECT_Y],
                 (int16_t)(int8_t)
                     curtnk->vm.system_variables[OMEGA_CCL_SYS_OBJECT_X]);
}

void omega_firetnk(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    omega_dofire(simulation, curtnk,
                 (int16_t)(int8_t)
                     curtnk->vm.system_variables[OMEGA_CCL_SYS_ENEMY_Y],
                 (int16_t)(int8_t)
                     curtnk->vm.system_variables[OMEGA_CCL_SYS_ENEMY_X]);
}

void omega_firobs(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    omega_dofire(simulation, curtnk,
                 (int16_t)(int8_t)
                     curtnk->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_Y],
                 (int16_t)(int8_t)
                     curtnk->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_X]);
}

void omega_firehq(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    omega_dofire(simulation, curtnk,
                 (int16_t)(int8_t)
                     curtnk->vm.system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y],
                 (int16_t)(int8_t)
                     curtnk->vm.system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X]);
}

/*
 * The two direction forms, which have no stored square and build one.  The
 * Macintosh firetdr (0x2B3C0) is the shape of both:
 *
 *   0x2B3C4  moveb %a0@(89),%d0 / extw / extl / addl %d0,%d0
 *            -- register 19, the hull heading, doubled for a WORD index
 *   0x2B3CE  lea %a5@(-772),%a0 / addal %d0,%a0 / movew %a0@,%d0
 *            -- simdrow[dir]
 *   0x2B3D6  lslw #2,%d0                       -- * 4
 *   0x2B3DC  moveb %a0@(93),%d1 / extw / addw %d0,%d1
 *            -- + register 23, the tank's row, in 16-bit signed arithmetic
 *   0x2B3E4  the same again from A5 -756 (simdcol) against register 22
 *   0x2B408  movew %d2,%sp@- / movew %d1,%sp@- / jsr %pc@(0x2B04C)
 *            -- the column pushed first, so the ROW is parameter one
 *
 * firscn (0x2B34C) is instruction for instruction the same with offset 71 --
 * register 1, the scanner head -- in place of 89.  That is the whole
 * difference between the two statements.
 *
 * The `* 4' is a literal of fireops.c's own and not dofire's walk cap,
 * although the two numbers agree: the statement aims at the far edge of
 * weapon range and the walk then takes exactly four steps to get there.  (On
 * the ST it is also the line that needed `-@mulglob' widened, because
 * Alcyon rewrites a multiply by four into a shift before the flag's own
 * guard is reached -- `lslw #2' is what the Macintosh compiler emitted too.)
 *
 * NOTHING CLAMPS THE SQUARE, and the honest version of that observation is
 * that it is INERT.  A tank on row 2 firing North builds row -2, and dofire's
 * fldclip() pulls it to 0 -- but fldclip clamps each axis to 0..MAPLAST,
 * which is exactly what setdest() does to a MOVE destination, so a clamp here
 * would be indistinguishable from no clamp.  No test can separate the two
 * spellings.  What IS observable, and what the tests pin, is that there is no
 * REFUSAL: a FIRE along a heading that leaves the board still fires, at the
 * edge square, and pays in full.
 */
void omega_firscn(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    int16_t dir = (int16_t)(int8_t)
        curtnk->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION];

    omega_dofire(simulation, curtnk,
                 (int16_t)(omega_ccl_simdrow(dir) * 4 +
                           (int16_t)(int8_t)curtnk->vm
                               .system_variables[OMEGA_CCL_SYS_TANK_Y]),
                 (int16_t)(omega_ccl_simdcol(dir) * 4 +
                           (int16_t)(int8_t)curtnk->vm
                               .system_variables[OMEGA_CCL_SYS_TANK_X]));
}

void omega_firetdr(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    int16_t dir = (int16_t)(int8_t)
        curtnk->vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION];

    omega_dofire(simulation, curtnk,
                 (int16_t)(omega_ccl_simdrow(dir) * 4 +
                           (int16_t)(int8_t)curtnk->vm
                               .system_variables[OMEGA_CCL_SYS_TANK_Y]),
                 (int16_t)(omega_ccl_simdcol(dir) * 4 +
                           (int16_t)(int8_t)curtnk->vm
                               .system_variables[OMEGA_CCL_SYS_TANK_X]));
}

/*
 * FIRE WEAPON AT <n> <n> -- optab slot 53, Macintosh 0x2B414.
 *
 * THE OPERAND ORDER, settled from the instruction stream and not from the ST
 * alone.  The whole function is seven instructions:
 *
 *   0x2B414  linkw %fp,#-2            one word of frame: the ST's `x'
 *   0x2B418  jsr %pc@(0x2A1E8)        opval() -- the FIRST operand
 *   0x2B41C  movew %d0,%fp@(-2)       parked in the temp
 *   0x2B420  jsr %pc@(0x2A1E8)        opval() -- the SECOND operand, in d0
 *   0x2B424  movew %fp@(-2),%sp@-     the temp pushed FIRST
 *   0x2B428  movew %d0,%sp@-          the second operand pushed LAST
 *   0x2B42A  jsr %pc@(0x2B04C)        dofire(...)
 *
 * The last push is the lowest stack address and so is parameter one, which
 * dofire's body fixes as the ROW (fp@(8), the operand of the `asll #6' that
 * indexes fldmap at 0x2B146).  So the SECOND operand fetched is the row and
 * the FIRST is the column: the statement reads AT <x> <y>, and dofire takes
 * (row, column).  That is exactly what the temp in the ST source is for --
 * `x = opval(); dofire(opval(), x);' -- and it is why the original needs one:
 * C does not order the evaluation of two arguments, so the fetches have to be
 * sequenced by hand.
 *
 * CROSS-CHECKED against GET DISTANCE TO <n> <n> (0x2B434), the statement next
 * to it in both binaries and the one already reconstructed here: it parks its
 * first operand in fp@(-2) as well, subtracts the SECOND from register 23
 * (the row, at 0x2B448) and the first from register 22 (the column, at
 * 0x2B45C).  Two statements, one convention, read off two instruction
 * streams: the first operand of an <x> <y> pair is the column.
 *
 * test_firexy_fetches_the_column_first fails if the two are swapped.
 */
OmegaCclResult omega_firexy(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    uint16_t x;
    uint16_t y;
    OmegaCclResult result = omega_ccl_read_operand(&curtnk->vm, &x);

    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = omega_ccl_read_operand(&curtnk->vm, &y);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    omega_dofire(simulation, curtnk, (int16_t)y, (int16_t)x);
    return OMEGA_CCL_OK;
}

/* ------------------------------------------------------------------ */
/* The sweep engine and the six scan statements.                       */
/* ------------------------------------------------------------------ */

/*
 * rdscan() -- recon/omega/rdscan.c, Macintosh 0x26E16.  The original is three
 * lines: point the global at the pool, read 1024 bytes, answer whether that
 * many arrived.  The read happens FIRST and the length is only then checked,
 * so a short file leaves the table part-written; that is reproduced, which is
 * why this cannot be written as a read-into-a-temporary.
 */
bool omega_rdscan(OmegaSimulation *simulation, const char *path)
{
    FILE *file = fopen(path, "rb");
    size_t read;

    if (file == NULL) {
        return false;
    }
    read = fread(simulation->scantbl, 1, sizeof(simulation->scantbl), file);
    (void)fclose(file);
    return read == sizeof(simulation->scantbl);
}

/*
 * The two reads of scantbl[], both HOST ADAPTATIONS of a bound the original
 * does not have: it holds a pointer and indexes it with whatever the register
 * file and the file's own bytes say.
 *
 * Neither bound can be reached in play.  The header index is
 * `(R_SCANANGLE << 4) + (dir << 1)' and batlset writes 1..4 into R_SCANANGLE
 * (0x2D1CA, 0x2D1E4) while every writer of a heading masks it with 7, so the
 * worst case is 4 * 16 + 7 * 2 = 78 and the forty-word header is 80 bytes
 * long.  The ray cursor is bounded by the shipped file, whose longest stream
 * ends well inside the first 700 bytes and whose every stream restarts with
 * an 0x8n byte rather than running on.  Out of range answers 0 here, which is
 * the same adaptation terrtyp[] and the part tables make.
 *
 * `p' and `base' are byte OFFSETS where the original has pointers.  That is
 * only so the bound above has something to test; the arithmetic is identical.
 */
static int16_t scantbl_byte(const OmegaSimulation *simulation, int32_t offset)
{
    if (offset < 0 || offset >= (int32_t)OMEGA_SCANTBL_SIZE) {
        return 0;
    }
    /* `moveb %a0@,%d0 / extw %d0' (0x2ACB8 and the three after it): the
       deltas are SIGNED bytes, which is what lets a ray run north or west. */
    return (int16_t)(int8_t)simulation->scantbl[offset];
}

static int16_t scantbl_word(const OmegaSimulation *simulation, int32_t offset)
{
    if (offset < 0 || offset + 1 >= (int32_t)OMEGA_SCANTBL_SIZE) {
        return 0;
    }
    /* `moveaw %a0@,%a0' (0x2AC6E) -- big-endian and sign-extended.  Every
       offset in the shipped file is 0..611, so the sign is inert. */
    return (int16_t)(uint16_t)(((uint16_t)simulation->scantbl[offset] << 8) |
                               simulation->scantbl[offset + 1]);
}

OmegaCclResult omega_doscan(OmegaSimulation *simulation, OmegaSimTank *curtnk,
                            int16_t what, int16_t lastreg)
{
    int16_t sr;
    int16_t sc;
    int16_t r;
    int16_t c;
    int16_t r1;
    int16_t c1;
    int16_t r2;
    int16_t c2;
    int16_t range;
    int16_t dir;
    int16_t n;
    int16_t t;
    int32_t base;
    int32_t p;

    /* A direct byte store (0x2AB0E), not an INVSet(): nothing clamps `what'. */
    curtnk->vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = (uint8_t)what;
    if (what >= OMEGA_SK_OBSDIR) {
        curtnk->vm.cooldown = OMEGA_CCL_CY_DETECT;
    } else {
        curtnk->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = 0;
        curtnk->vm.cooldown = OMEGA_CCL_CY_SCAN;
    }
    /*
     * THE ASYMMETRY (0x2AB3A).  Every kind but SK_HQ clears all four
     * registers of its block; an HQ scan clears only the lower three, because
     * register 45 is RANDOMNUM and does not belong to it.  See the header.
     */
    if (what != OMEGA_SK_HQ) {
        curtnk->vm.system_variables[lastreg] = 0;
    }
    curtnk->vm.system_variables[lastreg - 1] = 0;
    curtnk->vm.system_variables[lastreg - 2] = 0;
    curtnk->vm.system_variables[lastreg - 3] = 0;
    /*
     * `simcur == curtank && what < SK_OBSDIR' (0x2AB72): the view only
     * follows one tank, and a DETECT does not scroll it.  The original reads
     * curtank as a BYTE and sign-extends it before the comparison; the host's
     * two unsigned indices make that inert.
     */
    if (curtnk->index == simulation->curtank && what < OMEGA_SK_OBSDIR) {
        simulation->del_row = simulation->del_col = 0;
    }
    /* ONE charge, and it is spent before every refusal below. */
    omega_ccl_use_fuel(&curtnk->vm);
    dir = (int16_t)(int8_t)
        curtnk->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION];
    if (what >= OMEGA_SK_OBSDIR) {
        if (what == OMEGA_SK_OBSDIR) {
            uint16_t operand;
            OmegaCclResult result =
                omega_ccl_read_operand(&curtnk->vm, &operand);

            if (result != OMEGA_CCL_OK) {
                return result;
            }
            dir = (int16_t)(operand & 7u);
        } else if (what == OMEGA_SK_OBSTANK) {
            dir = (int16_t)(int8_t)
                curtnk->vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION];
        }
        /* Angle row 0 and three rays, whatever the scanner is or is not. */
        range = 0;
        n = 3;
    } else {
        /*
         * The three refusals, and all three are a SCAN's alone.  The damage
         * test is signed, as `cmpib #100 / bge' is; that cast is INERT for
         * the same reason dofire()'s is -- INVSet() and tnkhurt() keep a
         * damage register inside 0..100.
         */
        if ((int8_t)curtnk->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] >=
                OMEGA_CCL_DAMAGE_MAX ||
            !curtnk->vm.parts[OMEGA_CCL_PART_SCANNER] ||
            !curtnk->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL]) {
            return OMEGA_CCL_OK;
        }
        range = (int16_t)(int8_t)
            curtnk->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE];
        n = (int16_t)(int8_t)
            curtnk->vm.system_variables[OMEGA_CCL_SYS_SCAN_RANGE];
        /*
         * The shield halves the count and a diagonal doubles it, in that
         * order, so the two cancel.  `n = n >> 1' is the image's `asrw'
         * (0x2AC2E) -- arithmetic, and inert, because INVSet keeps the
         * register at 0..100.  The diagonal test is `btst #0' on the low
         * byte of the heading (0x2AC32), which is commons.h's DIR_DIAG.
         */
        if (curtnk->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP]) {
            n = (int16_t)(n >> 1);
        }
        if (dir & 1) {
            n = (int16_t)(n << 1);
        }
    }
    /*
     * tnkrot(simcur, dir) at 0x2AC46 and drwstep(simcur) at 0x2AC50 -- jump
     * table entries 102 and 78, 0x5B42 and 0x5CE4, both in CODE 2 and both
     * animation.  The drawing is a seam here, as every other repaint in this
     * directory is, but tnkrot's own closing line is not: it is
     * `INVSet(tank, 62, dir)' (0x5BE2), OUTSIDE the `is it on screen and is
     * it not already facing that way' guard, so it happens on every sweep.
     * The INVSet is reproduced; its 0..100 clamp is inert on a 0..7 heading.
     *
     * The turn-scanner sink is deliberately NOT used: its contract is a host
     * VETO on the write of R_SCANDIR (see turn_scanner() in ccl_vm.c), and
     * this write is of R_DRAWDIR and is not vetoable.
     */
    omega_invset(simulation, (int16_t)curtnk->index, OMEGA_CCL_SYS_DRAW_DIR,
                 dir);
    base = p = 80 + scantbl_word(simulation, ((int32_t)range << 4) +
                                                 ((int32_t)dir << 1));
    /*
     * The near end of the ray and the walk cursor start on the tank's own
     * square, read DIRECTLY out of registers 23 and 22 (0x2AC84, 0x2AC9A).
     * The ST writes `sr = r1 = (BYTE)(r2 = ...)', one ext.w feeding all
     * three; the casts are inert, a square being 0..63.
     */
    sr = r1 = r2 = (int16_t)(int8_t)
        curtnk->vm.system_variables[OMEGA_CCL_SYS_TANK_Y];
    sc = c1 = c2 = (int16_t)(int8_t)
        curtnk->vm.system_variables[OMEGA_CCL_SYS_TANK_X];
    while (--n >= 0) {
        t = scantbl_byte(simulation, p++);
        /*
         * `(t & 240) == 128' -- the restart marker (0x2ACC0).  It is an
         * EQUALITY on the whole high nibble, so only 0x80..0x8F restart and
         * every other negative delta is a delta.  The new cursor is `base +
         * (t & 15)', inside the ray's own stream, and the record is then read
         * from there; a 0x80 restarts the stream from its beginning, which is
         * how a scan longer than its fan keeps sweeping it.
         */
        if ((t & 240) == 128) {
            p = base + (t & 15);
            t = scantbl_byte(simulation, p++);
        }
        r1 = (int16_t)(r1 + t);
        c1 = (int16_t)(c1 + scantbl_byte(simulation, p++));
        r2 = (int16_t)(r2 + scantbl_byte(simulation, p++));
        c2 = (int16_t)(c2 + scantbl_byte(simulation, p++));
        /*
         * Both ends onto the board, each axis independently (0x2AD32,
         * 0x2AD40) -- which is why a ray that leaves the map is walked along
         * the edge instead of being dropped, and which is what keeps the
         * fldmap[] index below in range.
         *
         * NEITHER CALL CAN BE REVERT-CHECKED HERE, and they are not inert.
         * On the board the clip changes nothing: a ray with one end off an
         * edge still passes through that edge's square on its way to the
         * other end, so the set of ON-BOARD squares walked is the same.  The
         * only states that tell clipped from unclipped apart are ones where
         * the walk reads fldmap[] out of bounds -- which the 68000 does
         * harmlessly and a C host may not do at all.  Dropping either call
         * leaves the suite passing; it also makes the read below undefined.
         */
        omega_fldclip(&r1, &c1);
        omega_fldclip(&r2, &c2);
        r = r1;
        c = c1;
        for (;;) { /* `while ((BYTE) -1)', the same shape as cansee()'s */
            t = (int16_t)(int8_t)simulation->field.cell[r][c];
            if ((t & OMEGA_FM_TANK) != 0) {
                /*
                 * A tank's square is a tank and nothing else: the terrain
                 * under it is never looked at, and an HQ scan skips the
                 * square outright (0x2AD74), so a headquarters with a tank
                 * standing on it cannot be found.
                 */
                if (what != OMEGA_SK_HQ) {
                    t = omega_tnkhere(simulation, r, c);
                    if (t >= 0 && t != (int16_t)curtnk->index) {
                        /*
                         * `!simcpu.tkteams[simcur]' (0x2ADB4) is the RAW
                         * roster byte, whose high nibble is the tank's place
                         * in its team, where the two comparisons after it are
                         * the MASKED form (`andiw #15' at 0x2ADC4 and
                         * 0x2ADD4), which is TEAMOF().  The scanning revision
                         * recorded this as a limit of evidence because the
                         * reconstruction had only the decoded nibble; the raw
                         * byte is in as of the series revision, so the first
                         * half is now the raw byte and the two halves really
                         * can differ -- savesim() is what makes them, and a
                         * tank whose place was renumbered is still seen as
                         * "has a team" here even if its team were cleared
                         * afterwards.
                         */
                        if (what >= OMEGA_SK_OBSDIR ||
                            !simulation->tkteams[curtnk->index] ||
                            simulation->tanks[t].team != curtnk->team) {
                            if (what != OMEGA_SK_ENEMY ||
                                omega_cansee(&simulation->field, sr, sc, r,
                                             c)) {
                                curtnk->vm.system_variables[lastreg] =
                                    (uint8_t)(what >= OMEGA_SK_OBSDIR
                                                  ? OMEGA_OB_TANK
                                                  : t + OMEGA_FT_TANK);
                                goto found;
                            }
                        }
                    }
                }
            /*
             * INERT BY CONSTRUCTION, and the image has it anyway: the switch
             * below has no arm for SK_ENEMY -- its table's case-2
             * displacement points at the default (0x2AE4E) -- so `what == 2'
             * reaches the step either way.  Written as the ST writes it; no
             * test can tell the two apart, and removing it changes nothing.
             */
            } else if (what != OMEGA_SK_ENEMY) {
                /*
                 * The switch at 0x2AE42, whose inline table (0x2AE46) has
                 * bounds 1..6, a default and six displacements: case 2 points
                 * at the default -- it is already excluded above -- and cases
                 * 4, 5 and 6 all point at ONE arm, which is the ST's
                 * three-label fall-through.  The default arm is the step
                 * below, which is what `default: break' is here.
                 */
                switch (what) {
                case OMEGA_SK_OBJECT:
                    t = (int16_t)omega_terrtyp((uint8_t)t);
                    if (t >= OMEGA_TT_DEBRIS) {
                        curtnk->vm.system_variables[lastreg] = (uint8_t)t;
                        goto found;
                    }
                    break;
                case OMEGA_SK_HQ:
                    /*
                     * The RAW terrain code, not its class (0x2AE84): TR_HQ
                     * is class TT_HOUSE and TR_HQRUIN class TT_DEBRIS, both
                     * of them answers for the other kinds, so only an
                     * equality on 83 picks out a STANDING headquarters.
                     * A tank with a team must find the
                     * ENEMY's: `2 - TEAMOF(simcur)' indexes the two start
                     * squares, so team 1 looks at index 1 and team 2 at index
                     * 0.  A tank with no team takes any HQ it meets.
                     */
                    if (t == OMEGA_TR_HQ) {
                        t = (int16_t)curtnk->team;
                        if (!t ||
                            ((int16_t)(int8_t)simulation->start_y[2 - t] == r &&
                             (int16_t)(int8_t)simulation->start_x[2 - t] == c)) {
                            if (omega_cansee(&simulation->field, sr, sc, r,
                                             c)) {
                                /* Nothing is stored: 44/43/42 are written
                                   below and 45 is not this block's. */
                                goto found;
                            }
                        }
                    }
                    break;
                case OMEGA_SK_OBSDIR:
                case OMEGA_SK_OBSTANK:
                case OMEGA_SK_OBSSCAN:
                    /* TT_WATER and up, so water obstructs a DETECT even
                       though it blocks neither sight nor a shot. */
                    t = (int16_t)omega_terrtyp((uint8_t)t);
                    if (t >= OMEGA_TT_WATER) {
                        curtnk->vm.system_variables[lastreg] = (uint8_t)t;
                        goto found;
                    }
                    break;
                default:
                    break;
                }
            }
            /*
             * One square along the ray (0x2AF1C): the row first, and only
             * when the row has arrived does an arrived column end the walk.
             * The column is stepped after the row on every pass, so a
             * diagonal ray moves diagonally.
             *
             * WHICH AXIS GOES FIRST IS INERT, and is named as such: both axes
             * are stepped on every pass and the loop leaves only when BOTH
             * have arrived, so writing the column pair first gives the same
             * squares in the same order.  Reversing it leaves the suite
             * passing.  The ORDER OF THE TWO TESTS inside each pair is not
             * inert -- `else if (c == c2) break' against a plain `else
             * break' is what lets a horizontal ray finish its column, which
             * test_the_sweep_stops_when_both_ends_leave_the_map pins.
             */
            if (r < r2) {
                r++;
            } else if (r > r2) {
                r--;
            } else if (c == c2) {
                break;
            }
            if (c < c2) {
                c++;
            } else if (c > c2) {
                c--;
            }
        }
        /*
         * Give up when BOTH ends of the ray have run off the SAME edge
         * (0x2AF6C).  Either end still on the board keeps the sweep going,
         * which is what lets a wide fan carry on past a corner.
         */
        if ((!r1 && !r2) || (!c1 && !c2) ||
            (r1 >= OMEGA_MAP_LAST && r2 >= OMEGA_MAP_LAST) ||
            (c1 >= OMEGA_MAP_LAST && c2 >= OMEGA_MAP_LAST)) {
            break;
        }
    }
    return OMEGA_CCL_OK;
    /*
     * The image's own `braw 0x2AFBC' from six places inside two nested loops;
     * written as the ST writes it, because nothing else reproduces "the first
     * square that answers ends the WHOLE sweep, not just this ray".
     */
found:
    {
        /* max(abs(sr - r), abs(sc - c)) -- the library's two WORD routines,
           jump-table entries 386 and 365 (0x14DC2 and 0x14DE4), reached as
           `jsr %a5@(3122)' and `jsr %a5@(2954)'.  The distance is a square
           count, not a diagonal: a tank four rows and one column away is at
           range four. */
        int16_t dr = (int16_t)(sr - r);
        int16_t dc = (int16_t)(sc - c);

        if (dr < 0) {
            dr = (int16_t)-dr;
        }
        if (dc < 0) {
            dc = (int16_t)-dc;
        }
        curtnk->vm.system_variables[lastreg - 1] =
            (uint8_t)(dr < dc ? dc : dr);
    }
    /* Direct stores again (0x2B008, 0x2B016), and the ROW goes above the
       column: lastreg - 2 is Y and lastreg - 3 is X. */
    curtnk->vm.system_variables[lastreg - 2] = (uint8_t)r;
    curtnk->vm.system_variables[lastreg - 3] = (uint8_t)c;
    if (curtnk->index == simulation->curtank && what < OMEGA_SK_OBSDIR) {
        simulation->del_row = (int16_t)(r - sr);
        simulation->del_col = (int16_t)(c - sc);
    }
    return OMEGA_CCL_OK;
}

/*
 * THE SIX SCAN STATEMENTS.  Two pushes and a call each, and the image agrees
 * that is all they are: the three DETECT forms have no `link' at all
 * (0x2B2BC, 0x2B2CC, 0x2B2DC) and neither do the three SCAN forms (0x2C5F2,
 * 0x2C602, 0x2C612) -- the Macintosh compiler left the frame out where the
 * ST's gave each of the three SCAN wrappers a `link a6,#0'.  Code generation,
 * not behaviour.
 */
void omega_scnobj(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    /* Cannot fail: only SK_OBSDIR reads an operand. */
    (void)omega_doscan(simulation, curtnk, OMEGA_SK_OBJECT,
                       OMEGA_CCL_SYS_OBJECT_TYPE);
}

void omega_scnenm(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    (void)omega_doscan(simulation, curtnk, OMEGA_SK_ENEMY,
                       OMEGA_CCL_SYS_ENEMY_TYPE);
}

void omega_scnehq(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    (void)omega_doscan(simulation, curtnk, OMEGA_SK_HQ,
                       OMEGA_CCL_SYS_RANDOM_NUMBER);
}

OmegaCclResult omega_detobs(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    return omega_doscan(simulation, curtnk, OMEGA_SK_OBSDIR,
                        OMEGA_CCL_SYS_OBSTACLE_TYPE);
}

void omega_dettnk(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    (void)omega_doscan(simulation, curtnk, OMEGA_SK_OBSTANK,
                       OMEGA_CCL_SYS_OBSTACLE_TYPE);
}

void omega_detscn(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    (void)omega_doscan(simulation, curtnk, OMEGA_SK_OBSSCAN,
                       OMEGA_CCL_SYS_OBSTACLE_TYPE);
}

/*
 * "Being scanned" IS A SEARCH, NOT A FLAG, and nothing marks the tank that is
 * being watched.  Both statements walk the whole roster and ask every tank
 * what its own scanner is locked on -- `INVGet(i, R_SCANLOCK)', jump-table
 * entry 131 -- and a hit is any NON-ZERO lock word whose FT_WHO nibble is our
 * number.  The high nibble, the mode, is never looked at, so an object lock
 * counts as much as an enemy lock; nor is the watcher's own scanner asked
 * about, so a tank whose scanner has since been wrecked is still watching as
 * far as these two are concerned.  A tank locked on ITSELF would answer TRUE
 * to both.
 *
 * THE LISTENER GATES THE ANSWER, NOT THE LOCK.  `tstb %a0@(18)' is
 * tr_spcl[SI_LISTENER], and without the item neither statement searches at
 * all: scanned() hands over the `found' it initialised to 0 and notscan()
 * the 0 it assigns in the other arm of its `if'.  So a tank with no Listener
 * is told neither that it is being scanned NOR that it is not, which is
 * exactly what a detector is -- and recon/omega/simthen.c records that the
 * IBM port gets slot 9 wrong here, answering TRUE where these bytes answer
 * FALSE.  The two statements are therefore NOT each other's negation on a
 * tank that cannot hear.
 *
 *   slot 34  0x2BC96  scanned  IF TANK IS BEING SCANNED      (`linkw #-6')
 *   slot  9  0x2B93C  notscan  IF TANK IS NOT BEING SCANNED  (`linkw #-6')
 *
 * = recon/omega/ifscan.c `scanned' (ST 0x1a634) and recon/omega/simthen.c
 * `notscan' (ST 0x1a12c).  The two differ only in where `found' is set: at
 * 0x2BC9A scanned clears it before the item test and sets it to -1 on a hit
 * (0x2BCD0), while at 0x2B950 notscan sets it to -1 BEFORE the loop and
 * clears it on a hit (0x2B97E).  Both then `moveb %fp@(-5),%d0 / extw' and
 * call simthen (0x2B572), and both break out of the loop on the first hit
 * (`bras' past the increment at 0x2BCD6 and 0x2B982).
 *
 * `found' is a BYTE at fp@(-5) in a six-byte frame -- c068 -c packing, which
 * recon/omega/ifscan.c measured -- and the value written is -1, not 1.  That
 * is INERT here: simthen takes a BYTE and tests it for zero, so any non-zero
 * value takes the branch.  It is written as the image writes it.
 */
static bool a_lock_names_us(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    int16_t i;
    int16_t lock;

    for (i = 0; i < (int16_t)simulation->tank_count; i++) {
        lock = omega_invget(simulation, i, OMEGA_CCL_SYS_SCAN_LOCK);
        if (lock && (lock & OMEGA_FT_WHO) == (int16_t)curtnk->index) {
            return true;
        }
    }
    return false;
}

OmegaCclResult omega_scanned(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    int8_t found = 0;

    if (curtnk->vm.specials[OMEGA_CCL_SPECIAL_LISTENER]) {
        if (a_lock_names_us(simulation, curtnk)) {
            found = (int8_t)-1;
        }
    }
    return omega_ccl_if_then(&curtnk->vm, found != 0);
}

OmegaCclResult omega_notscan(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    int8_t found;

    if (!curtnk->vm.specials[OMEGA_CCL_SPECIAL_LISTENER]) {
        found = 0;
    } else {
        found = (int8_t)-1;
        if (a_lock_names_us(simulation, curtnk)) {
            found = 0;
        }
    }
    return omega_ccl_if_then(&curtnk->vm, found != 0);
}

/*
 * jamscan() -- JAM SCANNER SIGNAL, optab slot 33, Macintosh
 * 0x2BEE0..0x2BF46 (104 bytes, one `linkw %fp,#-2' frame) =
 * recon/omega/jamscan.c `jamscan' (ST 0x1a982):
 *
 *   0x2BEE4  jsr %pc@(0x2A3C6) -- usefuel(), the FIRST instruction after the
 *            link and AHEAD of the load of curtnk at 0x2BEE8
 *   0x2BEEC  tstb %a0@(19) / beqw -- tr_spcl[SI_JAMMER], the Jammer
 *   0x2BEFA  INVGet(i, R_SCANLOCK) -- jsr %a5@(1082), entry 131 = 0x83AC
 *   0x2BF08  andiw #15 / cmpw %a5@(-782) -- (lock & FT_WHO) == simcur
 *   0x2BF12  INVSet(i, R_SCANLOCK, 0) -- jsr %a5@(1058), entry 128 = 0x8410
 *   0x2BF26  moveb %a5@(-2176),%d0 / extw / cmpw -- numtank, a BYTE
 *   0x2BF36  clrb %a0@(129) -- its OWN tr_reg[R_SCANLOCK], DIRECTLY
 *   0x2BF40  moveb #8,%a0@(68) -- tr_wait = CY_JAM
 *
 * THE FUEL IS PAID AHEAD OF THE JAMMER TEST, so a tank with no Jammer still
 * burns it and gets nothing -- the same order lokscan, lowshld and raishld
 * have, and the jsr's position before the first `moveal' is what proves it.
 *
 * WHAT IT CLEARS IS OTHER TANKS' LOCKS, not its own view of them.  There is
 * no jamming state anywhere: the statement reaches into every tank whose
 * lock word names US in its low nibble and writes a zero over it, so the
 * effect is permanent until that tank locks again.  Any mode counts, as in
 * the two IF statements, and a NON-locked tank is reached too whenever
 * `simcur' is 0 -- a clear lock word masks to 0, which equals tank 0's own
 * number, so TANK 0 JAMMING CLEARS EVERY CLEAR LOCK WORD ON THE ROSTER.
 * That is a write of 0 over 0 and so unobservable; it is named because the
 * mask-then-compare is the original's and a "lock != 0" guard would be a
 * different program.
 *
 * It then drops its OWN lock -- the jammer cannot see through its own noise
 * -- and that one goes in directly, not through INVSet, while the roster's
 * go through INVSet.  Both store 0, so the clamp cannot separate them; the
 * distinction is the image's.
 */
void omega_jamscan(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    int16_t i;

    omega_ccl_use_fuel(&curtnk->vm);
    if (curtnk->vm.specials[OMEGA_CCL_SPECIAL_JAMMER]) {
        for (i = 0; i < (int16_t)simulation->tank_count; i++) {
            if ((omega_invget(simulation, i, OMEGA_CCL_SYS_SCAN_LOCK) &
                 OMEGA_FT_WHO) == (int16_t)curtnk->index) {
                omega_invset(simulation, i, OMEGA_CCL_SYS_SCAN_LOCK, 0);
            }
        }
        curtnk->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = 0;
        curtnk->vm.cooldown = OMEGA_CCL_CY_JAM;
    }
}

/*
 * launscn() -- LAUNCH <the> REMOTE <the> SCANNER, optab slot 35, Macintosh
 * 0x2BF48..0x2C11E (470 bytes, one `linkw %fp,#-16' frame) =
 * recon/omega/launscn.c `launscn' (ST 0x1aa02).  The frame's eight words are
 * dx at -2, dy at -4, dist at -6, i at -8, x at -10, y at -12, best at -14
 * and tank at -16:
 *
 *   0x2BF4C  jsr %pc@(0x2A3C6) -- usefuel(), before every test
 *   0x2BF54  tstb %a0@(20) / beqw -- tr_spcl[SI_LAUNCHER], the Launcher
 *   0x2BF60  tstb %a0@(108) / beqw -- tr_reg[R_REMOTESLEFT], one must be left
 *   0x2BF6C  moveb / extw / subqw #1 / moveb -- the count goes down by one
 *   0x2BF7C  clrw -12, -10, -14, -16 -- y, x, best, tank, in that order,
 *            which is the chain `tank = best = x = y = 0' right to left
 *   0x2BF94  INVGet(i, R_ISDEAD) / tstw / bnew -- the candidate is alive
 *   0x2BFA8  cmpw %a5@(-782) / beqw -- and is not us
 *   0x2BFB4  tkteams[i] (A5 -2037) zero, or its nibble unequal to ours
 *   0x2BFE6  dx = abs(INVGet(i, 22) - tr_reg[22]) -- abs is entry 365
 *   0x2C00C  dy = abs(INVGet(i, 23) - tr_reg[23])
 *   0x2C032  dist = max(dx, dy) -- entry 386, dx pushed LAST so it is the
 *            first argument
 *   0x2C044  cmpw %fp@(-14) / blt, then tstw %fp@(-14) / bne -- `dist < best
 *            || best == 0', in that order
 *   0x2C054  tank = i, best = dist, x = INVGet(tank, 22), y = INVGet(tank, 23)
 *   0x2C096  tr_reg[R_SCANMODE] = SK_ENEMY (offset 133)
 *   0x2C0A4  tr_wait = CY_REMOTE
 *   0x2C0AE  tr_reg[R_ENEMYX] = x, tr_reg[R_ENEMYY] = y (offsets 79, 80)
 *   0x2C0BE  simcur == curtank, and only then delrow = y - tr_reg[23]
 *            (A5 -836) and delcol = x - tr_reg[22] (A5 -834), in that order
 *   0x2C0F6  tr_reg[R_ENEMYDIST] = best (offset 81)
 *   0x2C118  tr_reg[R_ENEMYTYPE] = best ? (tank | FT_TANK) : 0 (offset 82)
 *
 * THE MACINTOSH AND THE ST DISAGREE HERE, AND IT IS BEHAVIOUR, NOT CODE
 * GENERATION.  recon/omega/launscn.c records a defect in the shipped ST: its
 * two distance reads are `INVGet(tank, ...)' -- the tank already chosen, 0
 * before anything is -- where every other use in the loop is `i'.  The ST
 * bytes confirm it, `movew %fp@(-16),%sp@-' at 0x1aad8 and 0x1ab08.  THE
 * MACINTOSH PUSHES `%fp@(-8)' AT BOTH SITES (0x2BFEA and 0x2C010), which is
 * `i'.  Same frame, same slot numbering -- 0x2C054 writes `tank' at -16 from
 * `i' at -8, and 0x2C064/0x2C076 read -16 back for x and y -- so the two
 * builds really were compiled from different source.  The Macintosh code is
 * the one without the bug, and this reconstruction is the Macintosh's: the
 * candidate is measured to ITSELF, so `dist < best' can fire and the nearest
 * enemy wins.  Breaking it to the ST's spelling is what
 * test_launscn_measures_the_candidate_and_not_the_incumbent catches.
 *
 * WHAT IS STILL ODD, and is the original's on both platforms: `best == 0' is
 * the only thing that admits the first candidate, so a winner standing on
 * the launching tank's own square has distance 0, never displaces anything,
 * and -- because R_ENEMYTYPE is `best ? ... : 0' -- IS REPORTED AS TYPE 0,
 * i.e. as nothing found, while its X and Y are written anyway.
 *
 * It sets R_SCANMODE to SK_ENEMY whether or not it found anybody, so a LOCK
 * SCANNER straight after a LAUNCH locks the ENEMY slot -- which is how the
 * two statements join up, and the only way to reach SK_ENEMY without a sweep.
 *
 * max() is Origin's (entry 386, 0x14DC2) and lets the FIRST argument win a
 * tie; here both arguments are equal on a tie, so the rule is INERT and is
 * written as the plain `>=' this file's tnkdist() already uses.
 *
 * THE TEAM TEST, and the limit of evidence the lock revision recorded here is
 * LIFTED: the original's test is `simcpu.tkteams[i] == 0 || TEAMOF(i) !=
 * TEAMOF(simcur)', the RAW roster byte for the first half and its low nibble
 * for the second, and the raw byte is now in the record (see
 * OmegaSimulation::tkteams).  A tank whose place nibble savesim() wrote is
 * therefore "on a team" for the first half whatever its team nibble says, and
 * the two halves can be broken apart one at a time.
 */
void omega_launscn(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    int16_t dx;
    int16_t dy;
    int16_t dist;
    int16_t i;
    int16_t x;
    int16_t y;
    int16_t best;
    int16_t tank;

    omega_ccl_use_fuel(&curtnk->vm);
    if (curtnk->vm.specials[OMEGA_CCL_SPECIAL_LAUNCHER] &&
        curtnk->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT]) {
        curtnk->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = (uint8_t)
            ((int16_t)(int8_t)
                 curtnk->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] - 1);
        tank = best = x = y = 0;
        for (i = 0; i < (int16_t)simulation->tank_count; i++) {
            if (!omega_invget(simulation, i, OMEGA_CCL_SYS_IS_DEAD) &&
                i != (int16_t)curtnk->index &&
                /*
                 * `simcpu.tkteams[i] == 0' is the RAW roster byte (0x2BFB4),
                 * where the comparison beside it is TEAMOF() -- the lock
                 * revision recorded the first half as a limit of evidence
                 * because only the decoded nibble was kept; the raw byte is
                 * in as of the series revision and the two halves are now
                 * separable.
                 */
                (simulation->tkteams[i] == 0 ||
                 simulation->tanks[i].team != curtnk->team)) {
                /*
                 * `i', not `tank' -- see the header.  This is where the
                 * Macintosh and the ST part company.
                 */
                dx = (int16_t)
                    (omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_X) -
                     (int16_t)(int8_t)
                         curtnk->vm.system_variables[OMEGA_CCL_SYS_TANK_X]);
                if (dx < 0) {
                    dx = (int16_t)-dx;
                }
                dy = (int16_t)
                    (omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_Y) -
                     (int16_t)(int8_t)
                         curtnk->vm.system_variables[OMEGA_CCL_SYS_TANK_Y]);
                if (dy < 0) {
                    dy = (int16_t)-dy;
                }
                dist = dx >= dy ? dx : dy;
                if (dist < best || best == 0) {
                    tank = i;
                    best = dist;
                    x = omega_invget(simulation, tank, OMEGA_CCL_SYS_TANK_X);
                    y = omega_invget(simulation, tank, OMEGA_CCL_SYS_TANK_Y);
                }
            }
        }
        curtnk->vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = OMEGA_SK_ENEMY;
        curtnk->vm.cooldown = OMEGA_CCL_CY_REMOTE;
        curtnk->vm.system_variables[OMEGA_CCL_SYS_ENEMY_X] = (uint8_t)x;
        curtnk->vm.system_variables[OMEGA_CCL_SYS_ENEMY_Y] = (uint8_t)y;
        if (curtnk->index == simulation->curtank) {
            simulation->del_row = (int16_t)
                (y - (int16_t)(int8_t)
                         curtnk->vm.system_variables[OMEGA_CCL_SYS_TANK_Y]);
            simulation->del_col = (int16_t)
                (x - (int16_t)(int8_t)
                         curtnk->vm.system_variables[OMEGA_CCL_SYS_TANK_X]);
        }
        curtnk->vm.system_variables[OMEGA_CCL_SYS_ENEMY_DIST] = (uint8_t)best;
        curtnk->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] =
            (uint8_t)(best ? (tank | OMEGA_FT_TANK) : 0);
    }
}

/* ------------------------------------------------------------------ */
/* THE PREDICATE IF STATEMENTS, simulation half -- eight of the forty.  */
/* ------------------------------------------------------------------ */

/*
 * THE FOUR HEADQUARTERS FORMS -- slots 95, 96, 97 and 98, Macintosh 0x2BA14,
 * 0x2BA94, 0x2BB62 and 0x2BBCE = recon/omega/ifobj.c `objehq' (ST 0x1a268),
 * `objally' (0x1a324), `obsenhq' (0x1a462) and `obsally' (0x1a4fc).  All four
 * are the same twelve-instruction shape over a different stored pair and a
 * different team index:
 *
 *   0x2BA18  lea %a5@(-2037),%a0 / addaw %a5@(-782),%a0 / tstb %a0@ / beq
 *            -- simcpu.tkteams[simcur], THE RAW BYTE, and the else arm
 *   0x2BA2C  moveb %a0@ / extw / andiw #15   -- TEAMOF(simcur)
 *   0x2BA34  moveq #2 / subw %d0,%d1         -- objehq:  n = 2 - TEAMOF
 *   0x2BAB4  subqw #1                        -- objally: n = TEAMOF - 1
 *   0x2BA3C  lea %a5@(-2013),%a0 / addaw n   -- simcpu.strty[n], the ROWS
 *   0x2BA48  moveb %a1@(76),%d0 / cmpb %a0@  -- register 6, OBJY, row first
 *   0x2BA50  lea %a5@(-2011),%a0 / addaw n   -- simcpu.strtx[n], the COLUMNS
 *   0x2BA5C  moveb %a1@(75),%d0 / cmpb %a0@  -- register 5, OBJX
 *   0x2BA74  clrw %sp@- / jsr simthen        -- the else arm: simthen(0)
 *
 * The obstruction pair is the identical sequence over offsets 84 and 83 --
 * registers 14 and 13, the OBSTACLE triple's Y and X -- so the four differ in
 * exactly two things: which pair they read and whether the index is
 * `2 - TEAMOF' or `TEAMOF - 1'.  That one word of arithmetic is the whole
 * difference between the ENEMY and ALLY halves, and it is visible in the ST
 * sizes too (154 bytes against 150, `move #2 / sub' against `subq').
 *
 * ROW FIRST, AND THAT IS THE OTHER WAY ROUND FROM EVERY FIRE AND TURN FORM.
 * The pairs themselves are stored (column, row) in register order -- 5 is
 * OBJX and 6 is OBJY -- but these handlers do not hand the pair to anything;
 * they compare it, and they compare the Y register against strty[] FIRST and
 * then short-circuit.  The comparison order is observable only in that a
 * mismatched row means the column is never looked at, which no test can see,
 * so what the test pins is WHICH register goes against WHICH table: register
 * 6 against the rows and 5 against the columns, the pairing batlset() makes
 * when it seeds a tank's own HQ from the same two arrays.
 *
 * A TANK ON NO TEAM ANSWERS FALSE TO ALL FOUR, and the guard is on the RAW
 * roster byte rather than on the team nibble -- `tstb %a0@' with no `andiw'
 * before it.  savesim() writes a PLACE into the high nibble, so a byte whose
 * two nibbles disagree is reachable: a tank with a place and no team passes
 * the guard and then computes n = -1 (ally) or n = 2 (enemy), neither of
 * which is a slot of the two-element arrays.  The original bounds neither
 * subscript and reads off the end; reading off the end is not reproducible on
 * a host, so an out-of-range index answers what team one's slot would -- the
 * same adaptation batlset()'s own `n < 0' arm makes, and omega_terrtyp() and
 * the operand tables before it.
 */
static OmegaCclResult hq_form(OmegaSimulation *simulation, OmegaSimTank *curtnk,
                              int16_t n, uint8_t y_reg, uint8_t x_reg)
{
    if (n < 0 || n >= OMEGA_START_SQUARES) {
        n = 0;
    }
    return omega_ccl_if_then(
        &curtnk->vm,
        curtnk->vm.system_variables[y_reg] == simulation->start_y[n] &&
            curtnk->vm.system_variables[x_reg] == simulation->start_x[n]);
}

static OmegaCclResult hq_if_then(OmegaSimulation *simulation,
                                 OmegaSimTank *curtnk, bool enemy,
                                 uint8_t y_reg, uint8_t x_reg)
{
    int16_t team;

    if (!simulation->tkteams[curtnk->index]) {
        return omega_ccl_if_then(&curtnk->vm, false);
    }
    team = (int16_t)(simulation->tkteams[curtnk->index] & OMEGA_TM_TEAM);
    return hq_form(simulation, curtnk,
                   enemy ? (int16_t)(2 - team) : (int16_t)(team - 1), y_reg,
                   x_reg);
}

OmegaCclResult omega_objehq(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    return hq_if_then(simulation, curtnk, true, OMEGA_CCL_SYS_OBJECT_Y,
                      OMEGA_CCL_SYS_OBJECT_X);
}

OmegaCclResult omega_objally(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    return hq_if_then(simulation, curtnk, false, OMEGA_CCL_SYS_OBJECT_Y,
                      OMEGA_CCL_SYS_OBJECT_X);
}

OmegaCclResult omega_obsenhq(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    return hq_if_then(simulation, curtnk, true, OMEGA_CCL_SYS_OBSTACLE_Y,
                      OMEGA_CCL_SYS_OBSTACLE_X);
}

OmegaCclResult omega_obsally(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    return hq_if_then(simulation, curtnk, false, OMEGA_CCL_SYS_OBSTACLE_Y,
                      OMEGA_CCL_SYS_OBSTACLE_X);
}

/*
 * THE ALLY PAIR -- IF ALLY TANK <n> IS ACTIVE, slot 102, Macintosh 0x2B642,
 * and IS INACTIVE, slot 103, 0x2B6DA = recon/omega/simthen.c `alyact'
 * (ST 0x19ce0) and `alyinac' (0x19d90).  150 bytes each, one `linkw %fp,#-6'
 * frame holding n at -2, team at -4 and i at -6, and THE ONLY TWO IF
 * STATEMENTS IN THE WHOLE TABLE THAT DO NOT CALL ccl_if_then:
 *
 *   0x2B646  jsr %pc@(0x2A1E8) / movew %d0,%fp@(-2)   -- n = opval()
 *   0x2B64E  lea %a5@(-2037),%a0 / addaw %a5@(-782)   -- tkteams[simcur]
 *   0x2B65A  extw / andiw #15 / movew %d0,%fp@(-4)    -- team = TEAMOF
 *   0x2B662  tstw n / bne; cmpiw #8,n / blt; tstw team / beq EXIT
 *   0x2B67E  the roster loop: tkteams[i] & 15 against `15 & team'
 *   0x2B6A0  tkteams[i] >> 4 (asrw) against n          -- PLACEOF(i) == n
 *   0x2B6AC  INVGet(i, 61) -- movew #61 / jsr %a5@(1082), entry 131
 *   0x2B6BE  jsr %pc@(0x2B53E)   -- branch(), INSIDE the loop, NO break
 *   0x2B6C2  addqw #1,i          -- and the loop goes on
 *   0x2B6D2  addql #2,%a5@(-776) -- simpc += 2, UNCONDITIONALLY, at the end
 *
 * WRONG THREE WAYS OVER, every one reproduced:
 *
 *   THE GUARD IS VACUOUS.  `n != 0 || n < 8 || team' is true for every n --
 *   `tstw / bne' falls through to `cmpiw #8 / blt' which falls through to
 *   `tstw team / beq', so the only way out is n == 0 AND n >= 8 AND team
 *   zero, which no n satisfies.  The author plainly meant `&&'.  So the loop
 *   always runs, including for a tank on no team at all, which then matches
 *   every other teamless tank on the roster.
 *
 *   TWO MATCHING ALLIES BRANCH TWICE.  branch() is called from inside the
 *   loop with no `break', and branch() READS THE LABEL AT THE PC and then
 *   moves the pc, so the second call reads two bytes AT THE BRANCH TARGET and
 *   jumps wherever those say.  With one match the statement works; with two
 *   the tank ends up somewhere its program never named.
 *
 *   A TAKEN BRANCH OVERSHOOTS BY TWO.  `simpc += 2' runs unconditionally
 *   after the loop, on top of whatever branch() stored, so a successful ALLY
 *   TANK IS ACTIVE lands two bytes PAST its label -- in the middle of the
 *   first statement there.  The statement is only usable at all when the
 *   label happens to point at something that survives being entered two bytes
 *   in.
 *
 * WHAT IS COMPARED.  `TEAMOF(i) == (team & TM_TEAM)' masks a value that was
 * already masked -- inert, and written as the image writes it -- and
 * `PLACEOF(i) == n' is the roster byte's HIGH nibble, reached with `asrw #4'
 * on a SIGN-EXTENDED byte, so a tkteams[] byte of 0x80 or more shifts in ones
 * and can never equal an n of 0..7.  The ACTIVE form branches when INVGet(i,
 * R_ISDEAD) is ZERO and the INACTIVE form when it is non-zero, which is the
 * only difference between the two functions (`bnes' at 0x2B6BC against
 * `beqs' at 0x2B754) -- so on this pair the twins really are complements,
 * tank by tank.
 *
 * THE SUBJECT MATCHES ITSELF.  There is no `i != simcur' anywhere in either
 * function, so a tank asking about its own place in its own team answers
 * about ITSELF -- ACTIVE while it lives, and then one match is all it takes.
 */
/*
 * The guard as the bytes have it -- `n != 0 || n < 8 || team', three tests
 * against the frame in that order, each branching straight past the rest.  It
 * is spelled out as three statements rather than one expression because it is
 * VACUOUS and `-Wtautological-overlap-compare' refuses the expression form:
 * the warning is right, that is the defect, and the compiler finding it is
 * not the same as a test finding it, so the shape is kept and
 * test_the_ally_guard_lets_every_operand_through is what pins it.
 */
static bool ally_guard(int16_t n, int16_t team)
{
    if (n != 0) {
        return true;
    }
    if (n < 8) {
        return true;
    }
    return team != 0;
}

static OmegaCclResult ally_form(OmegaSimulation *simulation,
                                OmegaSimTank *curtnk, bool want_dead)
{
    OmegaCclVm *vm = &curtnk->vm;
    OmegaCclResult result;
    OmegaCclResult first = OMEGA_CCL_OK;
    uint16_t raw;
    int16_t n;
    int16_t team;
    int16_t i;

    result = omega_ccl_read_operand(vm, &raw);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    n = (int16_t)raw;
    team = (int16_t)(simulation->tkteams[curtnk->index] & OMEGA_TM_TEAM);
    if (ally_guard(n, team)) {
        for (i = 0; i < (int16_t)simulation->tank_count; i++) {
            int16_t other = (int16_t)(int8_t)simulation->tkteams[i];

            if ((int16_t)(other & OMEGA_TM_TEAM) ==
                    (int16_t)(team & OMEGA_TM_TEAM) &&
                (int16_t)(other >> OMEGA_TM_PLACE) == n &&
                (omega_invget(simulation, i, OMEGA_CCL_SYS_IS_DEAD) != 0) ==
                    want_dead) {
                result = omega_ccl_branch_or_gosub(vm);
                if (result != OMEGA_CCL_OK && first == OMEGA_CCL_OK) {
                    first = result;
                }
            }
        }
    }
    /*
     * `simpc += 2' at 0x2B6D2 / 0x2B76A, unconditional and outside the loop.
     * The bounds test is the host's -- the original walks off the end of the
     * program image and keeps interpreting.
     */
    if ((size_t)vm->pc + 2u > vm->program_size) {
        return OMEGA_CCL_PROGRAM_OVERRUN;
    }
    vm->pc = (uint16_t)(vm->pc + 2u);
    return first;
}

OmegaCclResult omega_alyact(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    return ally_form(simulation, curtnk, false);
}

OmegaCclResult omega_alyinac(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    return ally_form(simulation, curtnk, true);
}

/*
 * TRANSMIT CODE <n> TO TEAM -- optab slot 86, Macintosh 0x2C662 =
 * recon/omega/comlink.c `transmit' (ST 0x1b3b4).  Resolved from optab[]: slot
 * 86 is jump-table entry 591.  340 bytes, one `linkw %fp,#-6' frame holding
 * `code' at -2, `i' at -4 and one spill slot at -6.
 *
 *   0x2C666  jsr %pc@(0x2a1e8) / movew %d0,%fp@(-2)
 *            -- opval() is THE FIRST STATEMENT, before any guard
 *   0x2C66E  tstb %a0@(15)  / beqw -- tr_spcl[SI_COMMLINK]
 *   0x2C67A  tstb %a0@(134) / beqw -- tr_reg[R_COMMLINK], the switch
 *   0x2C686  lea %a5@(-2037),%a0 / addaw %a5@(-782),%a0 / tstb %a0@ / beqw
 *            -- simcpu.tkteams[simcur], the RAW roster byte
 *   0x2C8A8  moveb %a5@(-2176),%d0 / extw / cmpw %fp@(-4),%d0 / bgtw
 *            -- `for (i = 0; i < simcpu.numtank; i++)', test at the bottom
 *   0x2C69C  cmpw %a5@(-782),%d0 / beqw     -- i != simcur
 *   0x2C6A8  tkteams[simcur] AGAIN / beqw   -- the SECOND test of the same
 *   0x2C6B6  (tkteams[i] & 15) == (tkteams[simcur] & 15) -- TEAMOF ==  TEAMOF
 *   0x2C6DC  INVGet(i, 64) -- the recipient's own Comm-Link switch
 *   0x2C6F0  INVGet(i, 61) / bnew -- and it must not be dead
 *   0x2C704  tnkptr[i] (A5 -1814, i * 4) / tstb %a0@(15)
 *            -- AND the recipient must carry the Comm-Link ITEM
 *   0x2C71C  INVSet(i, 29, tr_reg[22]) and INVSet(i, 30, tr_reg[23])
 *   0x2C750  INVSet(i, 32, calcdir(INVGet(i, 23), INVGet(i, 22),
 *                                  tr_reg[23], tr_reg[22]))
 *   0x2C7A4  INVSet(i, 33, tr_reg[9]) and INVSet(i, 34, tr_reg[10])
 *   0x2C7D8  INVSet(i, 36, calcdir(INVGet(i, 23), INVGet(i, 22),
 *                                  tr_reg[10], tr_reg[9]))
 *   0x2C82C  tstb %a0@(112) / beqs -- `if (tr_reg[R_ENEMYHQX])', THE ONLY
 *            conditional field, then INVSet(i, 42, ...) and INVSet(i, 43, ...)
 *   0x2C86A  INVSet(i, 39, code)
 *   0x2C87C  tkteams[simcur] / extw / asrw #4 -> INVSet(i, 47, PLACEOF)
 *   0x2C89A  jsr %pc@(0x2cfa8) -- tnkdist(I), the RECIPIENT
 *
 * FIVE THINGS THE BYTES DECIDE, all reproduced.
 *
 *   THE OPERAND IS FETCHED BEFORE EVERY GUARD.  `code = opval()' is the first
 *   statement of the function, so a tank with no Comm-Link, or with it
 *   switched off, or on no team at all, still CONSUMES its operand byte and
 *   leaves the pc one further on.  Anything else would desynchronise the
 *   program, so this is the correct order and not a defect -- but it is not
 *   the order a reader would write, and it is the only observable thing the
 *   three refusals do.
 *
 *   `tkteams[simcur]' IS TESTED TWICE AND THE TWO ARE MUTUALLY REDUNDANT.
 *   The inner one is loop-invariant and the outer guard has already refused a
 *   zero -- but it is more exact than "the inner test is dead code": take
 *   EITHER away and nothing changes, because the one that is left refuses the
 *   same tanks, and only taking BOTH away lets a teamless sender talk to a
 *   teamless team-mate.  So the rule is the pair, which is how the
 *   revert-check spells it; a single removal is unobservable and is named as
 *   such rather than counted.  Both are kept because both are in the image.
 *
 *   THE ENEMY HEADQUARTERS IS THE ONLY CONDITIONAL FIELD.  Every other value
 *   transmit sends goes out unconditionally, including a square of (0, 0)
 *   that was never scanned; registers 42 and 43 go out only when 42 is
 *   non-zero.  Register 42 is the HQ's COLUMN and it is also the register
 *   `IF ENEMY HQ WAS FOUND' (slot 65) tests, because the ENEMYHQ triple has
 *   no found latch -- so the two agree exactly: a sender whose IF answers NOT
 *   FOUND is a sender that transmits no headquarters, and a column of 0 reads
 *   as "nothing to send" in both places.
 *
 *   THE ALLY'S DISTANCES ARE MEASURED FROM THE RECIPIENT.  `tnkdist(i)' --
 *   the loop variable, not simcur -- so registers 31 and 35 come out as how
 *   far the RECEIVING tank is from the squares it has just been handed, which
 *   is what makes the message useful.  tnkdist() reads INVGet(i, R_TANKX) and
 *   INVGet(i, R_TANKY), so the recipient's own position is the origin.
 *   test_transmit_measures_the_distance_from_the_recipient fails if the
 *   sender's number is passed instead.
 *
 *   PLACEOF IS TAKEN OFF A SIGN-EXTENDED BYTE.  `moveb / extw / asrw #4' at
 *   0x2C884, the same arithmetic-shift-on-a-sign-extended-byte the ally
 *   predicates use, so a roster byte of 0x80 or more sends a NEGATIVE ally
 *   number -- which INVSet then clamps to 0.  Kept as the image has it.
 *
 * WHAT IT DOES NOT DO: there is no `jsr %pc@(0x2a3c6)' and no write to
 * tank + 68 in the whole 340 bytes, so TRANSMIT is free -- no fuel and no
 * cooldown, like its two SWITCH COMMLINK neighbours.  It does not write the
 * sender's own mailbox either, so a tank cannot hear itself: the `i != simcur'
 * test is the one roster test this family does have.
 */
OmegaCclResult omega_transmit(OmegaSimulation *simulation,
                              OmegaSimTank *curtnk)
{
    OmegaCclVm *vm = &curtnk->vm;
    uint16_t raw;
    int16_t code;
    int16_t i;
    int16_t simcur = (int16_t)curtnk->index;
    OmegaCclResult result = omega_ccl_read_operand(vm, &raw);

    if (result != OMEGA_CCL_OK) {
        return result;
    }
    code = (int16_t)raw;
    if (vm->specials[OMEGA_CCL_SPECIAL_COMMLINK] == 0 ||
        vm->system_variables[OMEGA_CCL_SYS_COMMLINK] == 0 ||
        simulation->tkteams[simcur] == 0) {
        return OMEGA_CCL_OK;
    }
    for (i = 0; i < (int16_t)simulation->tank_count; i++) {
        /*
         * The second `simcpu.tkteams[simcur]' (0x2C6A8) is the image's and is
         * kept; neither copy can change an answer the other has not already
         * settled.
         */
        if (i == simcur || simulation->tkteams[simcur] == 0 ||
            (simulation->tkteams[i] & OMEGA_TM_TEAM) !=
                (simulation->tkteams[simcur] & OMEGA_TM_TEAM) ||
            omega_invget(simulation, i, OMEGA_CCL_SYS_COMMLINK) == 0 ||
            omega_invget(simulation, i, OMEGA_CCL_SYS_IS_DEAD) != 0 ||
            simulation->tanks[i].vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] ==
                0) {
            continue;
        }
        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_X,
                     (int16_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X]);
        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_Y,
                     (int16_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y]);
        omega_invset(
            simulation, i, OMEGA_CCL_SYS_ALLY_DIR,
            (int16_t)omega_ccl_direction_from_yx(
                omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_Y),
                omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_X),
                (int16_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y],
                (int16_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X]));
        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_ENEMY_X,
                     (int16_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]);
        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_ENEMY_Y,
                     (int16_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y]);
        omega_invset(
            simulation, i, OMEGA_CCL_SYS_ALLY_ENEMY_DIR,
            (int16_t)omega_ccl_direction_from_yx(
                omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_Y),
                omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_X),
                (int16_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y],
                (int16_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]));
        if (vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X]) {
            omega_invset(
                simulation, i, OMEGA_CCL_SYS_ENEMY_HQ_X,
                (int16_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X]);
            omega_invset(
                simulation, i, OMEGA_CCL_SYS_ENEMY_HQ_Y,
                (int16_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y]);
        }
        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_CODE, code);
        omega_invset(simulation, i, OMEGA_CCL_SYS_ALLY_NUM,
                     (int16_t)((int16_t)(int8_t)simulation->tkteams[simcur] >>
                               OMEGA_TM_PLACE));
        omega_tnkdist(simulation, i);
    }
    return OMEGA_CCL_OK;
}

/*
 * THE TWO KEY STATEMENTS -- IF LAST KEY PRESSED, slot 93, Macintosh 0x2C3B2,
 * and IF LAST KEY PRESSED = <n>, slot 94, 0x2C3C2 = recon/omega/ifkey.c
 * `keypres' (ST 0x1afe2) and `keyeq' (0x1affc).
 *
 *   0x2C3B2  moveb %a5@(-832),%d0 / extw / movew %d0,%sp@- / jsr simthen
 *
 * -- sixteen bytes, no frame: the BARE BYTE of simstat.simkey handed to
 * ccl_if_then as a value, so "a key was pressed" is nothing more than that
 * byte being non-zero.  It does NOT clear it: the same key answers TRUE on
 * every pass until something else overwrites it.
 *
 *   0x2C3C6  moveal %a5@(-776),%a0 / addql #1,%a5@(-776) / moveb %a0@,%d0
 *   0x2C3D2  andiw #127,%d0 / moveb %d0,%fp@(-1)   -- c = *simpc++ & 127
 *   0x2C3DA  moveb %a5@(-832),%d0 / extw / jsr %a5@(3098)  -- toupper(simkey)
 *   0x2C3F0  movew %d0,%fp@(-4)                    -- parked
 *   0x2C3E8  moveb %fp@(-1),%d1 / extw / jsr %a5@(3098)    -- toupper(c)
 *   0x2C3FA  cmpw %fp@(-4),%d0 / bne
 *   0x2C400  clrb %a5@(-832) / movew #-1,%sp@- / jsr simthen
 *   0x2C410  clrw %sp@- / jsr simthen
 *
 * FOUR THINGS THE BYTES SETTLE, all four reproduced:
 *
 *   THE OPERAND IS NOT AN OPERAND.  It is a RAW BYTE off the program stream,
 *   `*simpc++', not opval() -- the one statement in the table that takes a
 *   byte of its own without decoding it.  So the high bit is not a variable
 *   reference here: `andiw #127' simply STRIPS it, and a byte written as
 *   0x80 | v is compared as the character whose code is v.  A program cannot
 *   ask "is the last key the one in variable 3"; it can only ask about a
 *   literal, and the literal is folded into 0..127.
 *
 *   THE COMPARISON IS CASE-INSENSITIVE, through Origin's own toupper
 *   (jump-table entry 383 = 0x1586C), which is `islower(c) ? c - 32 : c'
 *   over islower (0x15828), a SIGNED byte test for 97..122.  Both sides go
 *   through it, so 'a' matches 'A' either way round.
 *
 *   A MATCH CONSUMES THE KEY AND A MISMATCH DOES NOT.  `clrb %a5@(-832)' sits
 *   on the equal arm only, so one statement can take a keystroke off the
 *   queue for the whole roster -- the next tank to ask sees nothing -- while
 *   a tank testing for the wrong key leaves it for the next one.  Slot 93
 *   never clears it at all.
 *
 *   SO THE PAIR IS NOT A PAIR.  93 and 94 are not positive and negative forms
 *   of one question: 93 reads and leaves, 94 reads, folds, compares and may
 *   consume.  A key of 0x80 or more answers TRUE to 93 for ever and can never
 *   equal any 94, because the OPERAND has been masked to 0..127 and such a
 *   key is outside that range however it is widened.  The `extw' at 0x2C3DA
 *   is reproduced as a signed widening and is INERT for exactly that reason
 *   -- see the note on OmegaSimulation::sim_key.
 *
 * Key codes are left as numbers throughout, here and in the tests.
 */
static int16_t key_toupper(int16_t c)
{
    /*
     * toupper(), 0x1586C: `islower(c) ? c - 32 : c', where islower (0x15828)
     * is `cmpib #97 / blt; cmpib #122 / ble' on the LOW BYTE -- a SIGNED
     * compare, so it answers for 97..122 and nothing else.  Taking that byte
     * as signed is INERT: a byte over 127 reads as negative here and as
     * 128..255 unsigned, and neither is inside 97..122.  It is written
     * signed because that is what the compare is.
     */
    int8_t low = (int8_t)(c & 0xff);

    if (low >= 97 && low <= 122) {
        return (int16_t)(c - 32);
    }
    return c;
}

OmegaCclResult omega_keypres(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    return omega_ccl_if_then(&curtnk->vm, simulation->sim_key != 0);
}

OmegaCclResult omega_keyeq(OmegaSimulation *simulation, OmegaSimTank *curtnk)
{
    OmegaCclVm *vm = &curtnk->vm;
    int8_t c;

    if ((size_t)vm->pc >= vm->program_size) {
        return OMEGA_CCL_PROGRAM_OVERRUN;
    }
    c = (int8_t)(vm->program[vm->pc++] & 127);
    if (key_toupper((int16_t)simulation->sim_key) ==
        key_toupper((int16_t)c)) {
        simulation->sim_key = 0;
        return omega_ccl_if_then(vm, true);
    }
    return omega_ccl_if_then(vm, false);
}

void omega_simulation_set_key(OmegaSimulation *simulation, uint8_t key)
{
    simulation->sim_key = (int8_t)key;
}

static OmegaCclResult run_opcode(OmegaSimulation *simulation,
                                 OmegaSimTank *tank)
{
    uint8_t opcode;

    /*
     * simexec.c fetches only when the tank stands on its destination, and it
     * asks the REGISTERS -- `tr_reg[R_TANKY] == tr_reg[R_TANKDESTY] &&
     * tr_reg[R_TANKX] == tr_reg[R_TANKDESTX]' -- not a stored flag.  Since
     * tnkmove() and clrdest() now keep those registers themselves, the
     * original's own test is what is asked here; OmegaSimTank::at_destination
     * is a derived mirror of it.
     */
    if (tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] !=
            tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] ||
        tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] !=
            tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X]) {
        return OMEGA_CCL_OK;
    }
    if (tank->vm.pc >= tank->vm.program_size) {
        return OMEGA_CCL_PROGRAM_OVERRUN;
    }
    opcode = tank->vm.program[tank->vm.pc++];
    if (opcode > 0x6b) {
        return OMEGA_CCL_UNIMPLEMENTED_OPCODE;
    }
    /*
     * The TWENTY-EIGHT slots the VM layer cannot serve, because each reaches
     * the grid, the roster or the display: the seven FIRE slots, the six scan
     * slots, the four scanner-signal slots, BEEP and BREAK, the eight
     * predicate IF statements that need the roster, the start squares or the
     * keyboard, and TRANSMIT CODE <n> TO TEAM, which writes into every
     * team-mate's register file.  In the original all 108 handlers are one
     * table and the distinction does not arise; here optab is split between
     * omega_ccl_execute_opcode() and these twenty-eight, and the split is the
     * host's, not the image's.  BEEP and BREAK join the list for the same
     * reason: they are gated on `simcur == curtank', so they need the roster
     * and the display, which the VM layer does not have.
     */
    switch (opcode) {
    case 0x0a: /* slot  10, detobs  (0x2B2BC) */
        return omega_detobs(simulation, tank);
    case 0x0d: /* slot  13, scnehq  (0x2C5F2) */
        omega_scnehq(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x14: /* slot  20, scnobj  (0x2C602) */
        omega_scnobj(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x24: /* slot  36, dettnk  (0x2B2DC) */
        omega_dettnk(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x25: /* slot  37, detscn  (0x2B2CC) */
        omega_detscn(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x3a: /* slot  58, scnenm  (0x2C612) */
        omega_scnenm(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x03: /* slot   3, firobj  (0x2B30C) */
        omega_firobj(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x1e: /* slot  30, firetnk (0x2B3A0) */
        omega_firetnk(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x35: /* slot  53, firexy  (0x2B414) */
        return omega_firexy(simulation, tank);
    case 0x5a: /* slot  90, firetdr (0x2B3C0) */
        omega_firetdr(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x5b: /* slot  91, firscn  (0x2B34C) */
        omega_firscn(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x5c: /* slot  92, firobs  (0x2B32C) */
        omega_firobs(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x63: /* slot  99, firehq  (0x2B2EC) */
        omega_firehq(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x09: /* slot   9, notscan (0x2B93C) */
        return omega_notscan(simulation, tank);
    case 0x22: /* slot  34, scanned (0x2BC96) */
        return omega_scanned(simulation, tank);
    case 0x21: /* slot  33, jamscan (0x2BEE0) */
        omega_jamscan(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x23: /* slot  35, launscn (0x2BF48) */
        omega_launscn(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x6a: /* slot 106, opbeep  (0x2B1F2) */
        omega_opbeep(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x6b: /* slot 107, opbreak (0x2B204) */
        omega_opbreak(simulation, tank);
        return OMEGA_CCL_OK;
    case 0x5d: /* slot  93, keypres (0x2C3B2) */
        return omega_keypres(simulation, tank);
    case 0x5e: /* slot  94, keyeq   (0x2C3C2) */
        return omega_keyeq(simulation, tank);
    case 0x5f: /* slot  95, objehq  (0x2BA14) */
        return omega_objehq(simulation, tank);
    case 0x60: /* slot  96, objally (0x2BA94) */
        return omega_objally(simulation, tank);
    case 0x61: /* slot  97, obsenhq (0x2BB62) */
        return omega_obsenhq(simulation, tank);
    case 0x62: /* slot  98, obsally (0x2BBCE) */
        return omega_obsally(simulation, tank);
    case 0x66: /* slot 102, alyact  (0x2B642) */
        return omega_alyact(simulation, tank);
    case 0x67: /* slot 103, alyinac (0x2B6DA) */
        return omega_alyinac(simulation, tank);
    case 0x56: /* slot  86, transmit (0x2C662) */
        return omega_transmit(simulation, tank);
    default:
        break;
    }
    return omega_ccl_execute_opcode(&tank->vm, opcode);
}

/*
 * Reconstructed from the scheduling loop at 0x0002D33E, which is the ST's
 * simexec().  Each pass bumps simstat.stalltm, then walks the roster: a tank
 * whose R_ISDEAD is set is skipped, and so is one that has not earned the
 * alternate pass -- the Accelerator item AND a cooldown of
 * OMEGA_CCL_CY_FASTPASS or less.  A tank that owes cycles pays one and is
 * skipped; otherwise it runs an opcode and moves.  A pass on which any tank
 * ran ends with the death sweep, simkill(); the alternate-pass flag then
 * flips at the end of EVERY pass, productive or not.
 *
 * The scanning half of the pass is now in as well: scnlock(), tnkdist() and
 * the `chg' flag between them, with the original's uninitialised read of
 * `chg' reproduced -- see the comment on the declaration below.
 *
 * What a pass still does not do, measured against recon/omega/simexec.c: the
 * trace argument and shwcode(), the Error() report for an out-of-range
 * opcode, and the TWO opcodes that are not implemented -- slots 66 and 67,
 * the `IF <var> <rel> <var> +/- <const>' comparison forms.
 */
OmegaCclResult omega_simulation_step(OmegaSimulation *simulation)
{
    size_t attempts = 0;
    size_t index;
    /*
     * chg -- simexec's frame slot at fp@(-2), and THE ORIGINAL READS IT
     * BEFORE IT IS WRITTEN.  It is declared here, once for the whole call,
     * because that is where the original keeps it: one byte of simexec's
     * own frame, live across every tank of every pass the call makes.
     *
     *   0x2D496  jsr scnlock / moveb %d0,%fp@(-2)  -- written only INSIDE
     *            the scanner gate
     *   0x2D49E  jsr tnkmove / orb %d0,%fp@(-2)    -- OR-ed in whatever
     *            happened, every time
     *
     * So on a tank whose scanner is destroyed or has no arc, the `orb' reads
     * whatever the slot last held -- the previous tank's answer, or, on the
     * first tank of the first call, the stack as the caller left it.  It is
     * deliberately NOT initialised here either.
     *
     * The bug cannot be observed, and the reason is worth stating because it
     * is what makes reproducing it safe: the gate on tnkdist() repeats the
     * SAME two scanner tests that gate the write, and nothing between them
     * can make a failing test pass (tnkmove() can only raise SCANDAMAGE, and
     * it never touches SCANANGLE).  So whenever `chg' is read stale, the
     * test that follows throws the answer away.  Note that a scanner that
     * works but finds nothing does NOT read it stale: the gate passed, so
     * scnlock() wrote its own 0.
     *
     * Because of that, this is one of the four lines in this slice that no
     * test can catch: writing `uint8_t chg = 0' here breaks nothing.
     * test_chg_is_read_before_it_is_written_on_purpose names the defect and
     * pins the condition that neutralises it.
     */
    uint8_t chg;

    /*
     * The slot is real, so its address is taken: an automatic object whose
     * address is never taken has no defined value at all in C, while this
     * one simply holds whatever is in the frame, which is what the original
     * reads.  Nothing else uses the pointer.
     */
    (void)&chg;

    if (simulation->tank_count == 0) {
        return OMEGA_CCL_NO_EXECUTABLE_TANK;
    }
    /*
     * HOST ADAPTATION, found while the stall counter was being added and
     * left as it is: the original's loop is a bare `while (!flag)' with no
     * bound at all, so a roster on which nothing can ever run spins forever
     * with simstat.stalltm climbing.  The real game cannot reach that --
     * the driver asks simover() between calls and ends the battle -- but
     * this reconstruction has no driver, so the pass count is capped and
     * OMEGA_CCL_NO_EXECUTABLE_TANK is returned instead.  The cap is not in
     * the image; 256 is a host number.
     */
    while (attempts++ < 256u) {
        bool ran_tank = false;
        ++simulation->rounds;
        /*
         * simstat.stalltm++ (0x2D34A), at the top of the while body and
         * outside the roster loop, so it counts passes and not tanks.  The
         * original's `addq.w' wraps; computing it unsigned wraps in C too.
         */
        simulation->stall_time =
            (int16_t)((uint16_t)simulation->stall_time + 1u);
        for (index = 0; index < simulation->tank_count; ++index) {
            OmegaSimTank *tank = &simulation->tanks[index];
            OmegaCclResult result;

            /*
             * 0x2D36C `tstb %a0@(131) / bne': the scheduler skips a tank
             * whose R_ISDEAD is NON-ZERO, so DEAD_HIT stops it running at
             * once -- while tnkat()/tnkhere() go on counting it, because
             * their test is signed.  That disagreement is deliberate.
             */
            if (tank->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] != 0 ||
                (simulation->alternate_pass &&
                 (!tank->alternate_round_enabled ||
                  tank->vm.cooldown > OMEGA_CCL_CY_FASTPASS))) {
                continue;
            }
            if (tank->vm.cooldown != 0) {
                --tank->vm.cooldown;
                continue;
            }
            ran_tank = true;
            result = run_opcode(simulation, tank);
            if (result != OMEGA_CCL_OK) {
                return result;
            }
            /*
             * simexec.c, after the dispatch and outside the at-destination
             * test (Macintosh 0x2D466): a raised shield spends a charge on
             * every pass the tank acts -- including a pass on which it was
             * still between squares and fetched no opcode.  A RAISE SHIELD
             * therefore costs two calls in its own turn and a LOWER only
             * one, because the shield is already down when this runs.
             */
            if (tank->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] != 0) {
                omega_ccl_use_fuel(&tank->vm);
            }
            /*
             * And the whole of the movement and scanning work is inside
             * `if (curtnk->tr_reg[R_FUELLEVEL])' (0x2D474): a dry tank takes
             * no step and tracks no lock.  Because simexec.c only fetches an
             * opcode at the destination, a tank that runs dry part way
             * through a move also freezes its program.
             */
            if (tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] != 0) {
                /*
                 * The scanner gate, twice over, as the image has it: a
                 * scanner that is not wholly destroyed (0x2D484,
                 * `cmpib #100,%a0@(74) / bge' -- SIGNED, so the test is
                 * `< DMG_MAX') and has an arc at all (0x2D490,
                 * `tstb %a0@(73)').  The SECOND copy of it, at 0x2D4B0 and
                 * 0x2D4BC, is re-read from the registers AFTER tnkmove()
                 * has run -- which matters, because a wall raises
                 * SCANDAMAGE: a tank that moves into a wall with its
                 * scanner at 97 tracks its lock and then does not get its
                 * distances refreshed.
                 */
                if ((int8_t)tank->vm
                            .system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] <
                        OMEGA_CCL_DAMAGE_MAX &&
                    tank->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] != 0) {
                    chg = (uint8_t)omega_scnlock(simulation, tank);
                }
                chg = (uint8_t)(chg |
                                (uint8_t)omega_simulation_advance_tank(
                                    simulation, tank));
                if (chg &&
                    (int8_t)tank->vm
                            .system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] <
                        OMEGA_CCL_DAMAGE_MAX &&
                    tank->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] != 0) {
                    omega_tnkdist(simulation, (int16_t)index);
                }
            }
        }
        /*
         * `if (flag) simkill();' -- 0x2D4DE tests the pass flag and 0x2D4E4
         * calls 0x2C9B0, after the whole roster has had its pass and before
         * the flip below.  This is the only call site in the image.
         */
        if (ran_tank) {
            omega_simkill(simulation);
        }
        if (ran_tank && simulation->post_tick != NULL) {
            simulation->post_tick(simulation->post_tick_context, simulation);
        }
        simulation->alternate_pass = !simulation->alternate_pass;
        if (ran_tank) {
            return OMEGA_CCL_OK;
        }
    }
    return OMEGA_CCL_NO_EXECUTABLE_TANK;
}
