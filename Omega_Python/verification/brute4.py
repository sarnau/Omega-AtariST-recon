"""Brute-force: every omega_sim handler against cfull (C-faithful).

Each trial builds a random legal battle, runs one handler -- an opcode
of operand.c's optab[], or one of cfull.PSEUDO's per-pass steps -- on
both machines from the same rand.c seed, and compares the whole state.
See README.md for what is covered and for what "legal" means here.
"""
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
from omega_sim.sim import rng, vm
from omega_sim.sim.sim_state import SimState
from omega_sim.sim.opcodes.movement import process_movement
from omega_sim.sim.opcodes.table import OPCODE_TABLE

PCODE_LEN = 0x8002
SCAN_OPS = (10, 13, 20, 36, 37, 58)
# the handlers that aim at a square a scan left behind, and the mover
FOCUS_OPS = SCAN_OPS + (3, 11, 12, 30, 43, 44, 47, 48, 57, 90, 91, 92, 99,
                        'move')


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

    focus = op in FOCUS_OPS and rnd.random() < 0.8
    cy, cx = rnd.randrange(64), rnd.randrange(64)
    spread = rnd.choice([1, 2, 3, 6, 12])

    def edgey(c=None):
        if focus and c is not None:
            return max(0, min(63, c + rnd.randint(-spread, spread)))
        return rnd.choice([0, 1, 62, 63, rnd.randrange(64)]) if rnd.random() < 0.2 else rnd.randrange(64)

    tanks = []
    used = set()
    for i in range(n):
        t = cfull.Tank()
        dead = rnd.choices([0, 1, -1], [0.8, 0.1, 0.1])[0]
        for _ in range(64):     # a tight spread can run out of squares
            y, x = edgey(cy), edgey(cx)
            if dead < 0 and rnd.random() < 0.5:
                break
            if (y, x) not in used:
                break
        if dead >= 0:
            used.add((y, x))
        # A part of 0 is "not fitted", which tnkmove, oprot and dofire all
        # test; the chassis is the one part the damage tables index as
        # `class - 1', so it stays 1..10.
        t.part = [rnd.randint(1, 10), rnd.randint(1, 10),
                  rnd.choice([0] + list(range(1, 11)) * 6),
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
        # Everything the engine itself writes goes through INVSet and is
        # 0..100; the squares a scan leaves behind are on the board and
        # setdest clamps the destination pair to 0..MAPLAST.
        for r in (17, 24, 25, 37):
            t.reg[r] = rnd.choice([0, 1, 50, 99, 100, rnd.randrange(101)])
        for r in (5, 6, 9, 10, 13, 14, 42, 43):
            t.reg[r] = rnd.choice([0, rnd.randrange(64), rnd.randrange(101)])
        t.reg[21] = rnd.randrange(64)
        t.reg[20] = rnd.randrange(64)
        if op == 'move' and rnd.random() < 0.9:
            t.reg[21] = max(0, min(63, y + rnd.randint(-3, 3)))
            t.reg[20] = max(0, min(63, x + rnd.randint(-3, 3)))
        t.reg[60] = rnd.choice([0, 0, 1])
        t.reg[61] = dead
        t.reg[64] = rnd.choice([0, 1])
        t.reg[63] = rnd.choice([0, 1, 2, 3, 4, 5, 6])
        for r in (8, 12, 16):
            t.reg[r] = sb(rnd.choice([0, rnd.randrange(1, 7), 0x80 | rnd.randrange(n + 2), rnd.randrange(256)]))
        t.reg[59] = sb(rnd.choice([0, 0, 0x10 | rnd.randrange(16), 0x20 | rnd.randrange(16),
                                   0x80 | rnd.randrange(8), rnd.randrange(256)]))
        t.reg[38] = rnd.choice([0, 1, 4])
        # simexec only runs an opcode with tr_wait at 0, but the tanks a
        # handler reaches across to owe whatever they owe.
        t.wait = rnd.choice([0, 1, 7, 40, 255])
        t.depth = rnd.randrange(9)
        t.seg = [rnd.randrange(300) for _ in range(8)]
        t.mem = rnd.randbytes(PCODE_LEN)
        tanks.append(t)
    # Aim the squares a scan leaves behind at real tanks now and then,
    # the way a SCAN followed by a FIRE or a TURN TO FACE does.
    for t in tanks:
        for xr, yr in ((5, 6), (9, 10), (13, 14), (42, 43)):
            if rnd.random() < 0.35:
                o = tanks[rnd.randrange(n)]
                t.reg[xr] = o.reg[22]
                t.reg[yr] = o.reg[23]
    for t in tanks:
        if t.reg[61] >= 0:
            fld[t.reg[23]][t.reg[22]] |= 0x80
    if rnd.random() < 0.1:
        fld[rnd.randrange(64)][rnd.randrange(64)] |= 0x80
    m = cfull.Machine(tanks, tkteams, strty, strtx, fld)
    m.tkclock = [rnd.choice([1, 2, 3, 4, 200]) for _ in tanks]
    m.tmlive = [rnd.randrange(3) for _ in range(3)]
    m.stalltm = rnd.choice([0, 1, 4000])
    # killist[] is written at numtank - numlive, so the roll and the
    # count go together: k tanks already booked out.
    k = rnd.randrange(n + 1) if rnd.random() < 0.3 else 0
    m.killist = rnd.sample(range(n), k)
    m.numlive = n - k
    m.simkey = rnd.choice([0, 0, ord('A'), ord('a'), ord('1'), -5])
    m.simcur = rnd.randrange(n)
    tanks[m.simcur].wait = 0
    # the operand stream: opcode already read
    pc = rnd.randrange(8)
    mem = bytearray(tanks[m.simcur].mem)
    # plausible operands
    for k in range(pc, pc + 8):
        # a literal, a system-variable operand, a user-variable one, and
        # the 32..47 form opval reads past tr_reg[] into tr_mem
        mem[k] = rnd.choice([rnd.randrange(8), rnd.randrange(256), 0x80 | rnd.randrange(48, 107),
                             0x80 | rnd.randrange(32), 0x80 | rnd.randrange(32, 48), 0, 1, 2])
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
    st.stalltm = m.stalltm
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
            m.simkey, tuple(tuple(r) for r in m.fld), cfull.get_seed(),
            m.stalltm)


