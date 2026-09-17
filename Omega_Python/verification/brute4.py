"""Brute-force: omega_sim phase-4 handlers vs cfull (C-faithful)."""
import collections
import copy
import os
import random
import sys
import types

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True

import cfull
from cfull import sb
from omega_sim.sim.sim_state import SimState
from omega_sim.sim.opcodes.table import OPCODE_TABLE

PCODE_LEN = 0x8002
SCAN_OPS = (10, 13, 20, 36, 37, 58)


def rnd_reg(rnd):
    k = rnd.random()
    if k < 0.3:
        return 0
    if k < 0.7:
        return rnd.randrange(64)
    if k < 0.85:
        return rnd.randrange(101)
    return rnd.randrange(-128, 128)


def scenario(rnd, op):
    n = rnd.randint(1, 8)
    mode = rnd.random()
    teams = []
    for i in range(n):
        if mode < 0.3:
            teams.append(0)
        elif mode < 0.8:
            teams.append(rnd.choice([1, 2]))
        else:
            teams.append(rnd.choice([0, 1, 2]))
    # savesim places
    cnt = {1: 1, 2: 1}
    places = []
    for t in teams:
        if t:
            places.append(cnt[t] % 16)
            cnt[t] += 1
        else:
            places.append(0)
    if rnd.random() < 0.1:
        places = [rnd.randrange(16) if t else 0 for t in teams]
    tkteams = [sb(t | (p << 4)) for t, p in zip(teams, places)]

    dens = rnd.choice([0.0, 0.05, 0.2, 0.5])
    fld = [[(rnd.randrange(96) if rnd.random() < dens else rnd.choice([0, 1, 5, 10]))
            for _ in range(64)] for _ in range(64)]
    strty = [rnd.randrange(64), rnd.randrange(64)]
    strtx = [rnd.randrange(64), rnd.randrange(64)]
    for k in range(2):
        if rnd.random() < 0.8:
            fld[strty[k]][strtx[k]] = 83
    for _ in range(rnd.randrange(3)):
        fld[rnd.randrange(64)][rnd.randrange(64)] = rnd.choice([83, 84])

    focus = op in SCAN_OPS and rnd.random() < 0.8
    cy, cx = rnd.randrange(64), rnd.randrange(64)
    spread = rnd.choice([3, 6, 12])

    def edgey(c=None):
        if focus and c is not None:
            return max(0, min(63, c + rnd.randint(-spread, spread)))
        return rnd.choice([0, 1, 62, 63, rnd.randrange(64)]) if rnd.random() < 0.2 else rnd.randrange(64)

    tanks = []
    used = set()
    for i in range(n):
        t = cfull.Tank()
        dead = rnd.choices([0, 1, -1], [0.8, 0.1, 0.1])[0]
        while True:
            y, x = edgey(cy), edgey(cx)
            if dead < 0 and rnd.random() < 0.5:
                break
            if (y, x) not in used:
                break
        if dead >= 0:
            used.add((y, x))
        t.part = [rnd.randint(1, 10), rnd.randint(1, 10), rnd.randint(1, 10),
                  rnd.randint(0, 8), rnd.choice([0] + list(range(1, 11)) * 3)]
        t.spcl = [int(rnd.random() < 0.6) for _ in range(9)]
        t.reg = [sb(rnd_reg(rnd)) for _ in range(98)]
        t.reg[65] = 0
        s = t.part[4]
        t.reg[3] = rnd.randrange(5) if rnd.random() < 0.2 else (4 if s == 10 else (s - 1) % 3 + 1 if s else 0)
        t.reg[2] = rnd.choice([20, 35, 50, 0, 1, rnd.randrange(64)])
        t.reg[1] = rnd.randrange(8)
        t.reg[19] = rnd.randrange(8)
        t.reg[4] = rnd.choice([0, 50, 99, 100])
        t.reg[28] = rnd.choice([0, 50, 99, 100])
        t.reg[18] = rnd.choice([0, 1, 2, 50])
        t.reg[22] = x
        t.reg[23] = y
        t.reg[60] = rnd.choice([0, 0, 1])
        t.reg[61] = dead
        t.reg[64] = rnd.choice([0, 1])
        t.reg[63] = rnd.choice([0, 1, 2, 3, 4, 5, 6])
        for r in (8, 12, 16):
            t.reg[r] = sb(rnd.choice([0, rnd.randrange(1, 7), 0x80 | rnd.randrange(n + 2), rnd.randrange(256)]))
        t.reg[59] = sb(rnd.choice([0, 0, 0x10 | rnd.randrange(16), 0x20 | rnd.randrange(16),
                                   0x80 | rnd.randrange(8), rnd.randrange(256)]))
        t.reg[38] = rnd.choice([0, 1, 4])
        t.wait = 0
        t.depth = rnd.randrange(9)
        t.seg = [rnd.randrange(300) for _ in range(8)]
        t.mem = rnd.randbytes(PCODE_LEN)
        tanks.append(t)
    for t in tanks:
        if t.reg[61] >= 0:
            fld[t.reg[23]][t.reg[22]] |= 0x80
    for _ in range(rnd.randrange(2)):
        fld[rnd.randrange(64)][rnd.randrange(64)] |= 0x80
    m = cfull.Machine(tanks, tkteams, strty, strtx, fld)
    m.tkclock = [rnd.choice([1, 2, 3, 4, 200]) for _ in tanks]
    m.tmlive = [rnd.randrange(3) for _ in range(3)]
    m.numlive = rnd.randrange(n + 1)
    m.killist = []
    m.simkey = rnd.choice([0, 0, ord('A'), ord('a'), ord('1'), -5])
    m.simcur = rnd.randrange(n)
    # the operand stream: opcode already read
    pc = rnd.randrange(8)
    mem = bytearray(tanks[m.simcur].mem)
    # plausible operands
    for k in range(pc, pc + 8):
        mem[k] = rnd.choice([rnd.randrange(8), rnd.randrange(256), 0x80 | rnd.randrange(48, 107),
                             0x80 | rnd.randrange(32), 0, 1, 2])
    if op in (64, 66, 67):
        mem[pc + 1] = rnd.choice([0, 1, 2, 3, 4, 5, 6, 200])
    tanks[m.simcur].mem = bytes(mem)
    m.simpc = pc
    return m, teams, places


