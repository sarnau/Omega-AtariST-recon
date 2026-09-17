"""Global simulation state."""

import random

from omega_sim.config import (
    BATTLEFIELD_SIZE, OBJECT_TYPE_TANK_FLAG, OBJECT_TYPE_WATER, TILE_BLAST,
    TILE_DAMAGED_HQ, TILE_HQ_PYRAMID, TILE_TO_TYPE,
)
from omega_sim.sim.battlefield import Battlefield
from omega_sim.sim.tank import TankState


class SimState:
    """Top-level simulation state — battlefield + all tanks.

    Supports 1–15 cybertanks per battle. The optional ``teams`` argument
    is a list of integers (0–15) parallel to ``tank_data_list``:

    - team == 0 → unique-team-per-tank (free-for-all). Each such tank
      gets ``tank_index + 1`` as its team so opponents from the same
      .SIM file with team 0 still fight each other.
    - team > 0 → real team affiliation. Tanks sharing a non-zero team
      number cooperate (cannot win by killing each other; the team only
      loses when all of its members are dead).
    """

    def __init__(self, grid, tank_data_list, teams=None, scan_table=None):
        """Construct a battle.

        scan_table: optional ``(offsets, scan_data)`` tuple loaded from
        ``SCANTBL.DAT`` (see ``GameData.scantbl``). When supplied,
        ``do_scan()`` walks the original game's precomputed line-of-sight
        sweeps instead of falling back to the simplified 5-wide cone.
        """
        self.battlefield = Battlefield(grid)
        self.tanks = []
        self.idle_counter = 0
        # Monotonic counter incremented once per ``run_one_tick`` call.
        # Not part of the canonical simulation state — just a cheap
        # "how many ticks have elapsed" readout for the renderer's
        # status line. Visible in the bottom strip as ``Tick N``.
        self.tick_count = 0
        self.toggle_flag = False
        self.tracked_tank = 0
        self.visual_events = []  # for rendering projectiles/explosions

        # Optional precomputed scanner sweep table from SCANTBL.DAT.
        self.scan_table = scan_table

        # CommLink state (see _handle_* methods in opcodes/special.py).
        # commlink_enabled is a set of tank indices that have had
        # ``Switch CommLink On`` executed. broadcast_codes holds the
        # most recent ``Transmit Code N`` value for each tank.
        self.commlink_enabled = set()
        self.broadcast_codes = {}

        # HQ ownership (populated by _assign_hq_ownership). Keys are
        # (y, x) tuples of HQ pyramid tiles; values are the owning
        # team id. Also maintained in team_hqs for fast per-team lookup.
        self.hq_owners = {}
        self.team_hqs = {}

        if teams is None:
            teams = [0] * len(tank_data_list)
        if len(teams) != len(tank_data_list):
            raise ValueError(
                f'teams length {len(teams)} != tank count {len(tank_data_list)}'
            )

        # Resolve team 0 → unique team per tank (preserves the old 1v1
        # behavior when no .SIM is loaded).
        resolved_teams = []
        for i, t in enumerate(teams):
            resolved_teams.append(t if t > 0 else i + 1)

        # Live-tank bookkeeping, as batlset.c:77-121 sets it up and
        # usefuel.c:79-84 / simkill.c:98-102 maintain it:
        #   tmlive[TEAMOF(i)]  live tanks per C team (0 = no team),
        #   numlive            live tanks in all,
        #   killist            roster slots in the order they left the
        #                      battle (destroyed, or out of fuel).
        # The game only has teams 0..2 (tmlive[3]); Python accepts up
        # to 15, so the list is sized for TEAMOF's whole nibble.
        self.tmlive = [0] * 16
        self.numlive = len(tank_data_list)
        self.killist = []

        for i, td in enumerate(tank_data_list):
            tank = TankState(td, i, resolved_teams[i])
            # TEAMOF(i): the team as the .SIM stores it, 0 = no team.
            tank.c_team = teams[i] & 15
            self.tmlive[tank.c_team] += 1
            self._place_tank_in_quadrant(tank, i, resolved_teams[i], len(tank_data_list))
            self.tanks.append(tank)

        # After all tanks are placed, assign HQ ownership by proximity
        # and initialize each tank's ALLYHQX/ALLYHQY system variables.
        self._assign_hq_ownership()

    # ---------------------------------------------------------------- spawn

    def _team_quadrant(self, team, tank_count):
        """Return ``(y_lo, y_hi, x_lo, x_hi)`` spawn rect for a team.

        Two-team battles get opposite corners. Anything else (including
        the legacy 1v1 case where each tank is its own team) gets
        per-team quadrants in row-major order so different teams stay
        away from each other.
        """
        size = BATTLEFIELD_SIZE
        if tank_count <= 2:
            # Original 1v1 behavior: opposite corners.
            if team == 1:
                return (1, size // 2, 1, size // 2)
            return (size // 2, size - 2, size // 2, size - 2)

        # General case: 4-quadrant rotation by team index. Tanks on the
        # same team share a quadrant, tanks on different teams don't.
        quadrants = [
            (1, size // 2, 1, size // 2),
            (size // 2, size - 2, size // 2, size - 2),
            (1, size // 2, size // 2, size - 2),
            (size // 2, size - 2, 1, size // 2),
        ]
        return quadrants[(team - 1) % 4]

    def _try_place_tank(self, tank, y_lo, y_hi, x_lo, x_hi, attempts=2000):
        """Roll up to ``attempts`` random tiles in the rect; place on first hit.

        A tile is "open" if its type is ``<= 1`` (road/grass) and no
        other tank already occupies it. Returns True on success.
        """
        for _ in range(attempts):
            x = random.randint(x_lo, x_hi)
            y = random.randint(y_lo, y_hi)
            tile_type = self.battlefield.get_type(y, x)
            if tile_type <= 1 and not self.battlefield.is_occupied_by_tank(y, x):
                tank.set_var('TANKX', x)
                tank.set_var('TANKY', y)
                tank.set_var('TANKDESTX', x)
                tank.set_var('TANKDESTY', y)
                # TODO(phase 2): batlset.c:86 zeroes every register, so the
                # game starts every tank facing north with its scanner north
                # (0). These headings and the quadrant placement above
                # (fldrnd.c, which draws from the game's rand()) are setup
                # work left for the battle-setup port.
                tank.set_var('TANKDIR', random.randint(0, 7))
                tank.set_var('SCANDIR', random.randint(0, 7))
                self.battlefield.set_tank_flag(y, x)
                return True
        return False

    def _place_tank_in_quadrant(self, tank, index, team, tank_count):
        """Place a tank at a random open position in its team's quadrant.

        Tries the team's quadrant first; falls back to the whole map if
        the quadrant has no openings (e.g. it's solid building tiles).
        Raises ``RuntimeError`` only if BOTH searches fail — the spawn
        is unrecoverable, not silently broken.
        """
        y_lo, y_hi, x_lo, x_hi = self._team_quadrant(team, tank_count)
        if self._try_place_tank(tank, y_lo, y_hi, x_lo, x_hi):
            return
        if self._try_place_tank(tank, 1, BATTLEFIELD_SIZE - 2,
                                1, BATTLEFIELD_SIZE - 2):
            return
        raise RuntimeError(f'Could not find open position for tank {index}')

    # ---------------------------------------------------------------- HQ ownership

    def _assign_hq_ownership(self):
        """Scan the battlefield for HQ pyramid tiles and assign them to teams.

        Each HQ tile is assigned to whichever team has the nearest tank
        at placement time. After assignment every tank gets ``ALLYHQX``
        and ``ALLYHQY`` set to the nearest friendly HQ (0 if none).

        This replaces the previous "any HQ > 2 tiles away is enemy"
        fudge used in ``do_scan()``.
        """
        size = BATTLEFIELD_SIZE
        hq_tiles = []
        for y in range(size):
            for x in range(size):
                idx = self.battlefield.get_tile_index(y, x)
                if idx in (TILE_HQ_PYRAMID, TILE_DAMAGED_HQ):
                    hq_tiles.append((y, x))

        for hy, hx in hq_tiles:
            best_team = 0
            best_dist = 10 ** 9
            for t in self.tanks:
                tx = t.get_var('TANKX')
                ty = t.get_var('TANKY')
                d = max(abs(ty - hy), abs(tx - hx))  # Chebyshev
                if d < best_dist:
                    best_dist = d
                    best_team = t.team
            if best_team:
                self.hq_owners[(hy, hx)] = best_team
                self.team_hqs.setdefault(best_team, []).append((hy, hx))

        # Populate per-tank friendly HQ coordinates.
        for t in self.tanks:
            hqs = self.team_hqs.get(t.team, [])
            if not hqs:
                continue
            tx = t.get_var('TANKX')
            ty = t.get_var('TANKY')
            # Pick the friendly HQ nearest to this specific tank.
            nearest = min(hqs, key=lambda pt: max(abs(pt[0] - ty), abs(pt[1] - tx)))
            t.set_var('ALLYHQX', nearest[1])
            t.set_var('ALLYHQY', nearest[0])

    def hq_team_at(self, y, x):
        """Return the team that owns the HQ at (y, x), or 0 if unowned."""
        return self.hq_owners.get((y, x), 0)

    # ---------------------------------------------------------------- CommLink

    def nearest_ally_with_commlink(self, tank):
        """Find the nearest alive ally (same team, CommLink on, not self).

        Returns ``(index, ally_tank)`` or ``(-1, None)`` if no eligible
        ally exists. Distance is Chebyshev (matches the scanner's
        distance metric).
        """
        self_team = tank.team
        tank_y = tank.get_var('TANKY')
        tank_x = tank.get_var('TANKX')
        best_idx = -1
        best_tank = None
        best_dist = 10 ** 9
        for i, other in enumerate(self.tanks):
            if other is tank or other.is_dead or other.team != self_team:
                continue
            if i not in self.commlink_enabled:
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
    def active_count(self):
        """``simstat.numlive``: tanks not yet destroyed or out of fuel."""
        return self.numlive

    def book_out(self, tank):
        """Take ``tank`` out of the live counts.

        The three lines usefuel.c:81-83 and simkill.c:99-101 share:

            simstat.tmlive[TEAMOF(simcur)]--;
            killist[simcpu.numtank - simstat.numlive] = simcur;
            simstat.numlive--;
        """
        self.tmlive[tank.c_team] -= 1
        self.killist.append(tank.index)
        self.numlive -= 1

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
        if code != TILE_HQ_PYRAMID and self.find_tank_at(y, x) >= 0:
            grid[y][x] |= OBJECT_TYPE_TANK_FLAG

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
        """tnkhere()/tnkat(): the first tank at (y, x), or -1.

        Only a tank whose R_ISDEAD is negative (DEAD_GONE) is passed
        over (cansee.c tnkhere, tnkat.c). A DEAD_HIT tank waiting for
        the end-of-pass sweep, and a tank that ran out of fuel, are
        still found.
        """
        for i, t in enumerate(self.tanks):
            if (t.get_var('TANKY') == y and t.get_var('TANKX') == x
                    and t.dead_state >= 0):
                return i
        return -1

    def alive_teams(self):
        """Return the set of team ids that still have a live tank.

        A tank is live until it is destroyed or books out of the battle
        by running dry (``killist``).
        """
        return {t.team for i, t in enumerate(self.tanks)
                if not t.is_dead and i not in self.killist}

    def teams_with_intact_hq(self):
        """Return the set of teams that still have at least one intact HQ.

        Checks the actual battlefield tile at each owned HQ position.
        A team whose HQs have ALL been destroyed (converted from
        ``TILE_HQ_PYRAMID`` to ``TILE_DAMAGED_HQ``) is not in the
        returned set.  Teams that were never assigned any HQ tiles are
        also absent — they are unaffected by HQ-based elimination.
        """
        intact = set()
        for team, hq_list in self.team_hqs.items():
            for hy, hx in hq_list:
                if self.battlefield.get_tile_index(hy, hx) == TILE_HQ_PYRAMID:
                    intact.add(team)
                    break  # one intact HQ is enough
        return intact

    def battle_winner(self):
        """Return the winning team id, or 0 if the battle is not over.

        Two routes to victory (per the OMEGA manual, Section 3):

        1. Terminate all opposing team members.
        2. Destroy the enemy team's headquarters.

        A team is considered eliminated if all its tanks are dead **or**
        if every HQ tile assigned to it has been destroyed (converted
        to ``TILE_DAMAGED_HQ``). Teams that were never assigned any HQ
        tiles can only be eliminated by route 1.

        Returns ``-1`` for a draw (no teams left).
        """
        alive = self.alive_teams()

        # HQ elimination: a team whose HQs have ALL been destroyed
        # is removed from the alive set even if it still has tanks.
        if self.team_hqs:
            hq_intact = self.teams_with_intact_hq()
            # Only penalize teams that actually *had* HQs assigned.
            hq_teams = set(self.team_hqs.keys())
            hq_eliminated = hq_teams - hq_intact
            alive = alive - hq_eliminated

        if len(alive) > 1:
            return 0
        if len(alive) == 1:
            return next(iter(alive))
        return -1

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
