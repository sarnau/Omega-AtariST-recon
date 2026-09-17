"""Scanning and the remaining opcode handlers against recon/omega.

doscan.c (every SCAN FOR and DETECT), cansee.c, scnfor.c, fireops.c
(detects, comclr, comcpy), lokscan.c, launscn.c, jamscan.c, ifscan.c,
comlink.c, simthen.c, ifops.c, ifnot.c, ifobj.c, ifrange.c, ifkey.c and
the invalid-opcode rule of simexec.c.

``CDoscan`` below is a second, independent copy of doscan.c working on
the raw SCANTBL.DAT bytes; ``SweepAgainstCTest`` compares it with the
simulator over seeded random boards.
"""

import random
import struct
import unittest

from tests.opcodes._common import empty_grid, fake_tank_data, set_pcode

from omega_sim.config import HIT_DAMAGE_RAW, TILE_TO_TYPE
from omega_sim.sim import vm
from omega_sim.sim.opcodes.scanning._scantbl_data import RAW as SCANTBL
from omega_sim.sim.opcodes.table import OPCODE_TABLE
from omega_sim.sim.sim_state import SimState

SI_COMMLINK, SI_LOCK, SI_LISTENER, SI_JAMMER, SI_LAUNCHER = 1, 3, 4, 5, 6
R_OBJTYPE, R_ENEMYTYPE, R_OBSTACLETYPE, R_RANDOMNUM = 8, 12, 16, 45
DEBRIS = 81     # TR_BLAST, terrtyp 3
WATER = 44      # terrtyp 2
TREE = 54       # terrtyp 4
HQ, RUIN = 83, 84


def _specials(*items):
    s = [False] * 9
    for i in items:
        s[i] = True
    return s


def _state(positions, teams=None, grid=None, start_squares=None, **kw):
    tanks = [fake_tank_data(name=f'T{i}', **kw) for i in range(len(positions))]
    return SimState(grid or empty_grid(), tanks,
                    teams=teams or [0] * len(positions),
                    positions=list(positions), start_squares=start_squares)


def _label(target=0x20):
    return [(target >> 8) & 0xFF, target & 0xFF]


# ------------------------------------------------------------------ C copy

_TT = list(TILE_TO_TYPE) + list(HIT_DAMAGE_RAW)     # operand.c terrtyp[] + hitdmg


def _sb(v):
    v &= 0xFF
    return v - 256 if v > 127 else v


class CDoscan:
    """doscan.c's sweep (lines 105-186) on C-shaped data.

    ``fld`` is the map (bit 7 the tank bit), ``tanks`` a list of
    (row, col, isdead), ``tkteams`` the signed simcpu bytes.
    """

    def __init__(self, fld, tanks, tkteams, strty, strtx):
        self.fld, self.tanks = fld, tanks
        self.tkteams, self.strty, self.strtx = tkteams, strty, strtx

    def tnkhere(self, y, x):
        for i, (r, c, dead) in enumerate(self.tanks):
            if r == y and c == x and dead >= 0:
                return i
        return -1

    def cansee(self, r, c, r2, c2):
        sr, sc = r, c
        while True:
            dy, dx = abs(sr - r2), abs(sc - c2)
            if dy >= dx:
                n = abs(r - r2)
                if n:
                    n -= 1
                    r = r2 - n if sr < r2 else r2 + n
                    m = (n * dx + (dy >> 1)) // dy
                    c = c2 - m if sc < c2 else c2 + m
            else:
                n = abs(c - c2)
                if n:
                    n -= 1
                    c = c2 - n if sc < c2 else c2 + n
                    m = (n * dy + (dx >> 1)) // dx
                    r = r2 - m if sr < r2 else r2 + m
            if r == r2 and c == c2:
                return True
            t = self.fld[r][c]
            if t & 0x80 or _TT[t] >= 4:
                return False

    def sweep(self, cur, what, dir_, rng_, n):
        """(type or None, dist, row, col), or None for no hit."""
        (ofs,) = struct.unpack_from('>H', SCANTBL, (rng_ << 4) + (dir_ << 1))
        base = p = 80 + ofs
        sr = r1 = r2 = self.tanks[cur][0]
        sc = c1 = c2 = self.tanks[cur][1]
        team = lambda i: self.tkteams[i] & 15
        clip = lambda v: max(0, min(63, v))
        for _ in range(n):
            t = _sb(SCANTBL[p]); p += 1
            if (t & 240) == 128:
                p = base + (t & 15)
                t = _sb(SCANTBL[p]); p += 1
            r1 = clip(r1 + t)
            c1 = clip(c1 + _sb(SCANTBL[p]))
            r2 = clip(r2 + _sb(SCANTBL[p + 1]))
            c2 = clip(c2 + _sb(SCANTBL[p + 2]))
            p += 3
            r, c = r1, c1
            while True:
                t = self.fld[r][c]
                hit = None
                if t & 0x80:
                    k = self.tnkhere(r, c) if what != 3 else -1
                    if (k >= 0 and k != cur
                            and (what >= 4 or not self.tkteams[cur]
                                 or team(k) != team(cur))
                            and (what != 2 or self.cansee(sr, sc, r, c))):
                        hit = 7 if what >= 4 else k + 0x80
                elif what == 1 and _TT[t] >= 3:
                    hit = _TT[t]
                elif what == 3 and t == HQ:
                    tm = team(cur)
                    if ((not tm or (self.strty[2 - tm] == r
                                    and self.strtx[2 - tm] == c))
                            and self.cansee(sr, sc, r, c)):
                        hit = 'HQ'
                elif what >= 4 and _TT[t] >= 2:
                    hit = _TT[t]
                if hit is not None:
                    return (None if hit == 'HQ' else hit,
                            max(abs(sr - r), abs(sc - c)), r, c)
                if r < r2:
                    r += 1
                elif r > r2:
                    r -= 1
                elif c == c2:
                    break
                if c < c2:
                    c += 1
                elif c > c2:
                    c -= 1
            if ((not r1 and not r2) or (not c1 and not c2)
                    or (r1 >= 63 and r2 >= 63) or (c1 >= 63 and c2 >= 63)):
                return None
        return None


