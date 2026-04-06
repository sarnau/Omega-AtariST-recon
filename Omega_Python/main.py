#!/usr/bin/env python3
"""OMEGA Battle Simulator — Python + PySDL2 rebuild.

Usage:
    python main.py --disk-path ./omega_disk --tank1 OGRE --tank2 EIDOLON --battlefield AUSTIN
"""

import argparse
import sys
import os

# Add project root to path
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from omega_sim.data.game_data import GameData
from omega_sim.sim.sim_state import SimState
from omega_sim.sim.vm import run_one_tick
from omega_sim.render.renderer import Renderer


def parse_args():
    p = argparse.ArgumentParser(description='OMEGA Battle Simulator')
    p.add_argument('--disk-path', required=True, help='Path to folder containing game files (TLB, TN, FL, etc.)')
    p.add_argument('--tank1', required=True, help='Name of first tank file (without .TN extension)')
    p.add_argument('--tank2', required=True, help='Name of second tank file (without .TN extension)')
    p.add_argument('--battlefield', default='AUSTIN', help='Battlefield name (without .FL extension)')
    p.add_argument('--speed', type=int, default=5, help='Ticks per frame (1=slow, 20=fast)')
    p.add_argument('--scale', type=int, default=3, help='Display scale factor (1-5)')
    return p.parse_args()


def main():
    args = parse_args()

    print(f'Loading game data from {args.disk_path}...')
    game_data = GameData(args.disk_path)

    print(f'Loading tanks: {args.tank1} vs {args.tank2}')
    tank1_data = game_data.load_tank(args.tank1)
    tank2_data = game_data.load_tank(args.tank2)

    print(f'Loading battlefield: {args.battlefield}')
    battlefield = game_data.load_battlefield(args.battlefield)

    print('Initializing simulation...')
    state = SimState(battlefield, [tank1_data, tank2_data])

    print('Starting renderer...')
    renderer = Renderer(game_data, state, scale=args.scale)

    ticks_per_frame = args.speed
    paused = False
    running = True
    battle_over = False

    print('Battle starting! Controls: SPACE=pause, TAB=switch view, +/-=speed, ESC=quit')

    while running:
        # Handle input
        for event_type, event_data in renderer.poll_events():
            if event_type == 'QUIT':
                running = False
            elif event_type == 'KEY':
                key = event_data
                if key == 'ESCAPE':
                    running = False
                elif key == 'SPACE':
                    paused = not paused
                    print('PAUSED' if paused else 'RESUMED')
                elif key == 'TAB':
                    state.tracked_tank = (state.tracked_tank + 1) % len(state.tanks)
                    print(f'Tracking: {state.tanks[state.tracked_tank].name}')
                elif key == 'PLUS' or key == 'EQUALS':
                    ticks_per_frame = min(100, ticks_per_frame + 1)
                elif key == 'MINUS':
                    ticks_per_frame = max(1, ticks_per_frame - 1)
                elif key == 'S':
                    renderer.toggle_satellite()

        # Run simulation
        if not paused and not battle_over:
            for _ in range(ticks_per_frame):
                run_one_tick(state)
                if state.active_count <= 1:
                    battle_over = True
                    winner = None
                    for t in state.tanks:
                        if not t.is_dead:
                            winner = t.name
                    if winner:
                        print(f'\n=== BATTLE OVER === Winner: {winner}')
                    else:
                        print(f'\n=== BATTLE OVER === Draw!')
                    break

        # Render
        renderer.draw_frame()
        renderer.present()
        renderer.delay(16)  # ~60 FPS

    renderer.cleanup()
    print('Done.')


if __name__ == '__main__':
    main()
