#include "omega_simulation.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * The .TNK header: the five chassis choices at 0x02..0x06 and the nine
 * special-item flags at 0x07..0x0F, which ldtnk.c copies straight into
 * tr_part[] and tr_spcl[] (../OMEGA_Bytecode_Reference.md; the fuel and
 * drive bytes are in that order, which is the correction that document
 * records).  The p-code begins at 0x80.
 */
enum {
    OMEGA_TNK_PARTS_OFFSET = 0x02,
    OMEGA_TNK_SPECIALS_OFFSET = 0x07,
    OMEGA_TNK_CODE_OFFSET = 0x80
};

static const char *result_name(OmegaCclResult result)
{
    switch (result) {
    case OMEGA_CCL_OK: return "ok";
    case OMEGA_CCL_PROGRAM_OVERRUN: return "program overrun";
    case OMEGA_CCL_BAD_VARIABLE: return "bad variable";
    case OMEGA_CCL_BAD_TARGET: return "bad target";
    case OMEGA_CCL_BAD_COMPARISON: return "bad comparison";
    case OMEGA_CCL_NO_RANDOM_SOURCE: return "no random source";
    case OMEGA_CCL_NO_TURN_SINK: return "no turn sink";
    case OMEGA_CCL_NO_EXECUTABLE_TANK: return "no executable tank";
    case OMEGA_CCL_UNIMPLEMENTED_OPCODE: return "unimplemented opcode";
    }
    return "unknown result";
}

/*
 * ldfld()'s sink (entry 93, called from rstbatl at 0x27988).  The original
 * builds the name out of simcpu.fldname and the `.SIM' path and reads the
 * grid off disk 1 or 2; here the path came in on the command line.  Reloading
 * it is what clears the last battle's craters and occupancy bits before the
 * two headquarters are stamped back on, so it is not optional in a series.
 */
