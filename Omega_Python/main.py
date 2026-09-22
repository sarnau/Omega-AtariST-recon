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

3. Round-robin tournament across N tanks (always headless):

       python main.py --tournament OGRE,EIDOLON,PANDA,MIRAGE \
           --tournament-rounds 2 --seed 42
       python main.py --tournament-all --tournament-matrix
"""

import argparse
import os
import sys

# Add project root to path
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from omega_sim.data.game_data import GameData
from omega_sim.sim.sim_state import SimState
from omega_sim.sim.vm import run_one_tick
from omega_sim.tools.battle import score_battle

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
                   help='Run without any renderer. For --sim, runs the '
                        'number of battles given by --battles (or --eval) '
                        'and prints a scoreboard. For --tankN lineups, '
                        'runs one battle and prints the outcome.')
    p.add_argument('--battles', type=int, default=1,
                   help='Battles to run in a row (the game\'s "number of '
                        'battles" setting: 1 by default, 1..100; a '
                        'clearance evaluation runs 10). R_WINS and the '
                        '.SIM placings accumulate over the series.')
    p.add_argument('--no-save-sim', action='store_true',
                   help='Do not write the .SIM back after each battle. '
                        'The game always does (simchar.c:130: '
                        'fileact(DISK_USER, simname, FA_CREATE, wrtsim, 0) '
                        'once a battle ends), which is the default here; '
                        'this flag leaves the file on disk untouched.')
    p.add_argument('--eval', action='store_true',
                   help='Run a --tank1/--tank2 pairing like the game\'s '
                        'clearance evaluation (neweval.c, runsim.c:103): '
                        'both tanks without a team, 10 battles.')
    p.add_argument('--max-ticks', type=int, default=1_000_000,
                   help='Safety tick budget per headless battle '
                        '(default 1000000; the game has none)')
    p.add_argument('--seed', type=int, default=None,
                   help='RNG seed for headless runs. Omitted = nondeterministic.')
    p.add_argument('--record', metavar='FILE',
                   help='After a --headless --tankN battle completes, '
                        'write a reproducible BattleRecord JSON to FILE. '
                        'Requires --seed.')
    p.add_argument('--replay', metavar='FILE',
                   help='Replay a BattleRecord JSON produced by --record '
                        'and assert the outcome matches. Ignores --tankN, '
                        '--sim, and --seed (all come from the record file). '
                        'Exits 1 on mismatch.')
    p.add_argument('--tournament', metavar='TANK1,TANK2,...',
                   help='Run a round-robin tournament over the given tanks '
                        '(comma-separated, case-insensitive). Mutually '
                        'exclusive with --tankN / --sim / --replay. Always '
                        'headless: prints a per-match progress line and a '
                        'final ranking table.')
    p.add_argument('--tournament-all', action='store_true',
                   help='Tournament shortcut: use every .TN file in '
                        '--disk-path as a contestant. Mutually exclusive '
                        'with --tournament.')
    p.add_argument('--tournament-rounds', type=int, default=2,
                   help='Matches per pair in tournament mode (default 2 — '
                        'the two tanks swap sides on every other match).')
    p.add_argument('--tournament-matrix', action='store_true',
                   help='In tournament mode, also print a pairwise win '
                        'matrix after the ranking table.')
    p.add_argument('--show-code', action='store_true',
                   help='Enable the live P-code view overlay. Adds a '
                        'toggleable panel (press C in SDL2 mode, or '
                        'the "C" key in the --web browser viewer) that '
                        'replaces the minimap with the tracked tank\'s '
                        'most recent opcode dispatches, re-disassembled '
                        'at the moment the VM runs them.')
    return p.parse_args()


def _resolve_battle_setup(args, game_data):
    """Resolve CLI args into ``(tank_data_list, teams, battlefield_name, sim)``.

    The fourth return value is the loaded ``SimConfig`` when ``--sim``
    was used (its start squares place the HQs), or ``None`` for an
    ad-hoc ``--tankN`` line-up. For a .SIM, ``teams`` holds
    ``(team, place)`` pairs. The number of battles is ``--battles``.
    """
    if args.sim:
        from omega_sim.tools.sim_runner import _load_roster, sim_roster
        sim = game_data.load_sim(args.sim)
        names, teams, _start = sim_roster(sim)
        battlefield_name = sim.battlefield_name
        print(f'Loaded {args.sim}.SIM: {sim.number_of_tanks} tank(s), '
              f'battlefield={battlefield_name}, '
              f'battles fought={sim.number_of_battles}')
        if not names or not all(names):
            raise SystemExit(f'.SIM {args.sim!r} declares no tanks')
        if not battlefield_name:
            raise SystemExit(f'.SIM {args.sim!r} has no battlefield')
        tank_data_list = _load_roster(game_data, sim, names)
        return tank_data_list, teams, battlefield_name, sim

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
        if any(t not in (0, 1, 2) for t in teams):
            raise SystemExit('--teams: the game has team 0 (none), 1 and 2')
    else:
        teams = [0] * len(tank_names)  # free-for-all

    tank_data_list = [game_data.load_tank(n) for n in tank_names]
    return tank_data_list, teams, args.battlefield, None


def main():
    args = parse_args()

    # --replay is a self-contained mode: it loads everything from the
    # record file and doesn't need any other setup flags. Handle it
    # before the normal resolve+dispatch so users aren't forced to
    # pass placeholder --tankN args.
    if args.replay:
        print(f'Loading game data from {args.disk_path}...')
        game_data = GameData(args.disk_path)
        return _run_replay(args.replay, game_data)

    # --tournament is also self-contained: it pulls its own tank list
    # from --tournament / --tournament-all and doesn't share the
    # --tankN / --sim plumbing. Reject conflicting flags loudly so a
    # user typing both doesn't get a surprise behavior.
    if args.tournament or args.tournament_all:
        if args.sim or args.tank1 or args.tank2 or args.replay:
            raise SystemExit('--tournament is mutually exclusive with '
                             '--sim / --tankN / --replay')
        if args.tournament and args.tournament_all:
            raise SystemExit('--tournament and --tournament-all are '
                             'mutually exclusive')
        print(f'Loading game data from {args.disk_path}...')
        game_data = GameData(args.disk_path, load_assets=False)
        return _run_tournament(args, game_data)

    if args.sim and (args.tank1 or args.tank2 or args.teams):
        raise SystemExit('--sim is mutually exclusive with --tankN / --teams')
    if getattr(args, 'eval', False):
        from omega_sim.tools.sim_runner import EVAL_BATTLES
        if args.sim or args.teams or args.tank3:
            raise SystemExit('--eval takes exactly --tank1 and --tank2')
        args.battles = EVAL_BATTLES

    if args.record:
        if args.sim:
            raise SystemExit(
                '--record currently supports single --tankN battles only '
                '(--sim records would need per-battle file naming)'
            )
        if args.seed is None:
            raise SystemExit('--record requires --seed to be reproducible')
        if not args.headless:
            raise SystemExit('--record only works with --headless')

    print(f'Loading game data from {args.disk_path}...')
    game_data = GameData(args.disk_path)

    tank_data_list, teams, battlefield_name, sim = _resolve_battle_setup(
        args, game_data,
    )

    print(f'Loading battlefield: {battlefield_name}')
    battlefield = game_data.load_battlefield(battlefield_name)

    def _team_label(entry):
        team = entry[0] if isinstance(entry, (tuple, list)) else entry & 15
        return f't{team}' if team else 'no team'

    tank_summary = ', '.join(
        f'{td.name}({_team_label(teams[i])})'
        for i, td in enumerate(tank_data_list)
    )
    print(f'Tanks: {tank_summary}')

    # Headless mode: no renderer, no window. For --sim inputs we defer
    # to the SimRunner, which runs ``--battles`` battles and prints an
    # aggregate scoreboard. For ad-hoc --tankN inputs we run the same
    # series and print the last battle's outcome.
    if args.headless:
        return _run_headless(args, game_data, tank_data_list, teams,
                             battlefield_name)

    # The number of battles is the user's setting (setbatl.c), not a
    # .SIM field; the .SIM only counts the battles already fought.
    total_battles = max(1, args.battles)
    start_squares = None
    on_battle_end = None
    if sim is not None:
        from omega_sim.tools.sim_runner import (
            SAVE_TO_SOURCE, make_battle_end_hook, sim_roster,
            tick_with_battle_end,
        )
        _names, _teams, start_squares = sim_roster(sim)

        # simidle() (simchar.c:122-132): when a battle ends, endbatl()
        # scores it into tkranks/numbatl and the .SIM goes straight back
        # to disk -- after every battle, not once at the end of the
        # series. The renderers run their own tick loop, so they call
        # this where simidle() would.
        on_battle_end = make_battle_end_hook(
            sim,
            save_path=None if args.no_save_sim else SAVE_TO_SOURCE,
            announce=lambda path: print(
                f'Saved {sim.name or args.sim}.SIM → {path}'),
        )

    # Optional live P-code trace. Constructed once and shared across
    # every battle in a --sim lineup; the hook is re-attached to each
    # fresh SimState inside ``make_state`` and the per-tank buffers
    # are cleared so a new battle starts with a clean trace display.
    code_trace = None
    if args.show_code:
        if game_data.newsyn is None:
            print('Warning: --show-code requires NEW_SYN.DAT on disk; '
                  'disabling the code view.')
        else:
            from omega_sim.render.code_trace import LiveCodeTrace
            code_trace = LiveCodeTrace(game_data.newsyn)

    def make_state(battle_index, previous=None):
        """Construct a fresh ``SimState`` for battle #``battle_index``.

        As rstbatl.c does: a freshly loaded map and every register reset
        except R_WINS, which ``previous`` (the battle before) hands on.
        The game's generator is seeded once, before the first battle.
        """
        if args.seed is not None and battle_index == 0:
            import random as _rnd
            _rnd.seed(args.seed)
            from omega_sim.sim import rng as _game_rng
            _game_rng.seed(args.seed)
        wins = [t.wins for t in previous.tanks] if previous is not None else None
        state = SimState(battlefield, tank_data_list, teams=teams,
                         scan_table=game_data.scantbl,
                         start_squares=start_squares, wins=wins)
        if code_trace is not None:
            # Wire the live trace to the VM dispatch hook. Clearing
            # the per-tank buffers here means the new battle doesn't
            # open with stale opcodes from the previous matchup.
            code_trace.clear()
            state.trace_hook = code_trace.hook
        return state

    print('Initializing simulation...')
    state = make_state(0)

    if args.web:
        # Web preview mode: PIL renderer + tiny HTTP server, no SDL2.
        # The simulation runs in a background thread; the main thread
        # just blocks on KeyboardInterrupt. Designed for the Claude
        # Code Preview integration but also works in any browser.
        from omega_sim.render.web_renderer import WebRenderer
        from omega_sim.render.web_server import WebPreviewServer
        web_renderer = WebRenderer(game_data, state, scale=args.scale,
                                   code_trace=code_trace)

        # ``next_battle_factory`` is called by the sim thread each time
        # a battle ends while more battles remain in the lineup. It
        # returns (new_state, None) or (None, None) to stop.
        def advance_battle(current_battle_index, current_state=None):
            nxt = current_battle_index + 1
            if nxt >= total_battles:
                return None
            print(f'Starting battle {nxt + 1}/{total_battles}...')
            # R_WINS carries over from the battle that just ended.
            return make_state(nxt, current_state or server.runner.state)

        # The web runner owns its tick loop, so the .SIM write-back
        # rides on the tick function: one tick, then simidle()'s test
        # for the end of the battle. ``record_and_save`` ignores the
        # second call for the same battle.
        tick = run_one_tick
        if on_battle_end is not None:
            tick = tick_with_battle_end(run_one_tick, on_battle_end)

        server = WebPreviewServer(
            state=state, renderer=web_renderer, run_one_tick=tick,
            host=args.web_host, port=args.web_port,
            ticks_per_frame=args.speed,
            advance_battle=advance_battle,
        )
        server.start()
        if total_battles > 1:
            print(f'Running {total_battles} battles at {server.url}  '
                  f'(Ctrl-C to stop)')
        else:
            print(f'Battle running at {server.url}  (Ctrl-C to stop)')
        try:
            server.serve_forever()
        finally:
            server.stop()
        return

    from omega_sim.render.renderer import Renderer
    print('Starting renderer...')
    renderer = Renderer(game_data, state, scale=args.scale,
                        code_trace=code_trace)
    controls = 'SPACE=pause, TAB=switch view, S=satellite, +/-=speed, ESC=quit'
    if code_trace is not None:
        controls += ', C=code view'
    print(f'Battle starting! Controls: {controls}')
    if total_battles > 1:
        print(f'Lineup: {total_battles} battles queued from {args.sim}.SIM')
    try:
        _run_sdl2_multi_battle(renderer, make_state, total_battles, args.speed,
                               on_battle_end=on_battle_end)
    finally:
        renderer.cleanup()
    print('Done.')


def _run_sdl2_multi_battle(renderer, make_state, total_battles,
                           ticks_per_frame, on_battle_end=None):
    """Run ``total_battles`` battles back-to-back in the SDL2 window.

    Each battle gets its own ``SimState`` via ``make_state(idx)``. When
    a battle ends, we pause briefly on the winner screen (ENTER or
    SPACE advances immediately; after 120 frames / ~2 seconds of the
    post-battle pause we auto-advance), rebuild the state for the next
    battle, and rebind the renderer. ESC still quits at any time.

    When ``total_battles == 1`` this collapses to the old single-battle
    behavior — the post-battle screen just stays up until the user
    quits, matching the prior semantics.
    """
    battle_index = 0
    state = renderer.state  # set by make_state(0) in main()
    while battle_index < total_battles:
        keep_running = _run_sdl2_battle(
            state, renderer, ticks_per_frame,
            battle_index=battle_index, total_battles=total_battles,
            on_battle_end=on_battle_end,
        )
        if not keep_running:
            return
        battle_index += 1
        if battle_index >= total_battles:
            return
        state = make_state(battle_index, state)
        renderer.state = state
        print(f'\n--- Battle {battle_index + 1}/{total_battles} starting ---')


def _run_sdl2_battle(state, renderer, ticks_per_frame, *,
                     battle_index=0, total_battles=1, on_battle_end=None):
    """Drive the SDL2 event/tick/draw loop for a single battle.

    Returns ``True`` if the caller should proceed to the next battle
    (user didn't quit) and ``False`` if the user quit mid-battle.
    """
    paused = False
    running = True
    battle_over = False
    # Frames spent on the post-battle "winner" screen before the multi-
    # battle wrapper auto-advances. Only relevant when there ARE more
    # battles queued; the last battle stays up until the user quits.
    post_frames = 0
    post_frame_budget = 120  # ~2 seconds at 60 FPS
    has_more = battle_index + 1 < total_battles

    while running:
        for event_type, event_data in renderer.poll_events():
            if event_type == 'QUIT':
                running = False
                return False
            elif event_type == 'KEY':
                key = event_data
                if key == 'ESCAPE':
                    running = False
                    return False
                elif key == 'SPACE':
                    if battle_over and has_more:
                        # SPACE on the winner screen skips the auto-
                        # advance delay rather than toggling pause.
                        return True
                    paused = not paused
                    print('PAUSED' if paused else 'RESUMED')
                elif key in ('RETURN', 'ENTER'):
                    if battle_over and has_more:
                        return True
                elif key == 'TAB':
                    state.tracked_tank = (state.tracked_tank + 1) % len(state.tanks)
                    print(f'Tracking: {state.tanks[state.tracked_tank].name}')
                elif key == 'PLUS' or key == 'EQUALS':
                    ticks_per_frame = min(100, ticks_per_frame + 1)
                elif key == 'MINUS':
                    ticks_per_frame = max(1, ticks_per_frame - 1)
                elif key == 'S':
                    renderer.toggle_satellite()
                elif key == 'C':
                    renderer.toggle_code()
            elif event_type == 'CLICK':
                # Let the renderer claim UI-button clicks. Currently
                # only the CODE toggle is clickable; future clickable
                # controls slot in here without touching main.py.
                x, y = event_data
                renderer.handle_click(x, y)

        if not paused and not battle_over:
            for _ in range(ticks_per_frame):
                run_one_tick(state)
                if state.simover():
                    battle_over = True
                    tag = f'Battle {battle_index + 1}/{total_battles}' \
                        if total_battles > 1 else 'BATTLE OVER'
                    print(f'\n=== {tag} === {score_battle(state)}')
                    if on_battle_end is not None:
                        # simchar.c:130: the .SIM goes back to disk here.
                        on_battle_end(state)
                    break

        if battle_over and has_more:
            post_frames += 1
            if post_frames >= post_frame_budget:
                return True

        renderer.draw_frame()
        renderer.present()
        renderer.delay(16)  # ~60 FPS

    return False


def _run_headless(args, game_data, tank_data_list, teams, battlefield_name):
    """Drive a battle (or a full .SIM lineup) with no renderer at all.

    Returns 0 on success, a non-zero shell-style exit code on any
    argument/config problem. Output goes to stdout so CI and the
    regression tests can capture it.
    """
    from omega_sim.tools.battle import (
        build_state, outcome_line, run_headless_battle,
    )
    from omega_sim.tools.sim_runner import (
        SAVE_TO_SOURCE, format_sim_scoreboard, run_sim_file, sim_roster,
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
            print(f'[{i:3d}/{total}] {outcome_line(battle)}  '
                  f'ticks={battle.ticks}', flush=True)

        battles = max(1, args.battles)
        print(f'Running {args.sim}.SIM: {len(names)} tanks, '
              f'{battles} battle(s)')
        result = run_sim_file(
            game_data, sim, battles=battles,
            max_ticks=args.max_ticks, seed=args.seed,
            save_path=None if args.no_save_sim else SAVE_TO_SOURCE,
            progress=progress,
        )
        resolved_teams = [t for t, _place in sim_roster(sim)[1]]
        print()
        print(format_sim_scoreboard(result, names, resolved_teams))
        if result.saved_to:
            print(f'Saved {args.sim}.SIM after each battle '
                  f'({result.saves}x) → {result.saved_to}')
        else:
            print(f'{args.sim}.SIM not written (--no-save-sim)')
        return 0

    # --tankN path: run exactly one battle and print its outcome.
    # Reuses ``build_state`` so seed semantics match the tournament
    # runner and the golden tests.
    tank_names = [td.name for td in tank_data_list]
    battles = max(1, args.battles)
    if battles > 1 and args.record:
        raise SystemExit('--record supports a single battle only')
    wins = None
    start_squares = start_positions = None
    for b in range(battles):
        state = build_state(
            game_data, tank_names, battlefield_name,
            teams=teams, seed=args.seed if b == 0 else None, wins=wins,
            tank_data_list=tank_data_list,
        )
        if args.record:
            # Snapshot the placement before the first tick moves the
            # tanks off their start squares; a record pins it so a
            # replay can tell "setup diverged" from "the VM diverged".
            from omega_sim.tools.replay import start_snapshot
            start_squares, start_positions = start_snapshot(state)
        result = run_headless_battle(state, max_ticks=args.max_ticks)
        wins = [t.wins for t in state.tanks]
        if battles > 1:
            print(f'[{b + 1:3d}/{battles}] {outcome_line(result)}  '
                  f'ticks={result.ticks}', flush=True)

    # Optional --record: recompute the data hashes + assemble a
    # BattleRecord and write it out. We can't use ``record_battle``
    # from replay.py here because that would run the battle a second
    # time — instead we hand the result we already have to the shared
    # ``build_record``, so both paths write the same fields.
    if args.record:
        from omega_sim.tools.replay import (
            build_record, hash_battlefield, hash_pcode, save_record,
        )
        hashes = [hash_pcode(td.pcode) for td in tank_data_list]
        record = build_record(
            seed=args.seed,
            battlefield=battlefield_name,
            tank_names=tank_names,
            teams=list(teams),
            max_ticks=args.max_ticks,
            tank_pcode_hashes=hashes,
            battlefield_hash=hash_battlefield(
                game_data.load_battlefield(battlefield_name)),
            start_squares=start_squares,
            start_positions=start_positions,
            result=result,
        )
        save_record(record, args.record)
        print(f'Recorded battle → {args.record}')
    print(f'Battlefield: {battlefield_name}')
    print(f'Ticks: {result.ticks}  timed_out={result.timed_out}')
    print(f'Outcome: {outcome_line(result)}')
    for i, o in enumerate(result.outcomes):
        dmg = (o.armor_dmg + o.int_dmg + o.tread_dmg
               + o.scan_dmg + o.weap_dmg)
        if o.destroyed:
            status = 'DEAD '
        elif not o.alive:
            status = 'EMPTY'        # out of fuel: out of the battle
        else:
            status = 'ALIVE'
        place = (f' place={result.placings[i] + 1}'
                 if result.placings else '')
        print(f'  {o.name:<12} team={o.team} {status} '
              f'fuel={o.fuel:3d} dmg={dmg:3d}{place} wins={o.wins}')
    return 0


def _run_tournament(args, game_data):
    """Run a round-robin tournament from ``main.py`` flags.

    Mirrors the standalone ``omega_sim.tools.tournament_cli`` entry
    point but reads its arguments from the unified ``main.py`` parser
    so users don't have to remember a separate command line. Always
    headless — a 28-battle round-robin would otherwise sit silent for
    minutes inside the SDL2/web renderer.

    Returns ``0`` on success, a non-zero exit code on argument errors
    so CI scripts can detect bad invocations.
    """
    import glob
    from omega_sim.tools.battle import DEFAULT_MAX_TICKS
    from omega_sim.tools.tournament import (
        format_matrix, format_ranking_table, match_tag, run_tournament,
    )

    if args.tournament_all:
        # Discover every .TN file in the disk path. Sorted so the
        # tournament is byte-deterministic given a fixed disk image.
        paths = sorted(glob.glob(os.path.join(args.disk_path, '*.TN')))
        tank_names = [os.path.splitext(os.path.basename(p))[0] for p in paths]
    else:
        tank_names = [t.strip().upper()
                      for t in args.tournament.split(',') if t.strip()]

    if len(tank_names) < 2:
        print(f'error: tournament needs at least 2 tanks (got {len(tank_names)})',
              file=sys.stderr)
        return 2

    max_ticks = args.max_ticks if args.max_ticks else DEFAULT_MAX_TICKS
    seed = args.seed if args.seed is not None else 42  # stable default

    print(f'Tournament: {len(tank_names)} tanks × {args.tournament_rounds} '
          f'round(s) on {args.battlefield}  (seed={seed})')

    def progress(n, total, a, b, result):
        tag = match_tag(a, b, result)
        print(f'[{n:3d}/{total}] {a:<12} vs {b:<12} {tag:<14} '
              f'ticks={result.ticks}', flush=True)

    result = run_tournament(
        game_data, tank_names,
        battlefield_name=args.battlefield,
        rounds=args.tournament_rounds,
        max_ticks=max_ticks,
        seed=seed,
        progress=progress,
    )

    print()
    print(format_ranking_table(result))
    if args.tournament_matrix:
        print()
        print('Win matrix (row beat column):')
        print(format_matrix(result, tank_names))
    return 0


def _run_replay(record_path, game_data):
    """Replay a recorded battle and assert the outcome still matches.

    Returns 0 on a clean match, 1 on any divergence. Prints a readable
    diff to stdout so CI logs and bug reports can see which counter
    drifted.
    """
    from omega_sim.tools.replay import load_record, verify_replay

    try:
        record = load_record(record_path)
    except (OSError, ValueError) as e:
        print(f'error: {e}', file=sys.stderr)
        return 2

    print(f'Replaying {record_path} (format version {record.version}):')
    print(f'  battlefield={record.battlefield} seed={record.seed} '
          f'tanks={record.tank_names} teams={record.teams}')
    if record.start_squares is not None:
        print(f'  start squares (HQs): {record.start_squares}')
    print(f'  recorded: winner_team={record.winner_team} '
          f'ticks={record.ticks} timed_out={record.timed_out}')
    if record.winners is not None:
        names = ', '.join(record.tank_names[i] for i in record.winners
                          if 0 <= i < len(record.tank_names))
        print(f'  recorded: winners={record.winners} '
              f'({names or "nobody"}) stalled={record.stalled}')
    if record.placings is not None:
        print(f'  recorded: placings={record.placings}')

    verification = verify_replay(record, game_data)
    print(verification.format())
    return 0 if verification.success else 1


if __name__ == '__main__':
    sys.exit(main() or 0)
