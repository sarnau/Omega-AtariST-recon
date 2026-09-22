"""A C-faithful machine for the cybertank interpreter.

Registers are a 98-entry list of signed BYTEs, the map is 64x64
unsigned bytes (read as signed char), simpc is an index into tr_mem.
Written from recon/omega/*.c, independent of omega_sim: all 108
opcodes of operand.c's optab[], the mover (tnkmove.c), the kill sweep
(simkill.c, explode.c), tnkdist.c, fldok.c and rand.c's generator.
"""
import os
import struct

SCANTBL = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'disk', 'SCANTBL.DAT'), 'rb').read()
from terrtyp import TERRTYP
HITDMG = [10, 15, 18, 23, 28, 15, 40, 61, 8, 10, 23, 28, 40, 56, 23, 61,
          4, 10, 15, 18, 35, 15, 45, 45, 4, 10, 15, 10, 15, 15, 61, 45,
          4, 10, 15, 10, 15, 61, 61, 45]
TT = list(TERRTYP) + HITDMG
CPUSPD = [0, 159, 116, 95, 116, 159, 95, 116, 159, 116, 159]

MAPLAST = 63
NTANK = 15
SK_OBJECT, SK_ENEMY, SK_HQ, SK_OBSDIR, SK_OBSTANK, SK_OBSSCAN = 1, 2, 3, 4, 5, 6
R = dict(SCANDIR=1, SCANRANGE=2, SCANANGLE=3, SCANDAMAGE=4, OBJX=5, OBJY=6,
         OBJDIST=7, OBJTYPE=8, ENEMYX=9, ENEMYY=10, ENEMYDIST=11, ENEMYTYPE=12,
         OBSTACLEX=13, OBSTACLEY=14, OBSTACLEDIST=15, OBSTACLETYPE=16,
         FUELLEVEL=18, TANKDIR=19, TANKX=22, TANKY=23, WEAPDAMAGE=28,
         ALLYX=29, ALLYY=30, ALLYDIR=32, ALLYENEMYX=33, ALLYENEMYY=34,
         ALLYENEMYDIR=36, KITSLEFT=37, REMOTESLEFT=38, ALLYCODE=39,
         ENEMYHQX=42, ENEMYHQY=43, ENEMYHQDIST=44, RANDOMNUM=45, COPYNUM=46,
         ALLYNUM=47, COPYX=48, COPYCODE=56, SCANLOCK=59, SHIELDUP=60,
         ISDEAD=61, DRAWDIR=62, SCANMODE=63, COMMLINK=64, USER=66)
DISTREG = [7, 11, 15, 31, 35, 50, 54, 44]

# operand.c's remaining tables, 0x32cf2..0x32f1e.
MVCOST = [0, 5, 10, 0, 5, 5, 0, 10, 5, 5, 0]        # 0x32cf2
CPUADJ = [0, 8, 4, 0, -3, -6, -7, -10, -13, -17, -20]   # 0x32cfe
CLSRED = [0, 0, 0, 2, 0, 2, 1, 2, 1, 1]             # 0x32d0a
AMPHIB = [0, 0, 1, 0, 0, 1, 0, 0, 1, 1, 1]          # 0x32d14
HITREG = [17, 25, 24, 28, 4]                        # 0x32ef0
SIMDCOL = [0, 1, 1, 1, 0, -1, -1, -1]               # 0x32ef6
SIMDROW = [-1, -1, 0, 1, 1, 1, 0, -1]               # 0x32f06
SHLDSFT = [3, 3, 3, 2, 2, 1, 1, 1]                  # 0x32f16

# fldok.c's two terrain lists: noenter 0x3388c (20 bytes, no NUL) and
# nostart 0x337ea (11 codes and the terminator the loop stops short of).
NOENTER = b'=>?@ABCDHIJKRSUVWX\\^'
NOSTART = b',-./01234FG\0'

# tile.h
TR_CRATER, TR_STUMPS, TR_BLAST, TR_HQ, TR_HQRUIN = 79, 80, 81, 83, 84


def sb(v):
    v &= 0xFF
    return v - 256 if v > 127 else v


# --- rand.c: the one 30-bit generator the whole battle draws from.
_rseed = 0


def seed(v):
    """rndinit(): set rseed (commons.c 0x390c2)."""
    global _rseed
    _rseed = v & 0xFFFFFFFF


def get_seed():
    return _rseed


def rand(n):
    """rand(n): 0..n-1, and 0 without touching the seed for n <= 1."""
    global _rseed
    n = ((n + 0x8000) & 0xFFFF) - 0x8000        # the WORD argument
    if n <= 1:
        return 0
    lim = (0x3fffffff + n) // n
    _rseed = (_rseed * 27941 + 1) & 0xFFFFFFFF
    return (_rseed & 0x3fffffff) // lim


class Tank:
    def __init__(self):
        self.reg = [0] * 98
        self.part = [0] * 5
        self.spcl = [0] * 9
        self.wait = 0
        self.depth = 0
        self.seg = [0] * 8
        self.mem = b''