def to_python(m, teams, places):
    tds = []
    for t in m.tanks:
        tds.append(types.SimpleNamespace(
            name='T', tank_class=t.part[0], fuel_cells=t.part[1],
            drive_system=t.part[2], weapon=t.part[3], scanner=t.part[4],
            special_items=[bool(v) for v in t.spcl], pcode=t.mem))
    positions = [(t.reg[23] & 63, t.reg[22] & 63) for t in m.tanks]
    st = SimState([[0] * 64 for _ in range(64)], tds,
                  teams=list(teams), places=list(places), positions=positions,
                  start_squares=((m.strty[0], m.strtx[0]), (m.strty[1], m.strtx[1])))
    st.battlefield.grid = [row[:] for row in m.fld]
    st.strty = list(m.strty)
    st.strtx = list(m.strtx)
    for i, (t, pt) in enumerate(zip(m.tanks, st.tanks)):
        pt.vars = [v & 0xFF for v in t.reg[:64]]
        pt.commlink = t.reg[64] & 0xFF
        pt.user_vars[:32] = [v & 0xFF for v in t.reg[66:98]]
        pt.needed_cycles = t.wait
        pt.call_stack = list(t.seg[:t.depth])
        pt.fuel_cycle_weight = m.tkclock[i]
        pt.pc = 0
    st.tmlive = list(m.tmlive)
    st.numlive = m.numlive
    st.killist = list(m.killist)
    st.simkey = m.simkey
    st.tanks[m.simcur].pc = m.simpc
    return st


def snapshot_c(m):
    out = []
    for i, t in enumerate(m.tanks):
        stack = t.seg[:t.depth]
        out.append((tuple(v & 0xFF for v in t.reg), t.wait, tuple(stack), m.tkclock[i]))
    return (tuple(out), m.simpc, tuple(m.tmlive), m.numlive, tuple(m.killist),
            m.simkey, tuple(tuple(r) for r in m.fld))


def snapshot_py(st, cur):
    out = []
    for t in st.tanks:
        reg = list(t.vars) + [t.commlink & 0xFF, 0] + [v & 0xFF for v in t.user_vars[:32]]
        out.append((tuple(reg), t.needed_cycles, tuple(t.call_stack), t.fuel_cycle_weight))
    return (tuple(out), st.tanks[cur].pc, tuple(st.tmlive), st.numlive,
            tuple(st.killist), st.simkey, tuple(tuple(r) for r in st.battlefield.grid))


def run(trials, seed, ops=cfull.OPS):
    rnd = random.Random(seed)
    stats = collections.Counter()
    bad = collections.defaultdict(list)
    for k in range(trials):
        op = ops[k % len(ops)]
        m, teams, places = scenario(rnd, op)
        st = to_python(m, teams, places)
        cur = m.simcur
        try:
            m.dispatch(op)
        except IndexError:
            stats['C INVGet error (skipped)'] += 1
            continue
        c = snapshot_c(m)
        OPCODE_TABLE[op](st, st.tanks[cur])
        p = snapshot_py(st, cur)
        if c == p:
            stats[op, 'ok'] += 1
        else:
            stats[op, 'BAD'] += 1
            if len(bad[op]) < 2:
                diff = []
                for i, (a, b) in enumerate(zip(c[0], p[0])):
                    if a != b:
                        regd = [(r, a[0][r], b[0][r]) for r in range(98) if a[0][r] != b[0][r]]
                        diff.append((i, regd, a[1:], b[1:]))
                bad[op].append(dict(cur=cur, tanks=diff, rest=[(x, y) for x, y in zip(c[1:6], p[1:6]) if x != y],
                                    grid=c[6] != p[6]))
    return stats, bad


if __name__ == '__main__':
    trials = int(sys.argv[1]) if len(sys.argv) > 1 else 20000
    ops = cfull.OPS if len(sys.argv) < 4 else [int(x) for x in sys.argv[3].split(',')]
    stats, bad = run(trials, int(sys.argv[2]) if len(sys.argv) > 2 else 1, ops)
    okc = sum(v for k, v in stats.items() if k[-1] == 'ok')
    badc = sum(v for k, v in stats.items() if k[-1] == 'BAD')
    print('ok', okc, 'bad', badc, {k: v for k, v in stats.items() if not isinstance(k, tuple)})
    for op, v in bad.items():
        print('op', op, stats[op, 'BAD'], v[:1])
