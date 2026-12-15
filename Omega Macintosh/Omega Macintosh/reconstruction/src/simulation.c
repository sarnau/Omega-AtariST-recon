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
OmegaCclResult omega_simulation_advance_tank(OmegaSimulation *simulation,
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
        return OMEGA_CCL_OK;
    }
    if (tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] >=
            OMEGA_CCL_DAMAGE_MAX ||
        tank->vm.parts[OMEGA_CCL_PART_DRIVE] == 0) {
        clrdest(tank);
        return OMEGA_CCL_OK;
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
        return OMEGA_CCL_OK;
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
            return OMEGA_CCL_OK;
        }
        omega_fldset(simulation, row, col, OMEGA_TR_STUMPS);
        break;
    case OMEGA_TT_HOUSE:
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_ARMOR_DAMAGE, 3);
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_INTERNAL_DAMAGE, 2);
        omega_tnkhurt(simulation, simcur, OMEGA_CCL_SYS_TREAD_DAMAGE, 2);
        if (simulation_rand(simulation, 4)) {
            clrdest(tank);
            return OMEGA_CCL_OK;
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
        return OMEGA_CCL_OK;
    default:
        break;
    }
    omega_tnkmov(simulation, simcur, row, col);
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = (uint8_t)row;
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = (uint8_t)col;
    tank->at_destination =
        row == drow &&
        col == (int16_t)tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X];
    return OMEGA_CCL_OK;
}

static OmegaCclResult run_opcode(OmegaSimTank *tank)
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
 * Still absent from the pass: scnlock(), tnkdist() and the `chg' flag.
 */
OmegaCclResult omega_simulation_step(OmegaSimulation *simulation)
{
    size_t attempts = 0;
    size_t index;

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
            result = run_opcode(tank);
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
                result = omega_simulation_advance_tank(simulation, tank);
                if (result != OMEGA_CCL_OK) {
                    return result;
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