class SweepAgainstCTest(unittest.TestCase):
    """doscan.c: 0 mismatches over seeded random boards, all six kinds."""

    OPS = {1: (20, R_OBJTYPE), 2: (58, R_ENEMYTYPE), 3: (13, R_RANDOMNUM),
           4: (10, R_OBSTACLETYPE), 5: (36, R_OBSTACLETYPE),
           6: (37, R_OBSTACLETYPE)}

    def test_random_boards(self):
        rnd = random.Random(1989)
        mismatches = []
        found = 0
        for trial in range(900):
            what = trial % 6 + 1
            n = rnd.randint(2, 7)
            teams = [rnd.choice([0, 1, 2]) if rnd.random() < 0.3
                     else (1 + i % 2) for i in range(n)]
            dens = rnd.choice([0.02, 0.1, 0.3])
            grid = [[rnd.randrange(96) if rnd.random() < dens else 0
                     for _ in range(64)] for _ in range(64)]
            strty = [rnd.randrange(64), rnd.randrange(64)]
            strtx = [rnd.randrange(64), rnd.randrange(64)]
            cy, cx = rnd.randrange(64), rnd.randrange(64)
            pos, dead = [], []
            for i in range(n):
                while True:
                    y = max(0, min(63, cy + rnd.randint(-10, 10)))
                    x = max(0, min(63, cx + rnd.randint(-10, 10)))
                    if (y, x) not in pos:
                        break
                pos.append((y, x))
                dead.append(rnd.choices([0, 1, -1], [8, 1, 1])[0])
            state = _state(pos, teams, start_squares=list(zip(strty, strtx)),
                           scanner=rnd.randint(1, 10))
            g = state.battlefield.grid
            for y in range(64):
                g[y][:] = grid[y]
            for k in range(2):
                if rnd.random() < 0.8:
                    g[strty[k]][strtx[k]] = HQ
            for (y, x), d in zip(pos, dead):
                if d >= 0:
                    g[y][x] |= 0x80
            for t, d in zip(state.tanks, dead):
                t.set_var('ISDEAD', d)
            cur = rnd.randrange(n)
            me = state.tanks[cur]
            me.set_var('SCANDIR', rnd.randrange(8))
            me.set_var('TANKDIR', rnd.randrange(8))
            me.set_var('SHIELDUP', rnd.random() < 0.2)
            me.set_var('SCANRANGE', rnd.choice([20, 35, 50]))
            me.set_var('FUELLEVEL', 100)
            me.fuel_cycle_weight = 1000
            op, lastreg = self.OPS[what]
            operand = rnd.randrange(256)
            set_pcode(me, [operand])

            c = CDoscan([row[:] for row in g], [(y, x, d) for (y, x), d in zip(pos, dead)],
                        [t.tkteams for t in state.tanks], strty, strtx)
            if what >= 4:
                dir_ = {4: operand & 7 if not operand & 0x80 else None,
                        5: me.get_var('TANKDIR'), 6: me.get_var('SCANDIR')}[what]
                if dir_ is None:
                    continue        # a register operand; brute4 covers it
                expect = c.sweep(cur, what, dir_, 0, 3)
            else:
                rays = me.get_var('SCANRANGE')
                if me.shield_up:
                    rays >>= 1
                if me.get_var('SCANDIR') & 1:
                    rays <<= 1
                expect = c.sweep(cur, what, me.get_var('SCANDIR'),
                                 me.get_var('SCANANGLE'), rays)
            OPCODE_TABLE[op](state, me)
            got = (me.vars[lastreg] if what != 3 else None,
                   me.vars[lastreg - 1], me.vars[lastreg - 2],
                   me.vars[lastreg - 3])
            want = expect or ((0 if what != 3 else None), 0, 0, 0)
            if expect is not None and what != 3:
                want = (expect[0] & 0xFF,) + expect[1:]
            found += expect is not None
            if got != want:
                mismatches.append((trial, what, got, want))
        self.assertEqual(mismatches, [])
        self.assertGreater(found, 150)      # the boards do hit things