class Machine:
    def __init__(self, tanks, tkteams, strty, strtx, fld):
        self.tanks = tanks
        self.tkteams = tkteams          # signed BYTEs
        self.strty = strty
        self.strtx = strtx
        self.fld = fld                  # unsigned bytes
        self.tkclock = [0] * len(tanks)
        self.tmlive = [0, 0, 0]
        self.numlive = len(tanks)
        self.stalltm = 0                # simstat.stalltm
        self.killist = []
        self.simkey = 0
        self.simcur = 0
        self.simpc = 0
        self.errors = []

    # --- plumbing
    @property
    def cur(self):
        return self.tanks[self.simcur]

    def TEAMOF(self, i):
        return self.tkteams[i] & 15

    def PLACEOF(self, i):
        return self.tkteams[i] >> 4

    def INVGet(self, t, r):
        if t < 0 or t >= len(self.tanks) or r < 0 or r >= 98:
            self.errors.append(('INVGet', t, r))
            raise IndexError
        return self.tanks[t].reg[r]

    def INVSet(self, t, r, v):
        self.tanks[t].reg[r] = sb(max(0, min(v, 100)))

    def setreg(self, r, v):
        self.cur.reg[r] = sb(v)

    def byte(self):
        b = self.cur.mem[self.simpc] if self.simpc < len(self.cur.mem) else 0
        self.simpc += 1
        return sb(b)

    def opval(self):
        v = self.byte()
        if v & 0x80:
            v &= 0x7f
            if v >= 48:
                v = self.cur.reg[v - 48]
            else:
                k = 66 + v
                # tr_reg[] is 98 bytes and tr_mem follows it
                v = self.cur.reg[k] if k < 98 else sb(self.cur.mem[k - 98])
        return v

    def oplab(self):
        lab = (self.byte() & 255) << 8
        lab += self.byte() & 255
        return lab

    def opcall(self, ofs):
        c = self.cur
        if c.depth >= 8:
            c.seg = c.seg[1:] + [c.seg[7]]
            c.seg[7 - 0] = c.seg[7]
        else:
            c.depth += 1
        c.seg[c.depth - 1] = self.simpc
        self.simpc = ofs & 0x7fff

    def branch(self):
        ofs = self.oplab()
        if ofs & 0x8000:
            self.opcall(ofs)
        else:
            self.simpc = ofs

    def simthen(self, cond):
        if sb(cond):
            self.branch()
        else:
            self.simpc += 2

    def usefuel(self):
        c = self.cur
        i = self.simcur
        self.tkclock[i] -= 3
        if self.tkclock[i] <= 0:
            self.tkclock[i] = CPUSPD[c.part[2]]
            if c.spcl[0]:
                self.tkclock[i] <<= 1
            fuel = c.reg[18] - 1
            if fuel <= 0 and c.reg[18]:
                c.reg[60] = 0
                self.bookout(i)
                fuel = 0
            self.INVSet(i, 18, fuel)

    def bookout(self, i):
        """The three lines usefuel.c:81-83 and simkill.c:99-101 share.

        killist[] is an array of NTANK + 1 bytes and the slot written is
        `simcpu.numtank - simstat.numlive', so the roll only appends
        while the two counts agree with its length.
        """
        self.tmlive[self.TEAMOF(i)] -= 1
        k = len(self.tanks) - self.numlive
        if 0 <= k < NTANK + 1:          # BYTE killist[NTANK + 1]
            while len(self.killist) <= k:
                self.killist.append(0)
            self.killist[k] = i
        else:
            self.errors.append(('killist', k))
        self.numlive -= 1

    # --- cansee.c
    @staticmethod
    def fldclip(r, c):
        r = 0 if r < 0 else (MAPLAST if r > MAPLAST else r)
        c = 0 if c < 0 else (MAPLAST if c > MAPLAST else c)
        return r, c

    @staticmethod
    def stpline(sr, sc, r, c, dr, dc):
        dy = abs(sr - dr)
        dx = abs(sc - dc)
        if dy >= dx:
            n = abs(r - dr)
            if not n:
                return r, c
            n -= 1
            r = dr - n if sr < dr else dr + n
            m = int((n * dx + (dy >> 1)) / dy)
            c = dc - m if sc < dc else dc + m
        else:
            n = abs(c - dc)
            if not n:
                return r, c
            n -= 1
            c = dc - n if sc < dc else dc + n
            m = int((n * dy + (dx >> 1)) / dx)
            r = dr - m if sr < dr else dr + m
        return r, c

    def cansee(self, r, c, r2, c2):
        sr, sc = r, c
        while True:
            r, c = self.stpline(sr, sc, r, c, r2, c2)
            if r == r2 and c == c2:
                return -1
            t = sb(self.fld[r][c])
            if t & 0x80:
                return 0
            if TT[t] >= 4:
                return 0

    def tnkhere(self, y, x):
        for i in range(len(self.tanks)):
            if self.INVGet(i, 23) != y:
                continue
            if self.INVGet(i, 22) != x:
                continue
            if self.INVGet(i, 61) < 0:
                continue
            return i
        return -1

    @staticmethod
    def calcdir(r, c, r2, c2):
        if c == c2:
            d = 0
            if r < r2:
                d = 4
        elif c < c2:
            d = 2
            if r < r2:
                d += 1
            elif r > r2:
                d -= 1
        else:
            d = 6
            if r < r2:
                d -= 1
            elif r > r2:
                d += 1
        return d

    # --- doscan.c
    def doscan(self, what, lastreg):
        cur = self.cur
        cur.reg[63] = what
        if what >= SK_OBSDIR:
            cur.wait = 4
        else:
            cur.reg[59] = 0
            cur.wait = 8
        if what != SK_HQ:
            cur.reg[lastreg] = 0
        cur.reg[lastreg - 1] = 0
        cur.reg[lastreg - 2] = 0
        cur.reg[lastreg - 3] = 0
        self.usefuel()
        dir = cur.reg[1]
        if what >= SK_OBSDIR:
            if what == SK_OBSDIR:
                dir = self.opval() & 7
            elif what == SK_OBSTANK:
                dir = cur.reg[19]
            rng = 0
            n = 3
        else:
            if cur.reg[4] >= 100 or not cur.part[4] or not cur.reg[18]:
                return
            rng = cur.reg[3]
            n = cur.reg[2]
            if cur.reg[60]:
                n = n >> 1
            if dir & 1:
                n = n << 1
        self.INVSet(self.simcur, 62, dir)            # tnkrot
        ofs = struct.unpack('>H', SCANTBL[(rng << 4) + (dir << 1):(rng << 4) + (dir << 1) + 2])[0]
        base = p = 80 + ofs
        sr = r1 = r2 = cur.reg[23]
        sc = c1 = c2 = cur.reg[22]
        found = None
        n -= 1
        while n >= 0 and found is None:
            n -= 1
            t = sb(SCANTBL[p]); p += 1
            if (t & 240) == 128:
                p = base + (t & 15)
                t = sb(SCANTBL[p]); p += 1
            r1 += t
            c1 += sb(SCANTBL[p]); p += 1
            r2 += sb(SCANTBL[p]); p += 1
            c2 += sb(SCANTBL[p]); p += 1
            r1, c1 = self.fldclip(r1, c1)
            r2, c2 = self.fldclip(r2, c2)
            r, c = r1, c1
            while True:
                t = sb(self.fld[r][c])
                if sb(t) & 0x80:
                    if what != SK_HQ:
                        t = self.tnkhere(r, c)
                        if t >= 0 and t != self.simcur:
                            if what >= SK_OBSDIR or not self.tkteams[self.simcur] \
                                    or self.TEAMOF(t) != self.TEAMOF(self.simcur):
                                if what != SK_ENEMY or self.cansee(sr, sc, r, c):
                                    cur.reg[lastreg] = sb(7 if what >= SK_OBSDIR else t + 0x80)
                                    found = (r, c)
                                    break
                elif what != SK_ENEMY:
                    if what == SK_OBJECT:
                        t = TT[t]
                        if t >= 3:
                            cur.reg[lastreg] = t
                            found = (r, c)
                            break
                    elif what == SK_HQ:
                        if t == 83:
                            t = self.TEAMOF(self.simcur)
                            if not t or (self.strty[2 - t] == r and self.strtx[2 - t] == c):
                                if self.cansee(sr, sc, r, c):
                                    found = (r, c)
                                    break
                    else:
                        t = TT[t]
                        if t >= 2:
                            cur.reg[lastreg] = t
                            found = (r, c)
                            break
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
            if found is not None:
                break
            if (not r1 and not r2) or (not c1 and not c2) or \
                    (r1 >= MAPLAST and r2 >= MAPLAST) or (c1 >= MAPLAST and c2 >= MAPLAST):
                break
        if found is None:
            return
        r, c = found
        cur.reg[lastreg - 1] = sb(max(abs(sr - r), abs(sc - c)))
        cur.reg[lastreg - 2] = sb(r)
        cur.reg[lastreg - 3] = sb(c)

    # --- the handlers
    def lokscan(self):
        cur = self.cur
        self.usefuel()
        if cur.spcl[3] and cur.reg[4] != 100 and cur.reg[28] != 100:
            m = cur.reg[63]
            if m == 1:
                lock = cur.reg[8]
                if lock == 0:
                    return
                lock = (lock & 15) | 0x10 if lock & 0x80 else lock | 0x80
            elif m == 2:
                lock = cur.reg[12]
                if lock == 0:
                    return
                lock = (lock & 15) | 0x20 if lock & 0x80 else lock | 0x80
            else:
                return
            cur.reg[59] = sb(lock)
            cur.wait = 5

    def unlscn(self):
        if self.cur.spcl[3]:
            self.cur.reg[59] = 0
            self.cur.wait = 5

    def jamscan(self):
        self.usefuel()
        if self.cur.spcl[5]:
            for i in range(len(self.tanks)):
                if (self.INVGet(i, 59) & 15) == self.simcur:
                    self.INVSet(i, 59, 0)
            self.cur.reg[59] = 0
            self.cur.wait = 8

    def launscn(self):
        cur = self.cur
        self.usefuel()
        if cur.spcl[6] and cur.reg[38]:
            cur.reg[38] = sb(cur.reg[38] - 1)
            tank = best = x = y = 0
            for i in range(len(self.tanks)):
                if not self.INVGet(i, 61) and i != self.simcur and (
                        self.tkteams[i] == 0 or self.TEAMOF(i) != self.TEAMOF(self.simcur)):
                    dx = abs(self.INVGet(tank, 22) - cur.reg[22])
                    dy = abs(self.INVGet(tank, 23) - cur.reg[23])
                    dist = max(dx, dy)
                    if dist < best or best == 0:
                        tank = i
                        best = dist
                        x = self.INVGet(tank, 22)
                        y = self.INVGet(tank, 23)
            cur.reg[63] = 2
            cur.wait = 15
            cur.reg[9] = sb(x)
            cur.reg[10] = sb(y)
            cur.reg[11] = sb(best)
            cur.reg[12] = sb((tank | 0x80) if best else 0)

    def scanned(self):
        found = 0
        if self.cur.spcl[4]:
            for i in range(len(self.tanks)):
                lock = self.INVGet(i, 59)
                if lock and (lock & 15) == self.simcur:
                    found = -1
                    break
        self.simthen(found)

    def notscan(self):
        if not self.cur.spcl[4]:
            found = 0
        else:
            found = -1
            for i in range(len(self.tanks)):
                lock = self.INVGet(i, 59)
                if lock and (lock & 15) == self.simcur:
                    found = 0
                    break
        self.simthen(found)

    def comoff(self):
        if self.cur.spcl[1]:
            self.cur.reg[64] = 0

    def comon(self):
        if self.cur.spcl[1]:
            self.cur.reg[64] = 1

    def tnkdist(self, t):
        for dr in DISTREG:
            if self.INVGet(t, dr - 2) != 0:
                d = max(abs(self.INVGet(t, 22) - self.INVGet(t, dr - 2)),
                        abs(self.INVGet(t, 23) - self.INVGet(t, dr - 1)))
            else:
                d = 0
            self.INVSet(t, dr, d)

    def transmit(self):
        cur = self.cur
        code = self.opval()
        s = self.simcur
        if cur.spcl[1] and cur.reg[64] and self.tkteams[s]:
            for i in range(len(self.tanks)):
                if i != s and self.tkteams[s] and self.TEAMOF(i) == self.TEAMOF(s) \
                        and self.INVGet(i, 64) and not self.INVGet(i, 61) \
                        and self.tanks[i].spcl[1]:
                    self.INVSet(i, 29, cur.reg[22])
                    self.INVSet(i, 30, cur.reg[23])
                    self.INVSet(i, 32, self.calcdir(self.INVGet(i, 23), self.INVGet(i, 22), cur.reg[23], cur.reg[22]))
                    self.INVSet(i, 33, cur.reg[9])
                    self.INVSet(i, 34, cur.reg[10])
                    self.INVSet(i, 36, self.calcdir(self.INVGet(i, 23), self.INVGet(i, 22), cur.reg[10], cur.reg[9]))
                    if cur.reg[42]:
                        self.INVSet(i, 42, cur.reg[42])
                        self.INVSet(i, 43, cur.reg[43])
                    self.INVSet(i, 39, code)
                    self.INVSet(i, 47, self.PLACEOF(s))
                    self.tnkdist(i)

    def comclr(self):
        if self.cur.spcl[1]:
            for i in range(10):
                self.cur.reg[29 + i] = 0

    def comcpy(self):
        c = self.cur
        if c.spcl[1]:
            for i in range(8):
                c.reg[48 + i] = c.reg[29 + i]
            c.reg[56] = c.reg[39]
            c.reg[46] = c.reg[47]

    def alyact(self, dead):
        n = self.opval()
        team = self.TEAMOF(self.simcur)
        if n != 0 or n < 8 or team:
            for i in range(len(self.tanks)):
                if self.TEAMOF(i) == (team & 15) and self.PLACEOF(i) == n and \
                        (bool(self.INVGet(i, 61)) == dead):
                    self.branch()
        self.simpc += 2

    def oprel(self, a, rel, b):
        a &= 255
        b &= 255
        return {0: a == b, 1: a != b, 2: a < b, 3: a > b, 4: a >= b, 5: a <= b}.get(rel, 0)

    def ifrel(self):
        v = self.opval(); rel = self.byte()
        self.simthen(sb(int(self.oprel(v, rel, self.opval()))))

    def ifadd(self):
        v = self.opval(); rel = self.byte()
        a = self.opval(); b = self.opval()
        self.simthen(sb(int(self.oprel(v, rel, a + b))))

    def ifsub(self):
        v = self.opval(); rel = self.byte(); w = self.opval()
        self.simthen(sb(int(self.oprel(v, rel, w - self.opval()))))

    def keypres(self):
        self.simthen(self.simkey)

    def keyeq(self):
        c = self.byte() & 127
        up = lambda k: k - 32 if 97 <= k <= 122 else k
        if up(self.simkey) == up(c):
            self.simkey = 0
            self.simthen(-1)
        else:
            self.simthen(0)

    def simcpu_byte(self, off):
        # struct simcpu: +154 fldname[9], +163 strty[2], +165 strtx[2], +167 tkranks
        if off == 162:
            return 0            # fldname[8], the name's NUL
        if 163 <= off < 165:
            return self.strty[off - 163]
        if 165 <= off < 167:
            return self.strtx[off - 165]
        return 0                # tkranks[0][0], zero in a fresh series

    def objehq(self, y, x, enemy):
        s = self.simcur
        if self.tkteams[s]:
            n = (2 - self.TEAMOF(s)) if enemy else (self.TEAMOF(s) - 1)
            self.simthen(int(self.cur.reg[y] == self.simcpu_byte(163 + n)
                             and self.cur.reg[x] == self.simcpu_byte(165 + n)))
        else:
            self.simthen(0)

    # --- cansee.c stepto, tnkat.c, onmap.c, fldset.c, fldok.c
    @staticmethod
    def stepto(row, col, drow, dcol):
        if row < drow:
            row += 1
        elif row > drow:
            row -= 1
        if col < dcol:
            col += 1
        elif col > dcol:
            col -= 1
        return row, col

    def tnkat(self, y, x):
        return self.tnkhere(y, x) + 1

    @staticmethod
    def onmap(row, col):
        return 0 <= row < 64 and 0 <= col < 64

    def fldset(self, y, x, code):
        code = sb(code)
        if code < 0 or code >= 96:
            return
        if not self.onmap(y, x):
            return
        self.fld[y][x] = code
        if code != TR_HQ and self.tnkat(y, x):
            self.fld[y][x] |= 0x80

    def fldok(self, y, x, t):
        ok = -1
        if self.fld[y][x] & 0x80:
            if self.tnkat(y, x) - 1 != t:
                ok = 0
        for i in range(2):
            if ok and y == self.strty[i] and x == self.strtx[i]:
                ok = 0
        for i in range(len(NOENTER)):
            if ok and self.fld[y][x] == NOENTER[i]:
                ok = 0
        if t < 0:
            for i in range(len(NOSTART) - 1):
                if ok and self.fld[y][x] == NOSTART[i]:
                    ok = 0
        return ok

    # --- rand.c dirto
    @staticmethod
    def dirto(y, x, ty, tx):
        if ty < y:
            if tx < x:
                return 7
            if tx > x:
                return 1
            return 8
        if ty > y:
            if tx < x:
                return 5
            if tx > x:
                return 3
            return 4
        if tx < x:
            return 6
        if tx > x:
            return 2
        return -1

    # --- usefuel.c tnkhurt / hittnk / hitfld
    def tnkhurt(self, tank, reg, amt):
        if tank < 0 or tank >= len(self.tanks):
            self.errors.append(('tnkhurt', tank))
            raise IndexError
        amt >>= CLSRED[self.tanks[tank].part[0] - 1]
        amt = rand(amt) + 1
        amt = min(100, amt + self.INVGet(tank, reg))
        self.INVSet(tank, reg, amt)
        if amt >= 100 and reg in (17, 25) and not self.INVGet(tank, 61):
            self.INVSet(tank, 61, 1)

    def hittnk(self, row, col):
        tank = self.tnkhere(row, col)
        if tank < 0:
            self.errors.append(('hittnk', row, col))
            tank = self.tnkhere(row, col)
        wpn = self.cur.part[3] - 1
        for i in range(5):
            dmg = HITDMG[i * 8 + wpn]
            if self.INVGet(tank, 60):
                dmg >>= SHLDSFT[wpn]
            self.tnkhurt(tank, HITREG[i], dmg)

    def hitfld(self, row, col):
        t = self.fld[row][col]
        if TT[t] == 6 or TT[t] == 2:
            return
        if t == 83:
            if self.strty[0] == row and self.strtx[0] == col:
                self.tmlive[1] = 0
            else:
                self.tmlive[2] = 0
            sq = 84
        elif t in (90, 91):
            sq = 52
        else:
            sq = 79
        self.fldset(row, col, sq)

    # --- dofire.c
    def dofire(self, row, col):
        cur = self.cur
        self.usefuel()
        self.usefuel()
        if cur.reg[28] >= 100 or not cur.part[3] or not cur.reg[18] \
                or cur.reg[60]:
            return
        self.stalltm = 0                # dofire.c: a shot is something happening
        w = cur.part[3]
        if w in (1, 2, 3, 8):
            cur.wait = 50
        elif w in (4, 5):
            cur.wait = 30
        elif w in (6, 7):
            cur.wait = 40
        sr = r = cur.reg[23]
        sc = c = cur.reg[22]
        row, col = self.fldclip(row, col)
        hit = False
        for _ in range(4):
            r, c = self.stpline(sr, sc, r, c, row, col)
            if self.fld[r][c] & 0x80:       # t & FM_TANK, t sign-extended
                hit = True
                break
            if TT[self.fld[r][c]] >= 3:     # (BYTE)(t = terrtyp[t]) >= TT_DEBRIS
                break
        if hit:
            self.hittnk(r, c)
        else:
            self.hitfld(r, c)

    # --- tnkmov.c, clrdest.c, tnkmove.c
    def clrdest(self):
        cur = self.cur
        cur.reg[21] = cur.reg[23]
        cur.reg[20] = cur.reg[22]

    def tnkmov(self, t, row, col):
        orow = self.INVGet(t, 23)
        ocol = self.INVGet(t, 22)
        if row == orow and col == ocol:
            return
        self.INVSet(t, 23, row)
        self.INVSet(t, 22, col)
        self.fld[row][col] |= 0x80
        self.fld[orow][ocol] &= 0x7f

    def tnkmove(self):
        cur = self.cur
        row = cur.reg[23]
        col = cur.reg[22]
        drow = cur.reg[21]
        t = cur.reg[20]
        if row == drow and col == t:
            return 0
        if cur.reg[24] >= 100 or not cur.part[2]:
            self.clrdest()
            return 0
        row, col = self.stepto(row, col, drow, t)
        self.usefuel()
        self.usefuel()
        self.stalltm = 0                # tnkmove.c: so is a step
        cur.wait = 40 + MVCOST[cur.part[0]] + CPUADJ[cur.part[2]]
        t = self.fld[row][col]
        if t & 0x80:
            self.tnkhurt(self.simcur, 25, 3)
            self.tnkhurt(self.simcur, 17, 2)
            self.tnkhurt(self.simcur, 24, 1)
            tank = self.tnkhere(row, col)
            self.tnkhurt(tank, 25, 7)
            self.tnkhurt(tank, 17, 4)
            self.tnkhurt(tank, 24, 2)
            self.clrdest()
            return 0
        t = TT[t]
        if t == 3:                          # TT_DEBRIS: a noise only
            pass
        elif t == 2:                        # TT_WATER
            if not AMPHIB[cur.part[0]]:
                self.tnkhurt(self.simcur, 25, 2)
                self.tnkhurt(self.simcur, 17, 25)
                self.tnkhurt(self.simcur, 24, 4)
        elif t == 4:                        # TT_TREES
            self.tnkhurt(self.simcur, 25, 5)
            self.tnkhurt(self.simcur, 17, 2)
            self.tnkhurt(self.simcur, 24, 3)
            if rand(4):
                self.clrdest()
                return 0
            self.fldset(row, col, TR_STUMPS)
        elif t == 5:                        # TT_HOUSE
            self.tnkhurt(self.simcur, 25, 3)
            self.tnkhurt(self.simcur, 17, 2)
            self.tnkhurt(self.simcur, 24, 2)
            if rand(4):
                self.clrdest()
                return 0
            # `if (t == TR_HQ)' is dead: t is the class by now
            self.fldset(row, col, TR_CRATER)
        elif t == 6:                        # TT_WALL
            self.tnkhurt(self.simcur, 25, 9)
            self.tnkhurt(self.simcur, 17, 7)
            self.tnkhurt(self.simcur, 24, 6)
            self.tnkhurt(self.simcur, 4, 3)
            self.tnkhurt(self.simcur, 28, 3)
            self.clrdest()
            return 0
        self.tnkmov(self.simcur, row, col)
        cur.reg[23] = sb(row)
        cur.reg[22] = sb(col)
        return -1

    # --- explode.c, simkill.c
    def explode(self, tank, crater):
        y = self.INVGet(tank, 23)
        x = self.INVGet(tank, 22)
        if crater and TT[self.fld[y][x] & 0x7f] != 2:
            i = TR_BLAST
        else:
            i = self.fld[y][x] & 0x7f
        self.fldset(y, x, i)

    def simkill(self):
        for i in range(len(self.tanks)):
            c = self.tanks[i]
            if c.reg[61] > 0:
                c.reg[61] = -1
                self.explode(i, -1)
                if c.reg[18]:
                    self.bookout(i)

    # --- movshld.c setdest, movtank.c
    def setdest(self, dist, dir):
        cur = self.cur
        cur.wait = 40
        t = SIMDROW[dir] * dist + cur.reg[23]
        t = 0 if t < 0 else (MAPLAST if t > MAPLAST else t)
        cur.reg[21] = sb(t)
        t = SIMDCOL[dir] * dist + cur.reg[22]
        t = 0 if t < 0 else (MAPLAST if t > MAPLAST else t)
        cur.reg[20] = sb(t)

    def movfwd(self):
        self.setdest(self.opval(), self.cur.reg[19])

    def movback(self):
        self.setdest(self.opval(), (self.cur.reg[19] + 4) & 7)

    # --- oprot.c, tnkrot.c, tnkturn.c
    def oprot(self, dir):
        cur = self.cur
        cur.wait = 16
        if cur.reg[28] < 100 and cur.part[3] and cur.reg[18]:
            dir &= 7
            self.usefuel()
            self.INVSet(self.simcur, 62, dir)       # tnkrot
            cur.reg[1] = sb(dir)

    def opturn(self, dir):
        cur = self.cur
        cur.wait = 16
        if cur.reg[24] < 100 and cur.part[2] and cur.reg[18]:
            dir &= 7
            self.usefuel()
            self.INVSet(self.simcur, 19, dir)       # tnkturn, turret set
            self.INVSet(self.simcur, 62, dir)
            cur.reg[19] = sb(dir)

    def turnxy(self, row, col):
        cur = self.cur
        self.opturn(self.dirto(cur.reg[23], cur.reg[22], row, col))

    def rotxy(self, row, col):
        cur = self.cur
        self.oprot(self.dirto(cur.reg[23], cur.reg[22], row, col))

    def trntoxy(self):
        x = self.opval()
        self.turnxy(self.opval(), x)

    def rottoxy(self):
        x = self.opval()
        self.rotxy(self.opval(), x)

    # --- movshld.c lowshld, movtank.c raishld, scnfor.c selfdst
    def raishld(self):
        cur = self.cur
        self.usefuel()
        if cur.spcl[7] and cur.reg[18]:
            cur.reg[60] = 1
            cur.wait = 10

    def lowshld(self):
        cur = self.cur
        self.usefuel()
        if cur.spcl[7]:
            cur.reg[60] = 0
            cur.wait = 5

    def selfdst(self):
        if not self.cur.reg[61]:
            self.cur.reg[61] = 1

    # --- repair.c
    def repair(self, reg):
        cur = self.cur
        n = cur.reg[37]
        if n:
            cur.reg[37] = sb(n - 1)
            n = cur.reg[reg]
            if n:
                cur.reg[reg] = sb(max(0, n - rand(16) - rand(16) - 5))
                cur.wait = 60
                self.usefuel()
                self.usefuel()

    # --- branch.c, repops.c, rotscn.c
    def opret(self):
        c = self.cur
        if c.depth:
            c.depth -= 1
            self.simpc = c.seg[c.depth]

    def opresum(self):
        if self.cur.depth:
            self.opret()
        else:
            self.simpc = 0

    def opdo(self):
        self.opcall(self.oplab())

    # --- asgops.c, operand.c opset
    def opset(self, reg, val):
        val = 0 if val < 0 else (100 if val > 100 else val)
        self.cur.reg[66 + (reg & 31)] = sb(val)

    def opasgn(self):
        reg = self.byte()
        self.opset(reg, self.opval())

    def opadd(self):
        reg = self.byte()
        a = self.opval()
        self.opset(reg, a + self.opval())

    def opsub(self):
        reg = self.byte()
        val = self.opval()
        self.opset(reg, val - self.opval())

    # --- simthen.c facing / nfacing
    def facing(self, row, col):
        cur = self.cur
        self.simthen(int((self.dirto(cur.reg[23], cur.reg[22], row, col) & 7)
                         == cur.reg[19]))

    def nfacing(self, row, col):
        cur = self.cur
        self.simthen(int((self.dirto(cur.reg[23], cur.reg[22], row, col) & 7)
                         != cur.reg[19]))

    def facexy(self, neg):
        x = self.opval()
        (self.nfacing if neg else self.facing)(self.opval(), x)

    # --- fireops.c getdist, getrand, getrndt, firexy
    def getdist(self):
        cur = self.cur
        d = self.opval()
        y = self.opval()
        cur.reg[41] = sb(max(abs(cur.reg[23] - y), abs(cur.reg[22] - d)))

    def getrand(self):
        self.cur.reg[45] = sb(rand(99) + 1)

    def getrndt(self):
        self.cur.reg[45] = sb(rand(self.opval()) + 1)

    def firexy(self):
        x = self.opval()
        self.dofire(self.opval(), x)

    def firdir(self, r):
        cur = self.cur
        d = cur.reg[r]
        self.dofire(SIMDROW[d] * 4 + cur.reg[23], SIMDCOL[d] * 4 + cur.reg[22])

    def dispatch(self, op):
        c = self.cur
        g = c.reg
        T = {
            9: self.notscan, 10: lambda: self.doscan(4, 16), 13: lambda: self.doscan(3, 45),
            16: lambda: None, 17: lambda: None, 31: lambda: None, 32: lambda: None,
            20: lambda: self.doscan(1, 8), 24: self.lokscan, 25: self.unlscn,
            26: lambda: self.simthen(int(g[4] < 100 and c.part[4] and g[59])),
            27: lambda: self.simthen(int(g[4] >= 100 or not c.part[4] or not g[59])),
            28: lambda: self.simthen(int(g[4] < 100 and c.part[4] != 0)),
            29: lambda: self.simthen(int(g[4] >= 100 or not c.part[4])),
            33: self.jamscan, 34: self.scanned, 35: self.launscn,
            36: lambda: self.doscan(5, 16), 37: lambda: self.doscan(6, 16),
            39: lambda: self.simthen(int(g[15] == 1)), 40: lambda: self.simthen(int(g[15] != 1)),
            45: lambda: self.simthen(g[38]), 46: lambda: self.simthen(int(g[38] == 0)),
            58: lambda: self.doscan(2, 12), 59: lambda: self.simthen(g[12]),
            60: lambda: self.simthen(int(g[12] == 0)), 61: self.comoff, 62: self.comcpy,
            63: lambda: self.simthen(g[8]), 64: self.ifrel, 65: lambda: self.simthen(g[42]),
            66: self.ifadd, 67: self.ifsub, 68: lambda: self.simthen(int(g[42] == 0)),
            70: lambda: self.simthen(int(g[8] == 0)),
            71: lambda: self.simthen(int(bool(g[11]) and g[11] <= 4)),
            72: lambda: self.simthen(int(g[11] == 0 or g[11] > 4)),
            73: lambda: self.simthen(int(bool(g[7]) and g[7] <= 4)),
            74: lambda: self.simthen(int(g[7] == 0 or g[7] > 4)),
            75: lambda: self.simthen(g[37]), 76: lambda: self.simthen(int(g[37] == 0)),
            86: self.transmit, 87: self.comon, 88: self.comclr,
            93: self.keypres, 94: self.keyeq,
            95: lambda: self.objehq(6, 5, True), 96: lambda: self.objehq(6, 5, False),
            97: lambda: self.objehq(14, 13, True), 98: lambda: self.objehq(14, 13, False),
            100: lambda: self.simthen(int(bool(g[44]) and g[44] <= 4)),
            101: lambda: self.simthen(int(g[44] == 0 or g[44] > 4)),
            102: lambda: self.alyact(False), 103: lambda: self.alyact(True),
            # --- the second round: movement, turning, firing, repair,
            # flow control and the assignments.
            0: self.opresum, 1: self.movfwd, 2: self.movback,
            3: lambda: self.dofire(g[6], g[5]), 4: self.selfdst,
            5: lambda: self.opturn(g[19] - self.opval()),
            6: lambda: self.opturn(g[19] + self.opval()),
            7: lambda: self.opturn(self.opval()), 8: self.trntoxy,
            11: lambda: self.turnxy(g[43], g[42]),
            12: lambda: self.turnxy(g[10], g[9]),
            14: lambda: self.simthen(int(g[24] < 100)),
            15: lambda: self.simthen(int(g[24] >= 100)),
            18: lambda: self.simthen(g[60]),
            19: lambda: self.simthen(int(g[60] == 0)),
            21: lambda: self.oprot(g[1] - self.opval()),
            22: lambda: self.oprot(g[1] + self.opval()),
            23: lambda: self.oprot(self.opval()),
            30: lambda: self.dofire(g[10], g[9]),
            38: lambda: self.opturn(g[1]),
            41: lambda: self.simthen(int(g[1] == g[19])),
            42: lambda: self.simthen(int(g[1] != g[19])),
            43: lambda: self.facing(g[10], g[9]),
            44: lambda: self.nfacing(g[10], g[9]),
            47: lambda: self.facing(g[43], g[42]),
            48: lambda: self.nfacing(g[43], g[42]),
            49: self.branch, 50: self.opdo, 51: self.opret,
            52: self.opasgn, 53: self.firexy, 54: self.opadd, 55: self.opsub,
            56: self.rottoxy, 57: lambda: self.rotxy(g[10], g[9]),
            69: lambda: self.facexy(False), 79: lambda: self.facexy(True),
            77: self.raishld, 78: self.lowshld,
            80: lambda: self.oprot(g[19]),
            81: lambda: self.repair(17), 82: lambda: self.repair(25),
            83: lambda: self.repair(24), 84: lambda: self.repair(4),
            85: lambda: self.repair(28),
            89: self.getdist, 90: lambda: self.firdir(19),
            91: lambda: self.firdir(1), 92: lambda: self.dofire(g[14], g[13]),
            99: lambda: self.dofire(g[43], g[42]),
            104: self.getrand, 105: self.getrndt,
            106: lambda: None,      # opbeep: simsfx only
            107: lambda: None,      # opbreak: simstep/simrun, off this state
        }
        T[op]()


OPS = list(range(108))

# The per-pass steps and the predicate that are not opcodes; brute4
# drives them through the same comparison.
PSEUDO = ['move', 'kill', 'dist', 'fldok']


def _scnlock(self):
    cur = self.cur
    lock = cur.reg[59]
    if lock:
        if not (lock & 0x80):
            tank = lock & 15
            slot = 12 if (lock >> 4) == 2 else 8
            if cur.reg[slot] and not self.INVGet(tank, 61):
                x = self.INVGet(tank, 22)
                y = self.INVGet(tank, 23)
                if self.cansee(cur.reg[23], cur.reg[22], y, x):
                    cur.reg[slot - 3] = sb(x)
                    cur.reg[slot - 2] = sb(y)
                else:
                    self.unlscn()
                    return 0
            else:
                self.unlscn()
                return 0
        else:
            self.unlscn()
            return 0
        cur.reg[1] = self.calcdir(cur.reg[23], cur.reg[22], y, x)
        return -1
    return 0


Machine.scnlock = _scnlock
