/*
 * combat_sim.c - OMEGA Combat Simulation Module (CSM)
 * Reconstructed from CODE segment 7 decompilation
 * Original (C) 1989 Stuart B. Marks / Origin Systems
 *
 * The CSM runs the real-time combat simulation where cybertanks
 * execute their CCL programs and fight on the battlefield.
 */

#include "omega_types.h"

/* ================================================================
 * GLOBAL STATE
 * ================================================================ */

SimState  g_sim;
CCLState  g_ccl;

/* ================================================================
 * COMBAT SIMULATION SETUP
 * Decompiled from FUN_s7_490 (csm_main_setup) at 0x27E30
 *
 * Called when the player starts a simulation. Sets up the battlefield,
 * loads all cybertanks, initializes the instrument panel, then enters
 * the main simulation loop.
 * ================================================================ */
int16_t csm_run_simulation(void)
{
    /* Initialize display module */
    /* ui_load_module("combat") */
    /* ui_load_strings("combat") */

    /* Initialize all tanks at coordinates (8000,8000) = off-screen */
    /* tank_init(0, 8000, 8000, 0, 0x29) -- primary tank */
    /* tank_init(1, 8000, 8000, 0, 0)    -- opponents */
    /* tank_init(2, 8000, 8000, 0, 0) */

    /* Set up instrument panel display elements */
    /* Configure gauges: F, I, A, T, S, W */
    /* Configure status indicators: SL, DS, LD */
    /* Configure battle counters: T, B, S, A */

    /* Initialize simulation state */
    g_sim.sim_running = 0;
    g_sim.battles_fought = 0;
    g_sim.battles_won = 0;

    /* Determine starting tank to view */
    int16_t view_start = 0;
    g_sim.view_tank_idx = view_start;

    /* Set initial viewport position */
    /* csm_center_on_tank(view_start) */

    /* Update all display panels */
    csm_update_gauges();
    csm_update_battle_info();
    csm_update_instrument_panel();

    /* Start the event loop */
    /* ui_begin_event_loop() */

    g_sim.sim_running = 0;

    /* === MAIN SIMULATION LOOP === */
    while (g_sim.sim_running == 0) {
        /* Process UI events (keypresses, mouse) */
        /* ui_process_events(0, 0, 0, 0) */

        /* Execute one simulation tick */
        csm_tick();
    }

    /* Cleanup */
    /* ui_end_event_loop() */
    /* ui_unload_module(4) -- combat display */
    /* ui_unload_module(3) */
    /* ui_unload_module(1) */
    /* ui_unload_module(2) */

    return g_sim.sim_running;
}

/* ================================================================
 * SIMULATION TICK
 * Called once per frame during combat. Executes CCL instructions
 * for each active tank and updates the battlefield.
 * ================================================================ */
void csm_tick(void)
{
    int16_t i;

    /* For each active cybertank */
    for (i = 0; i < g_sim.num_tanks; i++) {
        CyberTank *tank = g_sim.tanks[i];
        if (tank == NULL) continue;

        /* Skip destroyed tanks */
        if (tank->armor_damage >= 0x64) continue;

        /* Set current tank context for interpreter */
        g_ccl.current_tank = tank;
        g_ccl.current_tank_idx = i;

        /* If tank has cycles remaining from previous action, count down */
        if (tank->cycle_counter > 0) {
            tank->cycle_counter--;
            continue;
        }

        /* Execute next CCL instruction */
        csm_execute_instruction(tank);
    }

    /* Update battlefield display */
    csm_render_battlefield();

    /* Check for end conditions */
    csm_check_victory();
}

/* ================================================================
 * EXECUTE ONE CCL INSTRUCTION
 * This is the opcode dispatch - reads one byte and calls the
 * appropriate handler function.
 * ================================================================ */
