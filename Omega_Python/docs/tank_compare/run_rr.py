"""Parallel round robin, identical in seeding and slot order to
omega_sim.tools.tournament.run_tournament (seed + match_index, roster
order swapped on odd rounds, teams [0, 0], no HQ), but recording
stalemates and timeouts separately and how the loser left the battle.

usage: run_rr.py MAP SEED ROUNDS OUT.jsonl
"""
import json, os, sys, time
from multiprocessing import Pool

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
sys.path.insert(0, REPO)

TANKS = ['OGRE', 'EIDOLON', 'PANDA', 'MIRAGE', 'BUSTER', 'DINKY', 'DUCKY',
         'INTREPID', 'HUNTER', 'SCOUT', 'STRIKER', 'WANDER', 'VIPER']
if os.environ.get('TANKS'):
    TANKS = os.environ['TANKS'].split(',')
_gd = None


def _init():
    global _gd
    import io, contextlib
    from omega_sim.data.game_data import GameData
    with contextlib.redirect_stdout(io.StringIO()):
        _gd = GameData(os.path.join(REPO, 'disk'), load_assets=False)


def job(args):
    mp, a, b, seed, idx = args
    from omega_sim.tools.battle import build_state, run_headless_battle, DEFAULT_MAX_TICKS
    st = build_state(_gd, [a, b], mp, teams=[0, 0], seed=seed)
    r = run_headless_battle(st, max_ticks=DEFAULT_MAX_TICKS)
    if r.timed_out:
        res = 'timeout'
    elif r.stalled:
        res = 'stalemate'
    else:
        aw, bw = 0 in r.winners, 1 in r.winners
        res = 'draw' if aw == bw else ('a' if aw else 'b')
    outs = [dict(destroyed=bool(o.destroyed), fuel=o.fuel, alive=o.alive,
                 armor=o.armor_dmg, intd=o.int_dmg) for o in r.outcomes]
    return dict(idx=idx, map=mp, a=a, b=b, seed=seed, res=res,
                ticks=r.ticks, out=outs)


def main():
    mp, seed, rounds, out = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
    jobs = []
    n = 0
    for i in range(len(TANKS)):
        for j in range(i + 1, len(TANKS)):
            for r in range(rounds):
                a, b = (TANKS[i], TANKS[j]) if r % 2 == 0 else (TANKS[j], TANKS[i])
                jobs.append((mp, a, b, seed + n, n))
                n += 1
    t0 = time.time()
    with Pool(int(os.environ.get('NPROC', os.cpu_count())), initializer=_init) as p, open(out, 'w') as f:
        for rec in p.imap_unordered(job, jobs, chunksize=8):
            f.write(json.dumps(rec) + '\n')
    print(f'{mp}: {len(jobs)} battles in {time.time() - t0:.1f}s', flush=True)


if __name__ == '__main__':
    main()