# ------------------------------------------------------------------ doscan


class ScanTest(unittest.TestCase):
    """doscan.c:67-104 and 122-181."""

    def _scan(self, state, cur, op, dir_=None):
        tank = state.tanks[cur]
        if dir_ is not None:
            tank.set_var('SCANDIR', dir_)
        set_pcode(tank, [0])
        OPCODE_TABLE[op](state, tank)
        return tank

    def test_object_scan_reports_enemy_tank_as_ft_tank(self):
        # doscan.c:123-135: a tank square is FT_TANK + tank, and the
        # terrain under it is never looked at.
        grid = empty_grid()
        grid[30][35] = DEBRIS
        state = _state([(30, 30), (30, 35)], teams=[1, 2], grid=grid)
        t = self._scan(state, 0, 20, dir_=2)
        self.assertEqual(t.get_var('OBJTYPE'), 0x81)
        self.assertEqual((t.get_var('OBJDIST'), t.get_var('OBJY'),
                          t.get_var('OBJX')), (5, 30, 35))

    def test_object_scan_skips_allies_and_their_squares(self):
        # doscan.c:127-130: a team tank passes over team-mates, and the
        # debris under the ally is not reported either.
        grid = empty_grid()
        grid[30][35] = DEBRIS
        grid[30][40] = DEBRIS
        state = _state([(30, 30), (30, 35)], teams=[1, 1], grid=grid)
        t = self._scan(state, 0, 20, dir_=2)
        self.assertEqual((t.get_var('OBJTYPE'), t.get_var('OBJX')), (3, 40))

    def test_teamless_scanner_sees_every_tank(self):
        state = _state([(30, 30), (30, 35), (30, 36)], teams=[0, 0, 0])
        t = self._scan(state, 0, 20, dir_=2)
        self.assertEqual(t.get_var('OBJTYPE'), 0x81)

    def test_tank_bit_without_a_tank(self):
        # doscan.c:123-126: tnkhere() finds nobody, so the square is
        # passed over with no terrain test; cansee() still stops at the
        # bit, so only the object scan (no line-of-sight test) sees on.
        grid = empty_grid()
        grid[30][32] = 0x80 | TREE
        state = _state([(30, 30), (30, 35)], teams=[1, 2], grid=grid)
        t = self._scan(state, 0, 20, dir_=2)
        self.assertEqual((t.get_var('OBJTYPE'), t.get_var('OBJX')), (0x81, 35))
        self._scan(state, 0, 58)
        self.assertEqual(t.get_var('ENEMYTYPE'), 0)

    def test_first_hit_in_walk_order_not_nearest(self):
        # doscan.c:170-180 walks a ray from (r1, c1) to (r2, c2); the
        # NE ray of SCANANGLE 3 reaches (27, 31) (distance 3) before
        # (28, 32) (distance 2), and the first hit ends the scan.
        grid = empty_grid()
        grid[27][31] = DEBRIS
        grid[28][32] = DEBRIS
        state = _state([(30, 30), (5, 5)], teams=[1, 2], grid=grid, scanner=3)
        self.assertEqual(state.tanks[0].get_var('SCANANGLE'), 3)
        t = self._scan(state, 0, 20, dir_=1)
        self.assertEqual((t.get_var('OBJY'), t.get_var('OBJX'),
                          t.get_var('OBJDIST')), (27, 31, 3))

    def test_enemy_scan_needs_line_of_sight(self):
        grid = empty_grid()
        grid[30][32] = TREE
        state = _state([(30, 30), (30, 35)], teams=[1, 2], grid=grid)
        t = self._scan(state, 0, 58, dir_=2)
        self.assertEqual(t.get_var('ENEMYTYPE'), 0)

    def test_scan_clears_lock_and_records_mode_even_when_refused(self):
        # doscan.c:67-80, then the refusal at 91-95.
        state = _state([(30, 30), (30, 35)], teams=[1, 2])
        t = state.tanks[0]
        t.set_var('SCANDAMAGE', 100)
        t.set_var('LOCKEDSTATE', 0x21)
        t.set_var('ENEMYTYPE', 0x81)
        t.set_var('GUNDIR', 5)
        self._scan(state, 0, 58, dir_=2)
        self.assertEqual(t.get_var('SCANMODE'), 2)
        self.assertEqual(t.get_var('LOCKEDSTATE'), 0)
        self.assertEqual(t.get_var('ENEMYTYPE'), 0)
        self.assertEqual(t.needed_cycles, 8)
        self.assertEqual(t.get_var('GUNDIR'), 5)     # no tnkrot()

    def test_scan_turns_the_drawn_turret(self):
        # doscan.c:103: tnkrot(simcur, dir) -> R_DRAWDIR.
        state = _state([(30, 30), (30, 35)], teams=[1, 2])
        t = self._scan(state, 0, 58, dir_=6)
        self.assertEqual(t.get_var('GUNDIR'), 6)

    def test_hq_scan_rule(self):
        # doscan.c:149-157: TR_HQ only (a ruin never), the other team's
        # start square only, no tank on it; RANDOMNUM is lastreg and kept.
        grid = empty_grid()
        grid[30][33] = HQ            # a stray HQ tile
        state = _state([(30, 30), (5, 5)], teams=[1, 2], grid=grid,
                       start_squares=((30, 34), (30, 36)))
        t = state.tanks[0]
        t.set_var('RANDOMNUM', 77)
        self._scan(state, 0, 13, dir_=2)
        self.assertEqual((t.get_var('ENEMYHQX'), t.get_var('ENEMYHQDIST')),
                         (0, 0))    # passed over, but they block cansee()
        state.battlefield.grid[30][33] = 0
        state.battlefield.grid[30][34] = 0
        self._scan(state, 0, 13)
        self.assertEqual((t.get_var('ENEMYHQX'), t.get_var('ENEMYHQDIST')),
                         (36, 6))
        self.assertEqual(t.get_var('RANDOMNUM'), 77)
        state.battlefield.grid[30][36] = RUIN
        self._scan(state, 0, 13)
        self.assertEqual(t.get_var('ENEMYHQX'), 0)

    def test_hq_scan_skips_a_tank_on_the_hq(self):
        state = _state([(30, 30), (30, 36)], teams=[1, 2],
                       start_squares=((5, 5), (30, 36)))
        t = self._scan(state, 0, 13, dir_=2)
        self.assertEqual(t.get_var('ENEMYHQX'), 0)

    def test_teamless_hq_scan_takes_any_hq(self):
        grid = empty_grid()
        grid[30][33] = HQ
        state = _state([(30, 30), (5, 5)], teams=[0, 0], grid=grid)
        t = self._scan(state, 0, 13, dir_=2)
        self.assertEqual(t.get_var('ENEMYHQX'), 33)