void csm_execute_instruction(CyberTank *tank)
{
    uint8_t opcode;

    /* Read opcode from program counter */
    g_ccl.program_counter = (uint8_t *)(uintptr_t)
        tank->return_stack[0]; /* Actually stored in g_ccl.program_counter */

    opcode = *g_ccl.program_counter;
    g_ccl.program_counter++;

    /* Dispatch to opcode handler */
    switch (opcode) {
        /* --- Movement --- */
        case OP_MOVE_FORWARD:       /* 0x01 */
            ccl_op_move_forward();
            tank->cycle_counter = CYCLES_MOVE;
            break;
        case OP_MOVE_BACKWARD:      /* 0x02 */
            ccl_op_move_backward();
            tank->cycle_counter = CYCLES_MOVE;
            break;
        case OP_TURN_LEFT:          /* 0x05 */
            ccl_op_turn_left();
            tank->cycle_counter = CYCLES_TURN;
            break;
        case OP_TURN_RIGHT:         /* 0x06 */
            ccl_op_turn_right();
            tank->cycle_counter = CYCLES_TURN;
            break;
        case OP_TURN_TO_VAR:        /* 0x07 */
            ccl_op_turn_to();
            tank->cycle_counter = CYCLES_TURN;
            break;

        /* --- Scanner --- */
        case OP_ROTATE_LEFT:        /* 0x15 */
            ccl_op_rotate_left();
            tank->cycle_counter = CYCLES_ROTATE_SCAN;
            break;
        case OP_ROTATE_RIGHT:       /* 0x16 */
            ccl_op_rotate_right();
            tank->cycle_counter = CYCLES_ROTATE_SCAN;
            break;
        case OP_ALIGN_TANK:         /* 0x26 */
            ccl_op_align_tank();
            tank->cycle_counter = CYCLES_TURN;
            break;

        /* --- Weapon --- */
        case OP_FIRE_ENEMY:         /* 0x1E */
            ccl_op_fire_enemy();
            tank->cycle_counter = CYCLES_FIRE;
            break;
        case OP_FIRE_DIRECTION:     /* 0x5A */
            ccl_op_fire_direction();
            tank->cycle_counter = CYCLES_FIRE;
            break;
        case OP_FIRE_OBSTRUCTION:   /* 0x5C */
            ccl_op_fire_obstruction();
            tank->cycle_counter = CYCLES_FIRE;
            break;

        /* --- Detection --- */
        case OP_DETECT_TANK_DIR:    /* 0x24 */
            ccl_op_detect_tank_dir();
            tank->cycle_counter = CYCLES_DETECT;
            break;
        case OP_DETECT_SCAN_DIR:    /* 0x25 */
            ccl_op_detect_scan_dir();
            tank->cycle_counter = CYCLES_DETECT;
            break;

        /* --- Scan --- */
        case OP_SCAN_ENEMY:         /* 0x3A */
            ccl_scan_for_enemy();
            tank->cycle_counter = CYCLES_SCAN;
            break;

        /* --- Scan conditionals (1 cycle) --- */
        case OP_IF_FOUND:           /* 0x3B */
            ccl_op_if_found();
            break;
        case OP_IF_NOT_FOUND:       /* 0x3C */
            ccl_op_if_not_found();
            break;
        case OP_IF_WITHIN_RANGE:    /* 0x47 */
            ccl_op_if_within_range();
            break;
        case OP_IF_BEYOND_RANGE:    /* 0x48 */
            ccl_op_if_beyond_range();
            break;

        /* --- Obstruction conditionals --- */
        case OP_IF_OBSTRUCTED:      /* 0x27 */
            ccl_op_if_obstructed();
            break;
        case OP_IF_NOT_OBSTRUCTED:  /* 0x28 */
            ccl_op_if_not_obstructed();
            break;

        /* --- General conditional --- */
        case OP_IF_GENERAL:         /* 0x40 */
            ccl_op_if_general();
            break;

        /* --- Flow control --- */
        case OP_BRANCH_TO:          /* 0x31 */
        {
            uint16_t addr = ccl_read_address();
            g_ccl.program_counter = ((uint8_t *)tank) + 0xA8 + addr;
            break;
        }
        case OP_DO_GOSUB:           /* 0x32 */
        {
            uint16_t addr = ccl_read_address();
            ccl_do_gosub(addr);
            break;
        }
        case OP_RESUME:             /* 0x33 */
            ccl_resume();
            break;

        /* --- Variable assignment --- */
        case OP_ASSIGN:             /* 0x34 */
            ccl_op_assign();
            break;

        default:
            /* Unknown opcode - skip */
            break;
    }

    /* Save updated PC back */
    /* (In the original, PC is stored at A5-0x308 which is the CCLState) */
}

/* ================================================================
 * VARIABLE ASSIGNMENT (opcode 0x34)
 * Reconstructed from multiple decompiled instances.
 * Reads target variable, source expression, and stores result.
 * ================================================================ */
