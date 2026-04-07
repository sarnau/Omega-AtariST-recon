"""Global simulation state."""

import random

from omega_sim.config import BATTLEFIELD_SIZE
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

    def __init__(self, grid, tank_data_list, teams=None):
        self.battlefield = Battlefield(grid)
        self.tanks = []
        self.active_count = len(tank_data_list)
        self.idle_counter = 0
        self.toggle_flag = False
        self.tracked_tank = 0
        self.visual_events = []  # for rendering projectiles/explosions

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

        for i, td in enumerate(tank_data_list):
            tank = TankState(td, i, resolved_teams[i])
            self._place_tank_in_quadrant(tank, i, resolved_teams[i], len(tank_data_list))
            self.tanks.append(tank)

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

    def _place_tank_in_quadrant(self, tank, index, team, tank_count):
        """Place a tank at a random open position in its team's quadrant."""
        y_lo, y_hi, x_lo, x_hi = self._team_quadrant(team, tank_count)

        for _ in range(2000):
            x = random.randint(x_lo, x_hi)
            y = random.randint(y_lo, y_hi)
            tile_type = self.battlefield.get_type(y, x)
            if tile_type <= 1 and not self.battlefield.is_occupied_by_tank(y, x):
                tank.set_var('TANKX', x)
                tank.set_var('TANKY', y)
                tank.set_var('TANKDESTX', x)
                tank.set_var('TANKDESTY', y)
                tank.set_var('TANKDIR', random.randint(0, 7))
                tank.set_var('SCANDIR', random.randint(0, 7))
                self.battlefield.set_tank_flag(y, x)
                return
        # Fallback: search the whole map.
        for _ in range(2000):
            x = random.randint(1, BATTLEFIELD_SIZE - 2)
            y = random.randint(1, BATTLEFIELD_SIZE - 2)
            tile_type = self.battlefield.get_type(y, x)
            if tile_type <= 1 and not self.battlefield.is_occupied_by_tank(y, x):
                tank.set_var('TANKX', x)
                tank.set_var('TANKY', y)
                tank.set_var('TANKDESTX', x)
                tank.set_var('TANKDESTY', y)
                tank.set_var('TANKDIR', random.randint(0, 7))
                tank.set_var('SCANDIR', random.randint(0, 7))
                self.battlefield.set_tank_flag(y, x)
                return
        raise RuntimeError(f'Could not find open position for tank {index}')

    # Backwards-compat alias for any caller still using the old name.
    _place_tank_randomly = _place_tank_in_quadrant

    # ---------------------------------------------------------------- queries

    def find_tank_at(self, y, x):
        """Find the tank index at position (y, x), or -1."""
        for i, t in enumerate(self.tanks):
            if not t.is_dead and t.get_var('TANKX') == x and t.get_var('TANKY') == y:
                return i
        return -1

    def alive_teams(self):
        """Return the set of team ids that still have at least one alive tank."""
        return {t.team for t in self.tanks if not t.is_dead}

    def battle_winner(self):
        """Return the winning team id, or 0 if the battle is not over.

        The battle is over when only one team has tanks alive (or zero,
        for a draw). Returns -1 for a draw.
        """
        alive = self.alive_teams()
        if len(alive) > 1:
            return 0
        if len(alive) == 1:
            return next(iter(alive))
        return -1

    def add_visual_event(self, event_type, x, y, direction=0):
        """Queue a visual event for rendering (projectile, explosion, etc.)."""
        self.visual_events.append({
            'type': event_type,
            'x': x, 'y': y,
            'direction': direction,
            'frame': 0,
            'max_frames': 8,
        })