class DetectTest(unittest.TestCase):
    """doscan.c with SK_OBSDIR/SK_OBSTANK/SK_OBSSCAN (fireops.c)."""

    def test_detect_records_mode_and_clears_all_four(self):
        # doscan.c:67-78: R_SCANMODE = what, lastreg..lastreg-3 = 0.
        state = _state([(30, 30), (5, 5)], teams=[1, 2])
        t = state.tanks[0]
        for name in ('OBSTACLEX', 'OBSTACLEY', 'OBSTACLEDIST', 'OBSTACLETYPE'):
            t.set_var(name, 9)
        t.set_var('LOCKEDSTATE', 0x21)
        for op, mode in ((10, 4), (36, 5), (37, 6)):
            set_pcode(t, [2])
            OPCODE_TABLE[op](state, t)
            self.assertEqual(t.get_var('SCANMODE'), mode)
            self.assertEqual([t.get_var(n) for n in (
                'OBSTACLEX', 'OBSTACLEY', 'OBSTACLEDIST', 'OBSTACLETYPE')],
                [0, 0, 0, 0])
            self.assertEqual(t.needed_cycles, 4)
        self.assertEqual(t.get_var('LOCKEDSTATE'), 0x21)   # a detect keeps it

    def test_detect_then_lock_locks_nothing(self):
        # lokscan.c:124: SCANMODE 4..6 is the default case.
        state = _state([(30, 30), (5, 5)], teams=[1, 2],
                       special_items=_specials(SI_LOCK))
        t = state.tanks[0]
        t.set_var('ENEMYTYPE', 0x81)
        set_pcode(t, [0])
        OPCODE_TABLE[36](state, t)
        OPCODE_TABLE[24](state, t)
        self.assertEqual(t.get_var('LOCKEDSTATE'), 0)

    def test_detect_reports_an_ally_as_ob_tank(self):
        state = _state([(30, 30), (28, 30)], teams=[1, 1])
        t = state.tanks[0]
        set_pcode(t, [0])
        OPCODE_TABLE[10](state, t)
        self.assertEqual((t.get_var('OBSTACLETYPE'), t.get_var('OBSTACLEDIST'),
                          t.get_var('OBSTACLEY')), (7, 2, 28))
        self.assertEqual(t.get_var('GUNDIR'), 0)

    def test_detect_operand_is_read_after_the_clear(self):
        # doscan.c:83-85: opval() comes after the four registers are
        # cleared, so DETECT AT OBSTACLETYPE looks north (0).
        grid = empty_grid()
        grid[28][30] = WATER
        grid[30][32] = WATER
        state = _state([(30, 30), (5, 5)], teams=[1, 2], grid=grid)
        t = state.tanks[0]
        t.set_var('OBSTACLETYPE', 2)                  # east, before the clear
        set_pcode(t, [0x80 | (48 + 16)])
        OPCODE_TABLE[10](state, t)
        self.assertEqual((t.get_var('OBSTACLEY'), t.get_var('OBSTACLEX')), (28, 30))

    def test_detect_in_column_zero_sees_one_square(self):
        # doscan.c:182-186: a ray with c1 == c2 == 0 ends the sweep.
        grid = empty_grid()
        grid[38][0] = WATER
        state = _state([(40, 0), (5, 5)], teams=[1, 2], grid=grid)
        t = state.tanks[0]
        set_pcode(t, [0])
        OPCODE_TABLE[10](state, t)
        self.assertEqual(t.get_var('OBSTACLEDIST'), 0)
        state.battlefield.grid[39][0] = WATER
        set_pcode(t, [0])
        OPCODE_TABLE[10](state, t)
        self.assertEqual(t.get_var('OBSTACLEDIST'), 1)

    def test_detect_diagonal_at_the_edge_checks_the_clipped_square(self):
        # fldclip() keeps (63, 16) for a SE ray from (63, 15).
        state = _state([(63, 15), (63, 16)], teams=[1, 2])
        t = state.tanks[0]
        set_pcode(t, [3])
        OPCODE_TABLE[10](state, t)
        self.assertEqual((t.get_var('OBSTACLETYPE'), t.get_var('OBSTACLEDIST'),
                          t.get_var('OBSTACLEX')), (7, 1, 16))


