"""At tick 900,000 of each timeout battle: where is OGRE's program, what is ahead."""
import json, sys, collections
from multiprocessing import Pool
sys.path.insert(0, '.')
import run_rr
from omega_sim.tools.battle import build_state, run_headless_battle

def job(r):
    st = build_state(run_rr._gd, [r['a'], r['b']], r['map'], teams=[0, 0], seed=r['seed'])
    h = collections.Counter()
    oi = [r['a'], r['b']].index('OGRE')
    def hook(s):
        if s.tick_count > 900000:
            h[s.tanks[oi].pc] += 1
        return s.tick_count >= 920000
    run_headless_battle(st, max_ticks=920001, tick_hook=hook)
    t = st.tanks[oi]
    return (r['map'], r['seed'], sorted(h)[:3], sorted(h)[-3:], t.get_var('OBSTACLETYPE'), t.get_var('ENEMYDIST'), t.get_var(59))

if __name__ == '__main__':
    rs = [json.loads(l) for f in ('austin.jsonl', 'houston.jsonl') for l in open(f)]
    rs = [r for r in rs if r['res'] == 'timeout']
    with Pool(16, initializer=run_rr._init) as p:
        for x in p.imap_unordered(job, rs):
            print(x, flush=True)
