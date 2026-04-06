"""P-code virtual machine for the CCL bytecode interpreter.

Top-level shell that wires together the per-tick simulation loop. The
opcode handlers themselves live in :mod:`omega_sim.sim.opcodes`.

Direct translation of SIM_opcode_processing() and related functions
from the Ghidra decompilation of OMEGA.PRG.
"""

from omega_sim.config import SPECIAL_ACCELERATOR
from omega_sim.sim.opcodes._helpers import burn_fuel, read_byte
from omega_sim.sim.opcodes.movement import process_movement
from omega_sim.sim.opcodes.table import OPCODE_TABLE


__all__ = ['OPCODE_TABLE', 'run_one_tick']


def run_one_tick(state):
    """Process one round of opcodes for all tanks.

    Direct translation of SIM_opcode_processing() from Ghidra.
    """
    any_action = False
    state.idle_counter += 1

    for i, tank in enumerate(state.tanks):
        if tank.is_dead:
            continue

        # Accelerator: skip alternating rounds unless cycle debt < 11
        if state.toggle_flag:
            if not (tank.special_items[SPECIAL_ACCELERATOR] and tank.needed_cycles < 11):
                continue

        if tank.needed_cycles > 0:
            tank.needed_cycles -= 1
            continue

        any_action = True

        # Only execute opcode if not still moving toward destination
        if (tank.get_var('TANKY') == tank.get_var('TANKDESTY') and
                tank.get_var('TANKX') == tank.get_var('TANKDESTX')):
            opcode = read_byte(tank)
            if 0 <= opcode <= 0x6B:
                try:
                    OPCODE_TABLE[opcode](state, tank)
                except Exception as e:
                    print(f'VM error: tank={tank.name} opcode=0x{opcode:02x} pc={tank.pc}: {e}')
            else:
                print(f'Invalid opcode 0x{opcode:02x} in {tank.name} at pc={tank.pc - 1}')
                tank.pc = 0  # reset

        # Shield fuel drain
        if tank.shield_up:
            burn_fuel(tank)

        # Process movement
        if tank.get_var('FUELLEVEL') > 0:
            process_movement(state, tank, i)

    # Process deaths
    if any_action:
        for tank in state.tanks:
            if tank.get_var('ISDEAD') and not tank.is_dead:
                tank.is_dead = True
                state.active_count -= 1
                state.battlefield.clear_tank_flag(tank.get_var('TANKY'), tank.get_var('TANKX'))
                state.add_visual_event('explosion', tank.get_var('TANKX'), tank.get_var('TANKY'))

    state.toggle_flag = not state.toggle_flag

    # Decay visual events
    state.visual_events = [e for e in state.visual_events if e['frame'] < e['max_frames']]
    for e in state.visual_events:
        e['frame'] += 1