# ------------------------------------------------------------------ launscn


class LaunchTest(unittest.TestCase):
    """launscn.c:96-125."""

    def _launch(self, state, cur):
        t = state.tanks[cur]
        set_pcode(t, [0])
        OPCODE_TABLE[35](state, t)
        return t

    def test_tank_zero_measures_itself(self):
        state = _state([(10, 10), (20, 10)], teams=[1, 2],
                       special_items=_specials(SI_LAUNCHER))
        t = self._launch(state, 0)
        self.assertEqual((t.get_var('ENEMYX'), t.get_var('ENEMYY'),
                          t.get_var('ENEMYDIST'), t.get_var('ENEMYTYPE')),
                         (10, 20, 0, 0))
        self.assertEqual(t.get_var('SCANMODE'), 2)
        self.assertEqual(t.get_var('REMOTESLEFT'), 3)
        self.assertEqual(t.needed_cycles, 15)

    def test_lagged_choice(self):
        # Enemies 1 (distance 2), 2 (40), 3 (10) of tank 0. i = 1 is
        # measured against tank 0 (0) and taken since best is 0; i = 2
        # against tank 1 (2), taken since best is still 0; i = 3 against
        # tank 2 (40), not below 2. Tank 2, reported at distance 2.
        state = _state([(10, 10), (12, 10), (50, 10), (20, 10)],
                       teams=[1, 2, 2, 2], special_items=_specials(SI_LAUNCHER))
        t = self._launch(state, 0)
        self.assertEqual((t.get_var('ENEMYY'), t.get_var('ENEMYDIST'),
                          t.get_var('ENEMYTYPE')), (50, 2, 0x82))

    def test_then_lock_takes_the_chosen_tank(self):
        state = _state([(10, 10), (20, 10)], teams=[1, 2],
                       special_items=_specials(SI_LAUNCHER, SI_LOCK))
        t = self._launch(state, 1)
        self.assertEqual(t.get_var('ENEMYTYPE'), 0x80)
        set_pcode(t, [0])
        OPCODE_TABLE[24](state, t)
        self.assertEqual(t.get_var('LOCKEDSTATE'), 0x20)

    def test_gates_and_fuel(self):
        # usefuel() comes first; no Launcher or no remotes: nothing else.
        state = _state([(10, 10), (20, 10)], teams=[1, 2])
        t = state.tanks[1]
        t.set_var('REMOTESLEFT', 4)
        t.set_var('ENEMYX', 9)
        t.fuel_cycle_weight = 2
        self._launch(state, 1)
        self.assertEqual(t.fuel_cycle_weight, t._reset_fuel_cycle_weight())
        self.assertEqual((t.get_var('REMOTESLEFT'), t.get_var('ENEMYX'),
                          t.needed_cycles), (4, 9, 0))

    def test_dead_hit_and_allies_are_passed_over(self):
        state = _state([(10, 10), (12, 10), (30, 10), (40, 10)],
                       teams=[1, 1, 2, 2], special_items=_specials(SI_LAUNCHER))
        state.tanks[2].set_var('ISDEAD', 1)
        t = self._launch(state, 0)
        self.assertEqual(t.get_var('ENEMYY'), 40)