void ccl_op_assign(void)
{
    uint8_t target = *g_ccl.program_counter++;
    uint16_t value = ccl_read_operand();

    /* Check for arithmetic: next byte might be + or - operator */
    uint8_t *pc = g_ccl.program_counter;
    /* Peek ahead for operator - simplified reconstruction */

    /* Store into target variable */
    if (target & 0x80) {
        uint8_t idx = target & 0x7F;
        if (idx < 0x30) {
            g_ccl.current_tank->user_vars[idx] = (uint8_t)value;
        }
        /* System variables are read-only in CCL */
    }
}

/* ================================================================
 * DISPLAY UPDATE FUNCTIONS
 * Decompiled from various segment 7 functions
 * ================================================================ */

/* Update instrument panel gauges */
void csm_update_gauges(void)
{
    /* Updates the F, I, A, T, S, W gauge bars on the right panel */
    /* Each gauge shows damage as a colored bar (green=good, red=damaged) */
}

/* Update battle counter display */
void csm_update_battle_info(void)
{
    /* Updates T (total), B (fought), S (successful), A (active) counters */
}

/* Update instrument panel indicators */
void csm_update_instrument_panel(void)
{
    /* Updates SL (scanner lock), DS (defense shield), LD (listener) LEDs */
    /* Also updates CDI (cybertank directional indicator) */
    /* Also updates CVI (cybertank vision indicator) */
}

/* ================================================================
 * KEYBOARD HANDLER
 * Decompiled from csm_handle_keypress (FUN_s7_615) at 0x26B6E
 * ================================================================ */
int csm_handle_keypress(int16_t key_code)
{
    switch (key_code) {
        case '-':   /* 0x2D */
        case '_':   /* 0x5F */
        case 0x106: /* extended key */
            /* Previous cybertank */
            if (g_sim.view_tank_idx > 0) {
                g_sim.view_tank_idx--;
                csm_update_instrument_panel();
            }
            return 1;

        case '=':   /* 0x3D */
        case '+':   /* 0x2B */
        case 0x102: /* extended key */
            /* Next cybertank */
            if (g_sim.view_tank_idx < g_sim.num_tanks - 1) {
                g_sim.view_tank_idx++;
                csm_update_instrument_panel();
            }
            return 1;

        case '<':   /* 0x3C */
        case ',':   /* 0x2C */
        case 0x103:
            /* Satellite view toggle */
            /* csm_toggle_satellite(4) */
            return 1;

        case '>':   /* 0x3E */
        case '.':   /* 0x2E */
        case 0x101:
            /* Sound toggle */
            /* csm_toggle_sound(3) */
            return 1;

        case ' ':   /* 0x20 - SPACE = pause/step */
            if (g_sim.sim_mode == 3) {
                /* Test mode: single step */
                g_sim.step_mode = 1;
            } else if (g_sim.sim_mode == 1) {
                /* Toggle pause */
                if (g_sim.pause_mode) {
                    g_sim.pause_mode = 0;
                    g_sim.step_mode = 1;
                } else if (g_sim.step_mode) {
                    g_sim.pause_mode = 1;
                    g_sim.step_mode = 0;
                }
            }
            return 1;
    }

    return 0;
}

/* ================================================================
 * VICTORY CHECK
 * Called each tick to determine if the simulation should end.
 * ================================================================ */
void csm_check_victory(void)
{
    int active = 0;
    int i;

    for (i = 0; i < g_sim.num_tanks; i++) {
        if (g_sim.tanks[i] && g_sim.tanks[i]->armor_damage < 0x64) {
            active++;
        }
    }

    g_sim.active_tanks = active;

    if (active <= 1) {
        /* Only one tank (or none) remaining - battle over */
        g_sim.sim_running = 1;
    }

    /* TODO: Check headquarters destruction for team modes */
}

/* ================================================================
 * BATTLEFIELD RENDERING
 * The battlefield is a 64x64 grid of tiles. The viewport shows
 * a portion centered on the currently selected cybertank.
 * ================================================================ */
void csm_render_battlefield(void)
{
    /* Render visible tiles from g_sim.battlefield[] */
    /* Center viewport on g_sim.tanks[g_sim.view_tank_idx] */
    /* Draw tank sprites, explosions, projectiles */
    /* Update CDI and CVI indicators */
}

/* ================================================================
 * SCAN TRACE PATH
 * Decompiled from FUN_0002ab06 (ccl_scan_trace_path)
 *
 * Traces a line from the tank through the battlefield grid,
 * checking for targets or obstructions. Used by both the scanner
 * system and the weapon system.
 *
 * scan_type values:
 *   2 = check line of sight only
 *   3 = scan for any object
 *   4 = scan for enemy tank (main scanner)
 *   5 = scan at specific direction
 *   6 = scan for closest object
 * ================================================================ */
