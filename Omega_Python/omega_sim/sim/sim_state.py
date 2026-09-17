"""Global simulation state: the battlefield, the roster and simstat.

The battle setup follows batlset.c (with fldrnd.c/fldok.c for random
placement and simstrt.c/rstbatl.c for the HQ squares), the end test is
simctl.c simover() and the scoring is endbatl.c.
"""

from collections.abc import MutableSet

from omega_sim.config import (
    BATTLEFIELD_SIZE, OBJECT_TYPE_BUILDINGS, OBJECT_TYPE_TANK_FLAG,
    OBJECT_TYPE_WATER, STALL_MAX, TILE_BLAST, TILE_BRIDGE_EW,
    TILE_BRIDGE_NS, TILE_CRATER, TILE_DAMAGED_HQ, TILE_HQ_PYRAMID,
    TILE_TO_TYPE, TILE_WATER_DEEP,
)
from omega_sim.sim import rng
from omega_sim.sim.battlefield import Battlefield
from omega_sim.sim.tank import TankState


# commons.h
TEAM_NONE, TEAM_1, TEAM_2 = 0, 1, 2
TM_TEAM = 15
TM_PLACE = 4
MAPSIZE = BATTLEFIELD_SIZE
MAPLAST = MAPSIZE - 1
POS_NONE = 127          # tnkdist.c posclr(): "no fixed square"
NTANK = 15

# fldok.c: terrain codes no tank may enter, and codes a tank may not
# start on (noenter at 0x3388c, nostart at 0x337ea without its NUL).
NOENTER = frozenset(b'=>?@ABCDHIJKRSUVWX\\^')
NOSTART = frozenset(b',-./01234FG')


class InvalidBattlefield(RuntimeError):
    """batlset() failed: fldrnd() found no square (runsim.c:96-101)."""


class _CommLinkView(MutableSet):
    """``commlink_enabled``: the roster slots whose R_COMMLINK is set.

    The flag itself lives on each tank (``TankState.commlink``,
    register 64); this set-like view keeps the older call sites
    (``i in state.commlink_enabled``, ``.add(i)``, ``.discard(i)``)
    working.
    """

    def __init__(self, tanks):
        self._tanks = tanks

    def __contains__(self, i):
        return (isinstance(i, int) and 0 <= i < len(self._tanks)
                and self._tanks[i].commlink != 0)

    def __iter__(self):
        return (i for i, t in enumerate(self._tanks) if t.commlink)

    def __len__(self):
        return sum(1 for t in self._tanks if t.commlink)

    def add(self, i):
        if 0 <= i < len(self._tanks):
            self._tanks[i].commlink = 1

    def discard(self, i):
        if isinstance(i, int) and 0 <= i < len(self._tanks):
            self._tanks[i].commlink = 0

    def __repr__(self):
        return f'{{{", ".join(str(i) for i in self)}}}'


def _split_team(entry):
    """A roster team entry: an int tkteams byte or a (team, place) pair."""
    if isinstance(entry, (tuple, list)):
        team, place = entry[0], entry[1]
        return team & TM_TEAM, place & TM_TEAM
    return entry & TM_TEAM, (entry >> TM_PLACE) & TM_TEAM