# ------------------------------------------------------------------ jam, listener


class JamListenTest(unittest.TestCase):

    def test_jam_walks_every_slot(self):
        # jamscan.c:76-79: dead tanks included; the jammer itself too.
        state = _state([(10, 10), (20, 10), (30, 10)], teams=[1, 2, 2],
                       special_items=_specials(SI_JAMMER))
        a, b, c = state.tanks
        b.set_var('LOCKEDSTATE', 0x20)
        c.set_var('LOCKEDSTATE', 0x80)       # terrain lock, class 0
        c.set_var('ISDEAD', -1)
        a.set_var('LOCKEDSTATE', 0x21)
        set_pcode(a, [0])
        OPCODE_TABLE[33](state, a)
        self.assertEqual([t.get_var('LOCKEDSTATE') for t in state.tanks], [0, 0, 0])
        self.assertEqual(a.needed_cycles, 8)

    def test_listener_hears_dead_and_self(self):
        state = _state([(10, 10), (20, 10)], teams=[1, 2],
                       special_items=_specials(SI_LISTENER))
        a, b = state.tanks
        b.set_var('LOCKEDSTATE', 0x20)
        b.set_var('ISDEAD', -1)
        set_pcode(a, _label())
        OPCODE_TABLE[34](state, a)          # IF BEING SCANNED
        self.assertEqual(a.pc, 0x20)
        set_pcode(a, _label())
        OPCODE_TABLE[9](state, a)           # IF NOT BEING SCANNED
        self.assertEqual(a.pc, 2)
        b.set_var('LOCKEDSTATE', 0)
        a.set_var('LOCKEDSTATE', 0x10)      # our own lock names slot 0
        set_pcode(a, _label())
        OPCODE_TABLE[34](state, a)
        self.assertEqual(a.pc, 0x20)

    def test_not_scanned_is_false_without_listener(self):
        # simthen.c:426-431.
        state = _state([(10, 10), (20, 10)], teams=[1, 2])
        a = state.tanks[0]
        set_pcode(a, _label())
        OPCODE_TABLE[9](state, a)
        self.assertEqual(a.pc, 2)


# ------------------------------------------------------------------ CommLink


