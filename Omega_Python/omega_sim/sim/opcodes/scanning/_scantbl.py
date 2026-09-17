"""doscan() (doscan.c): the sweep behind every SCAN FOR and DETECT.

A line-for-line port. ``what`` is the tnkrec.h SK_* kind and
``lastreg`` the kind's type register (scnfor.c, fireops.c):

    SCAN FOR CLOSEST OBJECT   doscan(SK_OBJECT, R_OBJTYPE)
    SCAN FOR ENEMY TANK       doscan(SK_ENEMY,  R_ENEMYTYPE)
    SCAN FOR ENEMY HQ         doscan(SK_HQ,     R_RANDOMNUM)
    DETECT ... AT <dir>       doscan(SK_OBSDIR,  R_OBSTACLETYPE)
    DETECT ... TANK DIRECTION doscan(SK_OBSTANK, R_OBSTACLETYPE)
    DETECT ... SCANNER DIR.   doscan(SK_OBSSCAN, R_OBSTACLETYPE)

The answer goes to lastreg (type), lastreg-1 (distance), lastreg-2
(row) and lastreg-3 (column); an HQ scan keeps lastreg (RANDOMNUM).
"""

from omega_sim.sim.opcodes._helpers import (
    CY_DETECT, CY_SCAN, DMG_MAX, FT_TANK, MAPLAST, OB_TANK,
    R_DRAWDIR, R_FUELLEVEL, R_SCANANGLE, R_SCANDAMAGE, R_SCANDIR,
    R_SCANLOCK, R_SCANMODE, R_SCANRANGE, R_SHIELDUP, R_TANKDIR, R_TANKX,
    R_TANKY, SK_ENEMY, SK_HQ, SK_OBJECT, SK_OBSDIR, SK_OBSTANK,
    TT_DEBRIS, TT_WATER, burn_fuel, cansee, clamp, read_var_or_value,
    terrtyp,
)
from omega_sim.config import TILE_HQ_PYRAMID

from ._scantbl_data import default_scan_table

_DEFAULT_TABLE = None


def scan_table(state):
    """The SCANTBL.DAT image the battle uses (rdscan.c)."""
    global _DEFAULT_TABLE
    table = getattr(state, 'scan_table', None)
    if table is not None:
        return table
    if _DEFAULT_TABLE is None:
        _DEFAULT_TABLE = default_scan_table()
    return _DEFAULT_TABLE


def _fldclip(v):
    """cansee.c fldclip(), one coordinate."""
    if v < 0:
        return 0
    if v > MAPLAST:
        return MAPLAST
    return v


def _byte(data, p):
    """``*p`` for an offset into the table past its 80-byte header."""
    if 0 <= p < len(data):
        return data[p]
    return 0


def sweep(state, simcur, what, sr, sc, dir_, rng_, n):
    """The ray walk of doscan.c:105-186.

    Returns ``(type, row, col)`` for the first hit in walk order, or
    None. ``type`` is what goes into lastreg (None for an HQ scan).
    """
    offsets, data = scan_table(state)
    base = p = offsets[(rng_ * 8 + dir_) % len(offsets)]
    grid = state.battlefield.grid
    tanks = state.tanks
    me = tanks[simcur]
    r1 = r2 = sr
    c1 = c2 = sc
    n -= 1
    while n >= 0:
        n -= 1
        t = _byte(data, p)
        p += 1
        if (t & 240) == 128:
            p = base + (t & 15)
            t = _byte(data, p)
            p += 1
        r1 += t
        c1 += _byte(data, p)
        r2 += _byte(data, p + 1)
        c2 += _byte(data, p + 2)
        p += 3
        r1 = _fldclip(r1)
        c1 = _fldclip(c1)
        r2 = _fldclip(r2)
        c2 = _fldclip(c2)
        r = r1
        c = c1
        while True:
            t = grid[r][c]
            if t & 0x80:
                if what != SK_HQ:
                    k = state.find_tank_at(r, c)       # tnkhere()
                    if k >= 0 and k != simcur:
                        if (what >= SK_OBSDIR or not me.tkteams
                                or tanks[k].team != me.team):
                            if what != SK_ENEMY or cansee(state, sr, sc, r, c):
                                return (OB_TANK if what >= SK_OBSDIR
                                        else k + FT_TANK), r, c
            elif what != SK_ENEMY:
                if what == SK_OBJECT:
                    k = terrtyp(t)
                    if k >= TT_DEBRIS:
                        return k, r, c
                elif what == SK_HQ:
                    if t == TILE_HQ_PYRAMID:
                        team = me.team
                        if not team or (_strt(state, 'strty', 2 - team) == r
                                        and _strt(state, 'strtx', 2 - team) == c):
                            if cansee(state, sr, sc, r, c):
                                return None, r, c
                else:
                    k = terrtyp(t)
                    if k >= TT_WATER:
                        return k, r, c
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
                or (r1 >= MAPLAST and r2 >= MAPLAST)
                or (c1 >= MAPLAST and c2 >= MAPLAST)):
            break
    return None


def _strt(state, name, i):
    """simcpu.strty[i] / strtx[i] (commons.h), i in 0..1 for team tanks.

    A TEAM_NONE tank never gets here (``!t`` short-cuts), so the index
    is always 0 or 1.
    """
    return getattr(state, name)[i]


def doscan(state, tank, what, lastreg, direction=None):
    """doscan.c doscan(what, lastreg).

    ``direction`` stands in for the operand of DETECT OBSTRUCTION AT
    <dir> (SK_OBSDIR); without it the operand is read from the program
    here, after the registers are cleared and the fuel is burned, as
    the C reads it.
    """
    reg = tank.vars
    reg[R_SCANMODE] = what & 0xFF
    if what >= SK_OBSDIR:
        tank.needed_cycles = CY_DETECT
    else:
        reg[R_SCANLOCK] = 0
        tank.needed_cycles = CY_SCAN
    if what != SK_HQ:
        reg[lastreg] = 0
    reg[lastreg - 1] = 0
    reg[lastreg - 2] = 0
    reg[lastreg - 3] = 0
    burn_fuel(tank, state)
    dir_ = tank.reg(R_SCANDIR)
    if what >= SK_OBSDIR:
        if what == SK_OBSDIR:
            if direction is None:
                direction = read_var_or_value(tank)
            dir_ = direction & 7
        elif what == SK_OBSTANK:
            dir_ = tank.reg(R_TANKDIR)
        rng_ = 0
        n = 3
    else:
        if (tank.reg(R_SCANDAMAGE) >= DMG_MAX or not tank.scanner
                or not tank.reg(R_FUELLEVEL)):
            return
        rng_ = tank.reg(R_SCANANGLE)
        n = tank.reg(R_SCANRANGE)
        if tank.reg(R_SHIELDUP):
            n = n >> 1
        if dir_ & 1:
            n = n << 1
    # tnkrot(simcur, dir): INVSet(tank, R_DRAWDIR, dir).
    reg[R_DRAWDIR] = clamp(dir_, 0, 100)
    sr = tank.reg(R_TANKY)
    sc = tank.reg(R_TANKX)
    hit = sweep(state, tank.index, what, sr, sc, dir_, rng_, n)
    if hit is None:
        return
    typ, r, c = hit
    if typ is not None:
        reg[lastreg] = typ & 0xFF
    reg[lastreg - 1] = max(abs(sr - r), abs(sc - c))
    reg[lastreg - 2] = r
    reg[lastreg - 3] = c
