import random, sys, collections
import brute4, cfull
from omega_sim.sim import vm
rnd = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
stats = collections.Counter()
for k in range(int(sys.argv[1])):
    m, teams, places = brute4.scenario(rnd, 58)
    cur = m.simcur
    n = len(m.tanks)
    # a lock on some tank index < n most of the time
    m.tanks[cur].reg[59] = cfull.sb(rnd.choice([0x10, 0x20, 0x30, 0x80, 0x00]) | rnd.randrange(n if rnd.random() < 0.95 else 16))
    st = brute4.to_python(m, teams, places)
    try:
        rc = m.scnlock()
    except IndexError:
        stats['C error'] += 1
        continue
    rp = vm.scanner_lock_calculation(st, st.tanks[cur])
    same = brute4.snapshot_c(m)[:1] == brute4.snapshot_py(st, cur)[:1] and bool(rc) == bool(rp)
    stats['ok' if same else 'BAD'] += 1
    stats['tracked'] += bool(rc)
print(dict(stats))