class CommLinkTest(unittest.TestCase):
    """comlink.c and fireops.c comclr/comcpy."""

    def _team(self, positions, teams, places=None):
        tanks = [fake_tank_data(name=f'T{i}', special_items=_specials(SI_COMMLINK))
                 for i in range(len(positions))]
        return SimState(empty_grid(), tanks, teams=teams, places=places,
                        positions=positions)

    def test_no_wait(self):
        state = self._team([(10, 10), (20, 10)], [1, 1])
        t = state.tanks[0]
        for op, tail in ((61, []), (62, []), (86, [5]), (87, []), (88, [])):
            set_pcode(t, tail + [0])
            t.needed_cycles = 0
            OPCODE_TABLE[op](state, t)
            self.assertEqual(t.needed_cycles, 0, op)

    def test_transmit(self):
        state = self._team([(10, 10), (20, 10), (30, 10)], [2, 2, 1],
                           places=[3, 1, 1])
        s, r, other = state.tanks
        s.set_var('ENEMYX', 0)
        s.set_var('ENEMYY', 0)
        s.set_var('ENEMYHQX', 40)
        s.set_var('ENEMYHQY', 40)
        r.set_var('OBJX', 25)            # tnkdist() refreshes this too
        r.set_var('OBJY', 20)
        set_pcode(s, [0x80 | (48 + 9)])  # TRANSMIT CODE ENEMYX... -> 0
        OPCODE_TABLE[86](state, s)
        self.assertEqual(r.get_var('ALLYNUM'), 3)          # PLACEOF(simcur)
        self.assertEqual(r.get_var('ALLYDIR'), 0)          # calcdir, same column
        self.assertEqual(r.get_var('ALLYENEMYDIR'), 7)     # toward (0, 0)
        self.assertEqual(r.get_var('ALLYDIST'), 10)
        self.assertEqual(r.get_var('ALLYENEMYDIST'), 0)    # X register is 0
        self.assertEqual(r.get_var('ENEMYHQDIST'), 30)
        self.assertEqual(r.get_var('OBJDIST'), 15)
        self.assertEqual(other.get_var('ALLYX'), 0)
        set_pcode(s, [127])
        OPCODE_TABLE[86](state, s)
        self.assertEqual(r.get_var('ALLYCODE'), 100)       # INVSet clamps

    def test_transmit_skips_dead_hit_and_teamless(self):
        state = self._team([(10, 10), (20, 10)], [1, 1])
        state.tanks[1].set_var('ISDEAD', 1)
        set_pcode(state.tanks[0], [5])
        OPCODE_TABLE[86](state, state.tanks[0])
        self.assertEqual(state.tanks[1].get_var('ALLYX'), 0)
        state = self._team([(10, 10), (20, 10)], [0, 0])
        state.tanks[0].commlink = state.tanks[1].commlink = 1
        set_pcode(state.tanks[0], [5])
        OPCODE_TABLE[86](state, state.tanks[0])
        self.assertEqual(state.tanks[1].get_var('ALLYX'), 0)

    def test_clear_takes_kits_and_remotes(self):
        state = self._team([(10, 10), (20, 10)], [1, 1])
        t = state.tanks[0]
        for r in range(29, 40):
            t.set_var(r, 9)
        set_pcode(t, [0])
        OPCODE_TABLE[88](state, t)
        self.assertEqual([t.get_var(r) for r in range(29, 40)], [0] * 10 + [9])


# ------------------------------------------------------------------ IFs


class NeverBranchingIfTest(unittest.TestCase):
    """simthen.c hasfuel/nofuel, ifops.c wpnok, ifnot.c nwpnok."""

    def _run(self, pcode, specials=None):
        state = _state([(10, 10), (40, 40)], teams=[1, 2])
        t = state.tanks[0]
        state.tanks[1].needed_cycles = 100
        t.pcode = bytes(pcode)
        for _ in range(2):
            vm.run_one_tick(state)
        return state, t

    def test_label_high_byte_zero_restarts(self):
        # IF WEAPON IS NOT FUNCTIONAL THEN BRANCH TO 0x0040, then
        # MOVE: the next pass runs 0x00 (OP_END at depth 0).
        state, t = self._run([32, 0x00, 0x40, 1, 1])
        self.assertEqual(t.pc, 0)

    def test_label_runs_as_an_opcode(self):
        # IF FUEL IS REMAINING THEN BRANCH TO 0x0203: 0x02 is MOVE
        # TANK BACKWARD with operand 0x03.
        state, t = self._run([16, 0x02, 0x03, 0, 0])
        self.assertEqual(t.pc, 3)
        self.assertEqual((t.get_var('TANKDESTY'), t.get_var('TANKDESTX')),
                         (13, 10))

    def test_then_do_label_is_an_invalid_opcode(self):
        # THEN DO 0x0010: 0x80 fails op < 0 (simexec.c:151-155) and is
        # skipped; 0x10 is then OP_IFFUEL again.
        state, t = self._run([17, 0x80, 0x10, 0, 0])
        self.assertEqual(t.pc, 2)
        self.assertEqual(state.errors, 1)


