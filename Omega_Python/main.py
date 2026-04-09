#!/usr/bin/env python3
"""OMEGA Battle Simulator — Python + PySDL2 rebuild.

Two ways to start a battle:

1. Ad-hoc 1v1 / N-tank line-up:

       python main.py --disk-path ./disk \
           --tank1 OGRE --tank2 EIDOLON \
           [--tank3 PANDA --tank4 MIRAGE ...] \
           --battlefield AUSTIN

2. Load a .SIM simulation configuration file (the format the original
   game saved its battle line-ups in):

       python main.py --disk-path ./disk --sim ORIENTAT
"""

import argparse
import os
import sys

# Add project root to path
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from omega_sim.data.game_data import GameData
from omega_sim.sim.sim_state import SimState
from omega_sim.sim.vm import run_one_tick

# Renderer is imported lazily inside main(): the SDL2 import has a
# native-library cost (and fails if pysdl2-dll isn't installed), but
# --web mode doesn't need it at all.


_DEFAULT_DISK = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'disk')


def parse_args():
    p = argparse.ArgumentParser(description='OMEGA Battle Simulator')
    p.add_argument('--disk-path', default=_DEFAULT_DISK,
                   help='Path to folder containing game files (default: ./disk)')
    p.add_argument('--sim',
                   help='Load a .SIM simulation configuration file '
                        '(mutually exclusive with --tankN/--battlefield)')
    p.add_argument('--tank1', help='Name of first tank file (without .TN extension)')
    p.add_argument('--tank2', help='Name of second tank file (without .TN extension)')
    p.add_argument('--tank3', help='(optional) third tank for an ad-hoc N-tank battle')
    p.add_argument('--tank4', help='(optional) fourth tank')
    p.add_argument('--tank5', help='(optional) fifth tank')
    p.add_argument('--tank6', help='(optional) sixth tank')
    p.add_argument('--tank7', help='(optional) seventh tank')
    p.add_argument('--tank8', help='(optional) eighth tank')
    p.add_argument('--teams',
                   help='Comma-separated team numbers parallel to --tankN '
                        '(e.g. "1,1,2,2"). 0 = free-for-all. '
                        'Defaults to free-for-all when omitted.')
    p.add_argument('--battlefield', default='AUSTIN',
                   help='Battlefield name (without .FL extension)')
    p.add_argument('--speed', type=int, default=5,
                   help='Ticks per frame (1=slow, 20=fast)')
    p.add_argument('--scale', type=int, default=3, help='Display scale factor (1-5)')
    p.add_argument('--web', action='store_true',
                   help='Run as a local HTTP server instead of opening an '
                        'SDL2 window. Use this for the Claude Code Preview '
                        'integration or any browser-based viewing.')
    p.add_argument('--web-host', default='127.0.0.1',
                   help='Host to bind the --web server to (default 127.0.0.1).')
    p.add_argument('--web-port', type=int, default=8765,
                   help='Port for the --web server (default 8765).')
    p.add_argument('--headless', action='store_true',
                   help='Run without any renderer. For --sim, runs every '
                        'declared battle and prints a scoreboard. For '
                        '--tankN lineups, runs one battle and prints the '
                        'outcome.')
    p.add_argument('--max-ticks', type=int, default=100_000,
                   help='Tick budget per headless battle (default 100000)')
    p.add_argument('--seed', type=int, default=None,
                   help='RNG seed for headless runs. Omitted = nondeterministic.')
    return p.parse_args()


def _resolve_battle_setup(args, game_data):
    """Resolve CLI args into ``(tank_data_list, teams, battlefield_name)``."""
    if args.sim:
        sim = game_data.load_sim(args.sim)
        names = sim.active_tank_names()
        teams = [t for t, _order in sim.tank_teams[:sim.number_of_tanks]]
        battlefield_name = sim.battlefield_name
        print(f'Loaded {args.sim}.SIM: {sim.number_of_tanks} tank(s), '
              f'battlefield={battlefield_name}, battles={sim.number_of_battles}')
        if not names:
            raise SystemExit(f'.SIM {args.sim!r} declares no tanks')
        if not battlefield_name:
            raise SystemExit(f'.SIM {args.sim!r} has no battlefield')
        tank_data_list = [game_data.load_tank(name) for name in names]
        return tank_data_list, teams, battlefield_name

    # Ad-hoc tankN line-up
    tank_names = []
    for i in range(1, 9):
        v = getattr(args, f'tank{i}', None)
        if v:
            tank_names.append(v)
    if len(tank_names) < 2:
        raise SystemExit('At least two tanks are required (use --tank1 --tank2 '
                         'or --sim NAME)')

    if args.teams:
        team_strings = args.teams.split(',')
        if len(team_strings) != len(tank_names):
            raise SystemExit(
                f'--teams has {len(team_strings)} entries but {len(tank_names)} '
                f'tanks were specified'
            )
        teams = [int(t) for t in team_strings]
    else:
        teams = [0] * len(tank_names)  # free-for-all

    tank_data_list = [game_data.load_tank(n) for n in tank_names]
    return tank_data_list, teams, args.battlefield