class SimState:
    """Top-level simulation state: battlefield, tanks and simstat.

    ``teams`` is parallel to ``tank_data_list``. Each entry is the .SIM
    team byte (team in the low nibble, place in the high nibble) or a
    ``(team, place)`` pair. The game knows TEAM_NONE (0), TEAM_1 and
    TEAM_2 only; a TEAM_NONE tank is everybody's enemy.

    ``places`` overrides the place nibble (PLACEOF, which becomes
    TANKNUM). When neither ``teams`` nor ``places`` carries one, the
    team tanks are numbered 1, 2, ... in roster order, as savesim.c
    numbers them when a .SIM is saved; TEAM_NONE tanks get 0.

    ``start_squares`` is ``((strty[0], strtx[0]), (strty[1], strtx[1]))``,
    the two teams' HQ squares; a row of 0 means no HQ.

    ``positions`` gives each tank a fixed start square (simstat.posrow /
    poscol); ``None`` or a row >= 64 means a random square (fldrnd).

    ``wins`` carries R_WINS from the previous battle of a series.

    ``scan_table``: optional ``(offsets, scan_data)`` tuple loaded from
    ``SCANTBL.DAT`` (see ``GameData.scantbl``).

    Raises ``InvalidBattlefield`` when a tank cannot be placed.
    """

    def __init__(self, grid, tank_data_list, teams=None, scan_table=None,
                 *, places=None, start_squares=None, positions=None,
                 wins=None):
        numtank = len(tank_data_list)
        if not 1 <= numtank <= NTANK:
            raise ValueError(f'a battle has 1..{NTANK} tanks, got {numtank}')
        if teams is None:
            teams = [0] * numtank
        if len(teams) != numtank:
            raise ValueError(
                f'teams length {len(teams)} != tank count {numtank}'
            )
        split = [_split_team(e) for e in teams]
        for team, _ in split:
            if team not in (TEAM_NONE, TEAM_1, TEAM_2):
                raise ValueError(f'team {team}: the game has teams 0..2 only')
        team_list = [t for t, _ in split]
        if places is None:
            place_list = [p for _, p in split]
            if not any(place_list):
                place_list = self._savesim_places(team_list)
        else:
            place_list = [p & TM_TEAM for p in places]

        # ldfld() loads a fresh map for every battle (simstrt.c,
        # rstbatl.c); work on a copy so the caller's grid stays clean.
        self.battlefield = Battlefield([list(row) for row in grid])
        self.tanks = []
        # Monotonic counter incremented once per ``run_one_tick`` call
        # (one simexec() call). Not part of the game's state; the
        # renderers show it.
        self.tick_count = 0
        self.tracked_tank = 0
        self.visual_events = []  # for rendering projectiles/explosions
        self.scan_table = scan_table
        self.broadcast_codes = {}
        self.commlink_enabled = _CommLinkView(self.tanks)

        # simcpu.strty / strtx (commons.h).
        if start_squares is None:
            start_squares = ((0, 0), (0, 0))
        self.strty = [int(start_squares[0][0]), int(start_squares[1][0])]
        self.strtx = [int(start_squares[0][1]), int(start_squares[1][1])]
        # simstrt.c:162-165 / rstbatl.c:81-84: paint the HQ squares.
        for k in range(2):
            if self.strty[k]:
                self.fldset(self.strty[k], self.strtx[k], TILE_HQ_PYRAMID)

        # simstat (rdstat.c): the stall timer, live counts, the fast
        # pass flag; killist is operand.c's roll of the dead.
        self.stalltm = 0
        self.tmlive = [0, 0, 0]
        self.numlive = numtank
        self.killist = []
        self.toggle_flag = False     # simstat.simflip
        self.simkey = 0              # simstat.simkey (batlset.c:119)
        self.errors = 0              # Error() reports this battle
        self.placings = None         # set by endbatl()

        if positions is None:
            positions = [None] * numtank
        if wins is None:
            wins = [0] * numtank
        self._batlset(tank_data_list, team_list, place_list, positions, wins)

    @staticmethod
    def _savesim_places(teams):
        """savesim.c:28-37: number each team's tanks 1, 2, ... in order."""
        counters = {TEAM_1: 1, TEAM_2: 1}
        places = []
        for team in teams:
            if team in counters:
                places.append(counters[team])
                counters[team] += 1
            else:
                places.append(0)
        return places

    # ---------------------------------------------------------------- setup

    def _batlset(self, tank_data_list, teams, places, positions, wins):
        """batlset.c: set every tank up, in roster order."""
        for i, td in enumerate(tank_data_list):
            tank = TankState(td, i, teams[i], places[i], wins[i])
            self.tanks.append(tank)
            pos = positions[i]
            if pos is not None and pos[0] < MAPSIZE:
                # INVSet clamps to 0..100; fldocc() marks the square.
                tank.set_var('TANKY', max(0, min(pos[0], 100)))
                tank.set_var('TANKX', max(0, min(pos[1], 100)))
                self.battlefield.set_tank_flag(pos[0], pos[1])
            elif not self.fldrnd(i):
                raise InvalidBattlefield(
                    f'Invalid Battlefield: no start square for tank {i}')
            # clrdest(): the destination is the square the tank is on.
            tank.set_var('TANKDESTY', tank.get_var('TANKY'))
            tank.set_var('TANKDESTX', tank.get_var('TANKX'))
            if tank.team:
                n = tank.team - 1
                tank.set_var('ALLYHQY', self.strty[n])
                tank.set_var('ALLYHQX', self.strtx[n])
                self.tmlive[tank.team] += 1
                tank.commlink = 1
            else:
                self.tmlive[TEAM_NONE] += 1

    def fldok(self, y, x, t):
        """fldok.c: may tank ``t`` stand on (y, x)? ``t < 0``: a start square."""
        cell = self.battlefield.grid[y][x]
        ok = True
        if cell & OBJECT_TYPE_TANK_FLAG:
            if self.tnkat(y, x) - 1 != t:
                ok = False
        for i in range(2):
            if ok and y == self.strty[i] and x == self.strtx[i]:
                ok = False
        if ok and cell in NOENTER:
            ok = False
        if ok and t < 0 and cell in NOSTART:
            ok = False
        return ok

    def fldrnd(self, n):
        """fldrnd.c: put tank ``n`` on a random square; False if none.

        500 darts of ``rand(62) + 1`` (row first), then the first good
        square in row-major order.
        """
        ok = False
        row = col = 0
        for _ in range(500):
            row = rng.rand(62) + 1
            col = rng.rand(62) + 1
            ok = self.fldok(row, col, -1)
            if ok:
                break
        if not ok:
            for row in range(1, MAPLAST):
                for col in range(1, MAPLAST):
                    ok = self.fldok(row, col, -1)
                    if ok:
                        break
                if ok:
                    break
        if ok:
            if n < 0:
                self.strty[-1 - n] = row
                self.strtx[-1 - n] = col
            else:
                tank = self.tanks[n]
                tank.set_var('TANKY', row)
                tank.set_var('TANKX', col)
                self.battlefield.grid[row][col] |= OBJECT_TYPE_TANK_FLAG
        return ok

    # ---------------------------------------------------------------- misc

    # Error() messages printed per battle; the rest are only counted.
    MAX_PRINTED_ERRORS = 10

    def report_error(self, msg):
        """prntat.c Error(): the game shows the message and goes on.

        The battle is not stopped (the game waits for a key and
        continues unless the player quits). Only the first few are
        printed; ``errors`` counts them all.
        """
        self.errors += 1
        if self.errors <= self.MAX_PRINTED_ERRORS:
            print(msg)

    def setkey(self, c):
        """simctl.c setkey(): the key IF LAST KEY PRESSED tests (a BYTE)."""
        c &= 0xFF
        self.simkey = c - 256 if c > 127 else c

    # ---------------------------------------------------------------- HQs

    @property
    def hq_owners(self):
        """{(row, col): team} for the HQ start squares that are set."""
        return {(self.strty[k], self.strtx[k]): k + 1
                for k in range(2) if self.strty[k]}

    def hq_team_at(self, y, x):
        """The team whose start square is (y, x), or 0."""
        for k in range(2):
            if self.strty[k] and (y, x) == (self.strty[k], self.strtx[k]):
                return k + 1
        return 0

    # ---------------------------------------------------------------- CommLink

    def nearest_ally_with_commlink(self, tank):
        """Find the nearest alive ally (same team, CommLink on, not self).

        Returns ``(index, ally_tank)`` or ``(-1, None)``. A TEAM_NONE
        tank has no allies.
        """
        self_team = tank.team
        if not self_team:
            return -1, None
        tank_y = tank.get_var('TANKY')
        tank_x = tank.get_var('TANKX')
        best_idx = -1
        best_tank = None
        best_dist = 10 ** 9
        for i, other in enumerate(self.tanks):
            if other is tank or other.is_dead or other.team != self_team:
                continue
            if not other.commlink:
                continue
            d = max(
                abs(other.get_var('TANKY') - tank_y),
                abs(other.get_var('TANKX') - tank_x),
            )
            if d < best_dist:
                best_dist = d
                best_idx = i
                best_tank = other
        return best_idx, best_tank

    # ---------------------------------------------------------------- live counts

    @property
    def idle_counter(self):
        """Old name of ``stalltm``."""
        return self.stalltm

    @idle_counter.setter
    def idle_counter(self, value):
        self.stalltm = value

    @property
    def active_count(self):
        """``simstat.numlive``: tanks not yet destroyed or out of fuel."""
        return self.numlive

    def is_live(self, tank):
        """Still in the battle: not booked out (destroyed or out of fuel).

        An out-of-fuel tank is out of the battle but stays on the map.
        """
        return tank.index not in self.killist and not tank.is_dead

    def book_out(self, tank):
        """Take ``tank`` out of the live counts.

        The three lines usefuel.c:81-83 and simkill.c:99-101 share:

            simstat.tmlive[TEAMOF(simcur)]--;
            killist[simcpu.numtank - simstat.numlive] = simcur;
            simstat.numlive--;
        """
        self.tmlive[tank.team] -= 1
        self.killist.append(tank.index)
        self.numlive -= 1

    def alive_teams(self):
        """The sides still in the battle, for status displays.

        A team tank's side is its team; each TEAM_NONE tank is a side
        of its own (``-(index + 1)``).
        """
        return {t.team if t.team else -(t.index + 1)
                for t in self.tanks if self.is_live(t)}

    # ---------------------------------------------------------------- end

    def simover(self):
        """simctl.c simover(): is the battle over?"""
        return (self.numlive <= 1 or self.stalltm >= STALL_MAX
                or (self.tmlive[TEAM_NONE] <= 0
                    and (self.tmlive[TEAM_1] <= 0
                         or self.tmlive[TEAM_2] <= 0)))

    @property
    def stalled(self):
        """The battle ran STALL_MAX passes without a move step or a shot."""
        return self.stalltm >= STALL_MAX

    def winners(self):
        """The roster slots endbatl.c:78-82 awards a win to.

        Not stalled, R_ISDEAD clear, fuel left, and ``tmlive`` of the
        tank's team non-zero -- a C truth test, so a count that went
        negative (an HQ loss zeroed it, then a team tank died) still
        pays out.
        """
        if self.stalled:
            return []
        return [t.index for t in self.tanks
                if not t.get_var('ISDEAD') and t.get_var('FUELLEVEL')
                and self.tmlive[t.team]]

    def endbatl(self):
        """endbatl.c: award the wins and return the finishing places.

        The result is parallel to ``tanks``: 0 for a survivor, and
        ``min(6, numtank - j - 1)`` for the j-th tank to leave the
        battle. The tkranks/numbatl half belongs to the .SIM runner.
        Calling it twice scores the battle once.
        """
        if self.placings is not None:
            return self.placings
        for i in self.winners():
            tank = self.tanks[i]
            tank.set_var('WINS', min(100, tank.wins + 1))   # INVSet clamps
        numtank = len(self.tanks)
        gone = numtank - self.numlive
        roll = self.killist[:max(0, gone)]
        placings = []
        for tank in self.tanks:
            n = roll.index(tank.index) if tank.index in roll else gone
            if n >= gone:
                placings.append(0)
            else:
                placings.append(min(6, numtank - n - 1))
        self.placings = placings
        return placings

    # ---------------------------------------------------------------- field

    def fldset(self, y, x, code):
        """fldset.c: write terrain ``code`` to (y, x), keeping FM_TANK.

        The tank bit is put back when ``tnkat`` still finds a tank there
        (any tank whose R_ISDEAD is not negative), except for TR_HQ.
        The repaint is the renderer's business.
        """
        if code < 0 or code >= 96:
            return
        if not (0 <= y < BATTLEFIELD_SIZE and 0 <= x < BATTLEFIELD_SIZE):
            return
        grid = self.battlefield.grid
        grid[y][x] = code
        if code != TILE_HQ_PYRAMID and self.tnkat(y, x):
            grid[y][x] |= OBJECT_TYPE_TANK_FLAG

    def hitfld(self, row, col):
        """usefuel.c hitfld(): a shot hits the terrain at (row, col).

        Walls and water are unhurt. An HQ becomes TR_HQRUIN and zeroes
        a team's live count: team 1's if it is start square 0, team 2's
        for any other HQ square. A bridge falls into the water, anything
        else becomes a crater.
        """
        t = self.battlefield.grid[row][col]
        cls = TILE_TO_TYPE[t] if t < len(TILE_TO_TYPE) else 0
        if cls == OBJECT_TYPE_BUILDINGS or cls == OBJECT_TYPE_WATER:
            return
        if t == TILE_HQ_PYRAMID:
            if self.strty[0] == row and self.strtx[0] == col:
                self.tmlive[TEAM_1] = 0
            else:
                self.tmlive[TEAM_2] = 0
            sq = TILE_DAMAGED_HQ
        elif t in (TILE_BRIDGE_NS, TILE_BRIDGE_EW):
            sq = TILE_WATER_DEEP
        else:
            sq = TILE_CRATER
        self.fldset(row, col, sq)

    def explode(self, tank, crater=True):
        """explode.c: blow up ``tank`` on its square.

        With ``crater`` set the square becomes TR_BLAST (81) unless its
        terrain class is TT_WATER (2); otherwise it is written back as it
        stands. Either way it goes through ``fldset``, which drops the
        tank bit because the caller has already set DEAD_GONE.
        """
        y = tank.get_var('TANKY')
        x = tank.get_var('TANKX')
        code = self.battlefield.get_tile_index(y, x)
        if crater and TILE_TO_TYPE[code] != OBJECT_TYPE_WATER:
            code = TILE_BLAST
        self.fldset(y, x, code)
        self.add_visual_event('explosion', x, y)

    # ---------------------------------------------------------------- queries

    def find_tank_at(self, y, x):
        """tnkhere() (cansee.c): the first tank at (y, x), or -1.

        Only a tank whose R_ISDEAD is negative (DEAD_GONE) is passed
        over. A DEAD_HIT tank waiting for the end-of-pass sweep, and a
        tank that ran out of fuel, are still found.
        """
        for i, t in enumerate(self.tanks):
            if (t.get_var('TANKY') == y and t.get_var('TANKX') == x
                    and t.dead_state >= 0):
                return i
        return -1

    def tnkat(self, y, x):
        """tnkat.c: ``tnkhere(y, x) + 1``, 0 for no tank."""
        return self.find_tank_at(y, x) + 1

    # Lifetime in ticks for each visual event kind. Explosions linger
    # the longest so the bloom is visible for several frames; lasers
    # are fast so they fade quickly; projectiles in flight stay until
    # the next opcode advances the simulation.
    _VISUAL_LIFETIME = {
        'explosion': 8,
        'projectile': 4,
        'laser': 2,
        'plasma': 3,
    }

    VISUAL_KINDS = ('explosion', 'projectile', 'laser', 'plasma')

    def add_visual_event(self, event_type, x, y, direction=0):
        """Queue a point visual event for rendering (explosion, hit).

        Each event tracks its own lifetime so different effect kinds
        can fade at different rates. The renderer reads ``frame`` and
        ``max_frames`` to compute an animation phase in [0, 1]. Point
        events are used for impacts — see :meth:`add_visual_trail` for
        projectile / beam events that need to travel over multiple
        tiles.
        """
        max_frames = self._VISUAL_LIFETIME.get(event_type, 4)
        self.visual_events.append({
            'type': event_type,
            'x': x, 'y': y,
            'direction': direction,
            'frame': 0,
            'max_frames': max_frames,
            'path': None,
        })

    def add_visual_trail(self, event_type, path, direction=0):
        """Queue a *trail* visual event along a list of ``(y, x)`` tiles.

        Unlike :meth:`add_visual_event`, which represents an impact at
        a single tile, a trail event describes the whole flight path of
        a projectile or the full sweep of a beam. The renderer reads
        ``path`` and animates one of two ways:

        * ``projectile`` — a single sprite slides from ``path[0]`` to
          ``path[-1]`` as ``frame`` advances, one path cell per frame.
          ``max_frames`` scales with path length so a cross-field shot
          is visible for proportionally longer than a point-blank one.

        * ``laser`` / ``plasma`` — the entire line from ``path[0]`` to
          ``path[-1]`` is drawn at once and fades out across its short
          lifetime, matching the original game's "beam flash" style.

        The head point ``(x, y)`` is set to ``path[-1]`` so legacy
        renderers that ignore ``path`` still display the event at its
        impact site rather than silently dropping it.
        """
        if not path:
            return
        end_y, end_x = path[-1]
        # Projectile events need enough frames to slide their sprite
        # along every tile of the path. Beams (laser/plasma) use the
        # flat per-kind lifetime — they flash the whole line at once.
        base = self._VISUAL_LIFETIME.get(event_type, 4)
        if event_type == 'projectile':
            max_frames = max(base, len(path))
        else:
            max_frames = base
        self.visual_events.append({
            'type': event_type,
            'x': end_x, 'y': end_y,
            'direction': direction,
            'frame': 0,
            'max_frames': max_frames,
            'path': list(path),
        })