static bool reload_the_battlefield(void *context, OmegaField *field)
{
    return omega_rdfld(field, (const char *)context);
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "../Omega/OMEGA_USER/ALPHA.TNK";
    const char *field_path = argc > 3 ? argv[3] : "../Omega/OMEGA_DATA/AUSTIN.FL";
    const char *scan_path = argc > 4 ? argv[4] : "../Omega/OMEGA_DATA/SCANTBL.DAT";
    unsigned long step_limit = 4;
    FILE *file;
    uint8_t *data;
    long size;
    OmegaSimulation simulation;
    OmegaSimTank *tank;
    OmegaCclResult result;
    unsigned long step;
    bool over = false;
    bool promotion = false;
    bool completed = false;

    if (argc > 2) {
        char *end;
        errno = 0;
        step_limit = strtoul(argv[2], &end, 10);
        if (errno != 0 || *argv[2] == '\0' || *end != '\0') {
            fprintf(stderr, "invalid step count: %s\n", argv[2]);
            return 2;
        }
    }
    file = fopen(path, "rb");
    if (file == NULL || fseek(file, 0, SEEK_END) != 0 ||
        (size = ftell(file)) <= OMEGA_TNK_CODE_OFFSET || fseek(file, 0, SEEK_SET) != 0) {
        fprintf(stderr, "cannot read TNK file: %s\n", path);
        if (file != NULL) {
            fclose(file);
        }
        return 2;
    }
    data = malloc((size_t)size);
    if (data == NULL || fread(data, 1, (size_t)size, file) != (size_t)size) {
        fprintf(stderr, "cannot load TNK file: %s\n", path);
        free(data);
        fclose(file);
        return 2;
    }
    fclose(file);

    omega_simulation_init(&simulation);
    result = omega_simulation_add_tank(&simulation, data + OMEGA_TNK_CODE_OFFSET,
                                       (size_t)size - OMEGA_TNK_CODE_OFFSET, &tank);
    if (result != OMEGA_CCL_OK) {
        fprintf(stderr, "cannot add tank: %s\n", result_name(result));
        free(data);
        return 2;
    }
    memcpy(tank->vm.parts, data + OMEGA_TNK_PARTS_OFFSET,
           sizeof(tank->vm.parts));
    memcpy(tank->vm.specials, data + OMEGA_TNK_SPECIALS_OFFSET,
           sizeof(tank->vm.specials));
    tank->alternate_round_enabled =
        tank->vm.specials[OMEGA_CCL_SPECIAL_ACCELERATOR] != 0;
    /*
     * The battlefield.  rdfld.c reads the whole 4096-byte grid; the three
     * shipped `.FL' files are byte-identical to the Atari ST's, so this is
     * a real battlefield and not a fixture.  Without it every square would
     * be terrain code 0, which is open road.
     */
    if (!omega_rdfld(&simulation.field, field_path)) {
        fprintf(stderr, "cannot read battlefield: %s\n", field_path);
        free(data);
        return 2;
    }
    /*
     * The scanner ray book.  rdscan.c reads the whole 1024-byte table; the
     * shipped `SCANTBL.DAT' is byte-identical to the Atari ST's and the
     * Amiga's, so this too is the real file.  Without it every offset in
     * the header would be zero and every scan would sweep the same ray, so
     * the harness reads it rather than leaving the table blank.
     */
    if (!omega_rdscan(&simulation, scan_path)) {
        fprintf(stderr, "cannot read scanner table: %s\n", scan_path);
        free(data);
        return 2;
    }
    /*
     * BATTLE SETUP, and this is what the series revision replaced.  The host
     * used to have to place its own tank, write its four position registers
     * and mark the occupancy bit itself, because batlset() was a seam; now it
     * calls batlset() (0x2D0BA) and the original does all of it -- the
     * program counter, the register wipe with R_WINS kept, the square (here
     * through the random placer, because nothing has set a fixed one), the
     * scanner's angle and range, the fuel and the clock, the destination, the
     * tank's number and weapon, its kits and remotes, and the team counters.
     *
     * It answers FALSE only when the battlefield has no free square left, and
     * the screen dispatcher is what puts up "Invalid Battlefield"; this
     * harness reports it and stops for the same reason.
     */
    if (!omega_batlset(&simulation)) {
        fprintf(stderr, "invalid battlefield: %s\n", field_path);
        free(data);
        return 2;
    }
    /*
     * A run of battles, which setbatl's dialog sets in the original.  With
     * one tank on the roster simover() is true on the first pass --
     * `numlive <= 1' (0x2D540) -- so each call of the driver scores a
     * one-tank battle and rstbatl() sets the next one up, which is what the
     * original would do with the same roster.
     */
    omega_simulation_set_battle_count(&simulation, 3);
    omega_simulation_set_load_field(&simulation, reload_the_battlefield,
                                    (void *)(uintptr_t)field_path);

    /*
     * The battle loop is the driver's, simidle() (0x26D36): one pass, then
     * simover(), and on yes endbatl() to score it, the battle counter,
     * simval(3) and then either rstbatl() for the next battle or the end of
     * the run.  `completed' is the "Simulation Completed" arm -- the message
     * box is UI, the two flags it clears are not.
     */
    for (step = 0; step < step_limit && !completed; ++step) {
        result = omega_simidle_series(&simulation, &over, &promotion,
                                      &completed);
        if (result != OMEGA_CCL_OK) {
            fprintf(stderr, "step %lu stopped: %s (pc=%u)\n", step,
                    result_name(result), tank->vm.pc);
            free(data);
            return 1;
        }
    }

    printf("%s on %s: %lu scheduler steps, pc=%u, rounds=%u, fuel=%u, "
           "clock=%d, square=(%u,%u), terrain=%u\n",
           path, field_path, step, tank->vm.pc, simulation.rounds,
           tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL],
           tank->vm.fuel_clock,
           tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y],
           tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X],
           (unsigned)(simulation.field
                          .cell[tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y]]
                                [tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X]] &
                      OMEGA_FM_CODE));
    /*
     * The scoreboard endbatl() keeps.  R_WINS is what promo.c prints as
     * "%d out of 10 victories", and the seven tkranks[] columns are the
     * seven places prnsim.c prints under [ CUMULATIVE RANKINGS ].
     */
    if (over) {
        unsigned place;

        printf("%s after %u passes (stall %d): batlcur=%d of %d, "
               "numbatl=%u, tank 0 wins=%d, places=",
               completed ? "run completed" : promotion ? "promotion board"
                                                       : "battle over",
               simulation.rounds, simulation.stall_time, simulation.batlcur,
               simulation.batltot, simulation.numbatl,
               omega_invget(&simulation, 0, OMEGA_CCL_SYS_WINS));
        for (place = 0; place < OMEGA_SIM_PLACES; ++place) {
            printf("%s%u", place ? " " : "", simulation.tkranks[0][place]);
        }
        putchar('\n');
    } else {
        printf("battle still running after %lu passes (stall %d)\n", step,
               simulation.stall_time);
    }
    free(data);
    return 0;
}