def main():
    args = parse_args()

    if args.sim and (args.tank1 or args.tank2 or args.teams):
        raise SystemExit('--sim is mutually exclusive with --tankN / --teams')

    print(f'Loading game data from {args.disk_path}...')
    game_data = GameData(args.disk_path)

    tank_data_list, teams, battlefield_name = _resolve_battle_setup(args, game_data)

    print(f'Loading battlefield: {battlefield_name}')
    battlefield = game_data.load_battlefield(battlefield_name)

    tank_summary = ', '.join(
        f'{td.name}(t{teams[i] or i + 1})' for i, td in enumerate(tank_data_list)
    )
    print(f'Tanks: {tank_summary}')

    # Headless mode: no renderer, no window. For --sim inputs we defer
    # to the SimRunner which iterates ``number_of_battles`` and prints
    # an aggregate scoreboard. For ad-hoc --tankN inputs we just run
    # one battle and print its outcome — useful for CI smoke checks
    # and for the golden-battle tests.
    if args.headless:
        return _run_headless(args, game_data, tank_data_list, teams,
                             battlefield_name)

    print('Initializing simulation...')
    state = SimState(battlefield, tank_data_list, teams=teams,
                     scan_table=game_data.scantbl)

    if args.web:
        # Web preview mode: PIL renderer + tiny HTTP server, no SDL2.
        # The simulation runs in a background thread; the main thread
        # just blocks on KeyboardInterrupt. Designed for the Claude
        # Code Preview integration but also works in any browser.
        from omega_sim.render.web_renderer import WebRenderer
        from omega_sim.render.web_server import WebPreviewServer
        web_renderer = WebRenderer(game_data, state, scale=args.scale)
        server = WebPreviewServer(
            state=state, renderer=web_renderer, run_one_tick=run_one_tick,
            host=args.web_host, port=args.web_port,
            ticks_per_frame=args.speed,
        )
        server.start()
        print(f'Battle running at {server.url}  (Ctrl-C to stop)')
        try:
            server.serve_forever()
        finally:
            server.stop()
        return

    from omega_sim.render.renderer import Renderer
    print('Starting renderer...')
    renderer = Renderer(game_data, state, scale=args.scale)
    print('Battle starting! Controls: SPACE=pause, TAB=switch view, +/-=speed, ESC=quit')
    try:
        _run_sdl2_loop(state, renderer, args.speed)
    finally:
        renderer.cleanup()
    print('Done.')


def _run_sdl2_loop(state, renderer, ticks_per_frame):
    """Drive the SDL2 event/tick/draw loop until the user quits."""
    paused = False
    running = True
    battle_over = False

    while running:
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

        if not paused and not battle_over:
            for _ in range(ticks_per_frame):
                run_one_tick(state)
                winner_team = state.battle_winner()
                if winner_team != 0:
                    battle_over = True
                    if winner_team < 0:
                        print('\n=== BATTLE OVER === Draw!')
                    else:
                        survivors = [t.name for t in state.tanks
                                     if not t.is_dead and t.team == winner_team]
                        print(f'\n=== BATTLE OVER === Winning team {winner_team}: '
                              f'{", ".join(survivors)}')
                    break

        renderer.draw_frame()
        renderer.present()
        renderer.delay(16)  # ~60 FPS


def _run_headless(args, game_data, tank_data_list, teams, battlefield_name):
    """Drive a battle (or a full .SIM lineup) with no renderer at all.

    Returns 0 on success, a non-zero shell-style exit code on any
    argument/config problem. Output goes to stdout so CI and the
    regression tests can capture it.
    """
    from omega_sim.tools.battle import build_state, run_headless_battle
    from omega_sim.tools.sim_runner import (
        format_sim_scoreboard, run_sim_file,
    )

    # --sim path: iterate every declared battle via the SimRunner,
    # then print an aggregate scoreboard.
    if args.sim:
        sim = game_data.load_sim(args.sim)
        names = sim.active_tank_names()
        if len(names) < 2:
            print(f'error: {args.sim}.SIM declares only {len(names)} tank(s)',
                  file=sys.stderr)
            return 2

        def progress(i, total, battle):
            tag = 'TIMEOUT' if (battle.timed_out and battle.winner_team <= 0) \
                else ('DRAW' if battle.winner_team == -1
                      else f'team{battle.winner_team}')
            print(f'[{i:3d}/{total}] {tag:<8} ticks={battle.ticks}',
                  flush=True)

        print(f'Running {args.sim}.SIM: {len(names)} tanks, '
              f'{max(1, sim.number_of_battles)} battle(s)')
        result = run_sim_file(
            game_data, sim,
            max_ticks=args.max_ticks, seed=args.seed,
            progress=progress,
        )
        resolved_teams = [t for t, _order in sim.tank_teams[:len(names)]]
        print()
        print(format_sim_scoreboard(result, names, resolved_teams))
        return 0

    # --tankN path: run exactly one battle and print its outcome.
    # Reuses ``build_state`` so seed semantics match the tournament
    # runner and the golden tests.
    state = build_state(
        game_data, [td.name for td in tank_data_list], battlefield_name,
        teams=teams, seed=args.seed,
    )
    result = run_headless_battle(state, max_ticks=args.max_ticks)
    print(f'Battlefield: {battlefield_name}')
    print(f'Ticks: {result.ticks}  timed_out={result.timed_out}')
    if result.timed_out and result.winner_team <= 0:
        print('Outcome: TIMEOUT (no winner)')
    elif result.winner_team == -1:
        print('Outcome: DRAW')
    elif result.winner_team > 0:
        survivors = [o.name for o in result.outcomes
                     if o.alive and o.team == result.winner_team]
        print(f'Outcome: team {result.winner_team} wins '
              f'({", ".join(survivors) or "no survivors"})')
    for o in result.outcomes:
        dmg = (o.armor_dmg + o.int_dmg + o.tread_dmg
               + o.scan_dmg + o.weap_dmg)
        print(f'  {o.name:<12} team={o.team} '
              f'{"ALIVE" if o.alive else "DEAD "} '
              f'fuel={o.fuel:3d} dmg={dmg:3d}')
    return 0


if __name__ == '__main__':
    sys.exit(main() or 0)