void ccl_scan_trace_path(int16_t scan_type, int16_t param2)
{
    CyberTank *tank = g_ccl.current_tank;
    int16_t start_x, start_y;
    int16_t cur_x, cur_y;
    int16_t range;
    uint8_t direction;

    /* Set action type in tank struct */
    tank->last_action = (uint8_t)scan_type;

    if (scan_type < 4) {
        /* Use tank's own scanner parameters */
        tank->weapon_can_fire = 0;
        tank->cycle_counter = CYCLES_SCAN;

        /* Check if scanner is operational */
        if (tank->fuel_level >= 0x64 ||
            tank->scanner_functional == 0 ||
            tank->fuel_available == 0) {
            return;
        }

        direction = tank->scanner_dir;
        range = tank->tank_max_range;

        if (tank->shield_up) {
            range >>= 1;  /* Shield cuts scanner range in half */
        }
    } else {
        /* Scan at specified direction or coordinates */
        if (scan_type == 4) {
            /* Use weapon direction */
            direction = ccl_compute_direction(); /* TODO */
            direction &= 7;
        } else if (scan_type == 5) {
            direction = tank->scanner_dir;
        }
        range = 3;
    }

    start_x = (int16_t)tank->tank_x;
    start_y = (int16_t)tank->tank_y;

    /* Get movement delta table for the direction */
    /* dx_table and dy_table indexed by direction (0-7) give step offsets */

    cur_x = start_x;
    cur_y = start_y;

    /* Trace the path tile by tile */
    while (range > 0) {
        range--;

        /* Advance position in direction */
        /* cur_x += dx_for_direction[direction]; */
        /* cur_y += dy_for_direction[direction]; */

        /* Bounds check (0-63) */
        if (cur_x < 0 || cur_x > 0x3E || cur_y < 0 || cur_y > 0x3E) {
            return;
        }

        /* Check battlefield tile */
        uint8_t tile = g_sim.battlefield[cur_y * MAX_BATTLEFIELD_W + cur_x];

        if (tile & TILE_OCCUPIED) {
            /* Found a tank on this tile */
            if (scan_type != 3) {
                /* Check if it's an enemy (different team) */
                int16_t found_idx = csm_find_tank_at(cur_x, cur_y);
                if (found_idx >= 0 && found_idx != g_ccl.current_tank_idx) {
                    /* Check team membership */
                    uint8_t my_team = g_sim.team_data[g_ccl.current_tank_idx] & 0x0F;
                    uint8_t their_team = g_sim.team_data[found_idx] & 0x0F;

                    if (scan_type > 3 || my_team == 0 || my_team != their_team) {
                        /* Enemy found! Record results */
                        tank->scan_result_found = 1;
                        tank->enemy_x = (uint8_t)cur_x;
                        tank->enemy_y = (uint8_t)cur_y;

                        /* Calculate distance */
                        int16_t dx = start_x - cur_x;
                        int16_t dy = start_y - cur_y;
                        if (dx < 0) dx = -dx;
                        if (dy < 0) dy = -dy;
                        tank->enemy_dist = (uint8_t)((dx > dy) ? dx : dy);

                        /* Store direction and offset for display */
                        g_ccl.enemy_dx = cur_x - start_x;
                        g_ccl.enemy_dy = cur_y - start_y;
                        return;
                    }
                }
            }
        } else if (tile != TILE_EMPTY && tile != TILE_GRASS && tile != TILE_ROAD) {
            /* Hit a non-passable tile */
            if (scan_type == 2) {
                /* Line of sight check: blocked */
                return;
            }
            /* Record obstacle */
            tank->obstacle_x = (uint8_t)cur_x;
            tank->obstacle_y = (uint8_t)cur_y;
            return;
        }
    }

    /* Nothing found within range */
    tank->scan_result_found = 0;
}

/* Find which tank (if any) is at a given grid position */
int16_t csm_find_tank_at(int16_t x, int16_t y)
{
    int i;
    for (i = 0; i < g_sim.num_tanks; i++) {
        if (g_sim.tanks[i] &&
            g_sim.tanks[i]->tank_x == (uint8_t)x &&
            g_sim.tanks[i]->tank_y == (uint8_t)y &&
            g_sim.tanks[i]->armor_damage < 0x64) {
            return i;
        }
    }
    return -1;
}
