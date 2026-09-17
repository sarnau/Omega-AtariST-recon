"""A C-faithful machine for the phase-4 handlers.

Registers are a 98-entry list of signed BYTEs, the map is 64x64
unsigned bytes (read as signed char), simpc is an index into tr_mem.
Written from recon/omega/*.c, independent of omega_sim.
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


def sb(v):
    v &= 0xFF
    return v - 256 if v > 127 else v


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
                self.tmlive[self.TEAMOF(i)] -= 1
                self.killist.append(i)
                self.numlive -= 1
                fuel = 0
            self.INVSet(i, 18, fuel)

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
        }
        T[op]()


OPS = [9, 10, 13, 16, 17, 20, 24, 25, 26, 27, 28, 29, 31, 32, 33, 34, 35, 36, 37,
       39, 40, 45, 46, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 70, 71, 72, 73,
       74, 75, 76, 86, 87, 88, 93, 94, 95, 96, 97, 98, 100, 101, 102, 103]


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