def snapshot_py(st, cur):
    out = []
    for t in st.tanks:
        reg = list(t.vars) + [t.commlink & 0xFF, 0] + [v & 0xFF for v in t.user_vars[:32]]
        out.append((tuple(reg), t.needed_cycles, tuple(t.call_stack), t.fuel_cycle_weight))
    return (tuple(out), st.tanks[cur].pc, tuple(st.tmlive), st.numlive,
            tuple(st.killist), st.simkey,
            tuple(tuple(r) for r in st.battlefield.grid), rng.get_seed(),
            st.stalltm)


def _step(op, m, st, cur, rnd, rseed):
    """Run one handler on both sides and return the two snapshots.

    Both machines draw from rand.c's one generator, so each side starts
    the step from the same rseed and the snapshot carries the seed: a
    model that draws a different number of times is a mismatch.  The
    last two results are whatever the step answers besides the state.
    """
    if op == 'fldok':                   # fldok.c, the placement predicate
        y, x = rnd.randrange(64), rnd.randrange(64)
        t = rnd.choice([-1, -1, rnd.randrange(len(m.tanks) + 1)])
        cfull.seed(rseed)
        rc = bool(m.fldok(y, x, t))
        c = snapshot_c(m)
        rng.seed(rseed)
        rp = bool(st.fldok(y, x, t))
        return c, snapshot_py(st, cur), rc, rp
    cfull.seed(rseed)
    if op == 'move':                    # tnkmove.c, the per-pass mover
        rc = bool(m.tnkmove())
    elif op == 'kill':                  # simkill.c and explode.c
        m.simkill()
        rc = None
    elif op == 'dist':                  # tnkdist.c, the eight distances
        m.tnkdist(cur)
        rc = None
    else:
        m.dispatch(op)
        rc = None
    c = snapshot_c(m)
    rng.seed(rseed)
    if op == 'move':
        rp = bool(process_movement(st, st.tanks[cur], cur))
    elif op == 'kill':
        vm._process_deaths(st)
        rp = None
    elif op == 'dist':
        vm.update_scanner_distances(st.tanks[cur])
        rp = None
    else:
        OPCODE_TABLE[op](st, st.tanks[cur])
        rp = None
    return c, snapshot_py(st, cur), rc, rp


ALL = cfull.OPS + cfull.PSEUDO


def run(trials, seed, ops=ALL):
    rnd = random.Random(seed)
    stats = collections.Counter()
    bad = collections.defaultdict(list)
    for k in range(trials):
        op = ops[k % len(ops)]
        m, teams, places = scenario(rnd, op)
        st = to_python(m, teams, places)
        cur = m.simcur
        rseed = rnd.randrange(1 << 32)
        try:
            c, p, rc, rp = _step(op, m, st, cur, rnd, rseed)
        except IndexError:
            stats['C INVGet error (skipped)'] += 1
            continue
        if c == p and rc == rp:
            stats[op, 'ok'] += 1
        else:
            stats[op, 'BAD'] += 1
            if len(bad[op]) < 2:
                diff = []
                for i, (a, b) in enumerate(zip(c[0], p[0])):
                    if a != b:
                        regd = [(r, a[0][r], b[0][r]) for r in range(98) if a[0][r] != b[0][r]]
                        diff.append((i, regd, a[1:], b[1:]))
                bad[op].append(dict(trial=k, seed=seed, rseed=rseed, cur=cur, tanks=diff,
                                    rest=[(x, y) for x, y in zip(c[1:6], p[1:6]) if x != y],
                                    grid=c[6] != p[6], rand=(c[7], p[7]),
                                    stalltm=(c[8], p[8]), ret=(rc, rp)))
    return stats, bad


def _parse_ops(text):
    return [x if x in cfull.PSEUDO else int(x) for x in text.split(',')]


if __name__ == '__main__':
    trials = int(sys.argv[1]) if len(sys.argv) > 1 else 20000
    ops = ALL if len(sys.argv) < 4 else _parse_ops(sys.argv[3])
    stats, bad = run(trials, int(sys.argv[2]) if len(sys.argv) > 2 else 1, ops)
    okc = sum(v for k, v in stats.items() if k[-1] == 'ok')
    badc = sum(v for k, v in stats.items() if k[-1] == 'BAD')
    print('ok', okc, 'bad', badc, {k: v for k, v in stats.items() if not isinstance(k, tuple)})
    for op, v in bad.items():
        print('op', op, stats[op, 'BAD'], v[:1])