class ConditionalTest(unittest.TestCase):

    def setUp(self):
        self.state = _state([(10, 10), (40, 40)], teams=[1, 2],
                            start_squares=((5, 6), (50, 51)))
        self.t = self.state.tanks[0]

    def _if(self, op, operands=(), target=0x20):
        set_pcode(self.t, list(operands) + _label(target))
        OPCODE_TABLE[op](self.state, self.t)
        return self.t.pc == target

    def test_beyond_range_with_nothing_seen(self):
        # ifrange.c enmbeyd, ifobj.c objbeyd, simthen.c ehqbeyd.
        for op in (72, 74, 101):
            self.assertTrue(self._if(op))
        for op in (71, 73, 100):
            self.assertFalse(self._if(op))

    def test_subtraction_wraps(self):
        # ifops.c ifsub: oprel() masks w - k to a byte: 5 - 10 = 251.
        self.t.user_vars[0] = 100
        self.t.user_vars[1] = 5
        self.assertFalse(self._if(67, [0x80, 3, 0x81, 10]))   # 100 > 251
        self.assertTrue(self._if(67, [0x80, 2, 0x81, 10]))    # 100 < 251

    def test_scanner_functional_needs_a_scanner(self):
        # ifscan.c scnfunc / ifnot.c nscnfnc test tr_part[PART_SCANNER].
        self.t.scanner = 0
        self.assertFalse(self._if(28))
        self.assertTrue(self._if(29))

    def test_hq_identity_by_start_square(self):
        self.t.set_var('OBJY', 50)
        self.t.set_var('OBJX', 51)
        self.assertTrue(self._if(95))
        self.assertFalse(self._if(96))
        self.t.set_var('OBSTACLEY', 5)
        self.t.set_var('OBSTACLEX', 6)
        self.assertTrue(self._if(98))
        self.assertFalse(self._if(97))

    def test_teamless_tank_with_a_place_reads_past_strty(self):
        # ifobj.c tests the whole tkteams byte; team 0 place 1 gives
        # n = 2 for the enemy HQ: strty[2] is strtx[0] (6) and
        # strtx[2] is tkranks[0][0] (0 here).
        self.t.team, self.t.place = 0, 1
        self.t.set_var('OBJY', 6)
        self.t.set_var('OBJX', 0)
        self.assertTrue(self._if(95))
        self.t.place = 0
        self.assertFalse(self._if(95))

    def test_key_opcodes(self):
        # ifkey.c: keypres leaves the key; keyeq takes it on a match,
        # compares upper-cased, and a key byte of 0x80 matches "no key".
        self.assertFalse(self._if(93))
        self.assertTrue(self._if(94, [0x80]))
        self.state.setkey(ord('q'))
        self.assertTrue(self._if(93))
        self.assertFalse(self._if(94, [ord('X')]))
        self.assertEqual(self.state.simkey, ord('q'))
        self.assertTrue(self._if(94, [0x80 | ord('Q')]))
        self.assertEqual(self.state.simkey, 0)
        self.assertEqual(self.t.pc, 0x20)


class AllyActiveTest(unittest.TestCase):
    """simthen.c alyact/alyinac."""

    def test_taken_branch_lands_two_bytes_past(self):
        state = _state([(10, 10), (20, 10)], teams=[1, 1])
        t = state.tanks[0]
        set_pcode(t, [1] + _label(0x40))
        OPCODE_TABLE[102](state, t)              # place 1 is the tank itself
        self.assertEqual(t.pc, 0x42)

    def test_do_label_pushes_the_right_return(self):
        state = _state([(10, 10), (20, 10)], teams=[1, 1])
        t = state.tanks[0]
        set_pcode(t, [2, 0x80, 0x40])
        OPCODE_TABLE[102](state, t)
        self.assertEqual((t.pc, t.call_stack), (0x42, [3]))

    def test_every_match_branches_again(self):
        # Two teamless tanks match n = 0: the second branch() reads the
        # label at the first target.
        state = _state([(10, 10), (20, 10), (30, 10)], teams=[0, 0, 2])
        t = state.tanks[0]
        code = [0, 0x00, 0x08] + [0] * 5 + [0x00, 0x30]
        set_pcode(t, code)
        OPCODE_TABLE[102](state, t)
        self.assertEqual(t.pc, 0x32)
        set_pcode(t, code)
        OPCODE_TABLE[103](state, t)              # nobody is dead
        self.assertEqual(t.pc, 3)


class ErrorOpcodeTest(unittest.TestCase):

    def test_bad_opcode_is_skipped(self):
        # simexec.c:151-157: Error() and on with the next byte.
        state = _state([(10, 10), (40, 40)], teams=[1, 2])
        t = state.tanks[0]
        state.tanks[1].needed_cycles = 100
        t.pcode = bytes([108, 200, 0])
        vm.run_one_tick(state)
        vm.run_one_tick(state)
        self.assertEqual((t.pc, state.errors), (2, 2))


if __name__ == '__main__':
    unittest.main()
