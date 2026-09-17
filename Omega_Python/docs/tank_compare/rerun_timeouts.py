"""Re-run the tick-budget timeouts with a 10,000,000-tick budget."""
import json, sys, time
from multiprocessing import Pool
sys.path.insert(0, '.')
import run_rr
from omega_sim.tools.battle import build_state, run_headless_battle

def job(r):
    st = build_state(run_rr._gd, [r['a'], r['b']], r['map'], teams=[0, 0], seed=r['seed'])
    t0 = time.time()
    res = run_headless_battle(st, max_ticks=10_000_000)
    return (r['map'], r['a'], r['b'], r['seed'], res.timed_out, res.stalled, res.winners, res.ticks,
            [(o.fuel, o.destroyed) for o in res.outcomes], round(time.time() - t0))

if __name__ == '__main__':
    rs = [json.loads(l) for f in ('austin.jsonl', 'houston.jsonl') for l in open(f)]
    rs = [r for r in rs if r['res'] == 'timeout']
    with Pool(16, initializer=run_rr._init) as p:
        for x in p.imap_unordered(job, rs):
            print(x, flush=True)
