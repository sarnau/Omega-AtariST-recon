#include "omega_simulation.h"

#include <string.h>

void omega_simulation_init(OmegaSimulation *simulation)
{
    memset(simulation, 0, sizeof(*simulation));
    /* batlset.c's tail clears the status record (0x2D30E..0x2D336, with
       simstat.stalltm = 0 at 0x2D326); the memset above is that. */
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

/* The simulation layer's rand(), with the test override in front of it. */
static int16_t simulation_rand(OmegaSimulation *simulation, int16_t n)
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
    amt = (int16_t)(simulation_rand(simulation, amt) + 1);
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
        if (simulation_rand(simulation, 4)) {
            clrdest(tank);
            return 0;
        }
        omega_fldset(simulation, row, col, OMEGA_TR_STUMPS);
        break;
    case OMEGA_TT_HOUSE:
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_ARMOR_DAMAGE, 3);
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_INTERNAL_DAMAGE, 2);
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_TREAD_DAMAGE, 2);
        if (simulation_rand(simulation, 4)) {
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
 * unlscn() -- recon/omega/trnface.c, Macintosh 0x2C992, all nine
 * instructions of it:
 *
 *   0x2C996  tstb %a0@(17)   -- tr_spcl[SI_LOCK], the Scanner Lock item
 *   0x2C9A0  clrb %a0@(129)  -- tr_reg[R_SCANLOCK] = 0
 *   0x2C9AA  moveb #5,%a0@(68) -- tr_wait = CY_LOCK
 *
 * Without the item NOTHING happens -- not the clear and not the charge --
 * which is the same gate the LOCK SCANNER opcode opens with.  So a tank that
 * somehow holds a lock without the item keeps it forever and pays nothing,
 * and scnlock() returns 0 for it on every pass.
 *
 * This is also optab slot 25, the UNLOCK SCANNER opcode, and that is a SEAM:
 * the opcode table here does not have it.  The function is in because
 * scnlock() is the other caller -- all three of its Macintosh call sites
 * (0x2CB54, 0x2CB5C, 0x2CB64) are inside scnlock().
 */
static void unlscn(OmegaSimTank *curtnk)
{
    if (curtnk->vm.specials[OMEGA_CCL_SPECIAL_LOCK]) {
        curtnk->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = 0;
        curtnk->vm.cooldown = OMEGA_CCL_CY_LOCK;
    }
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
     * The seven FIRE slots, which the VM layer cannot serve because they
     * reach the grid and the roster.  In the original all 108 handlers are
     * one table and the distinction does not arise; here optab is split
     * between omega_ccl_execute_opcode() and these seven, and the split is
     * the host's, not the image's.
     */
    switch (opcode) {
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
 * opcode, and the 88 opcodes that are not implemented.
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
