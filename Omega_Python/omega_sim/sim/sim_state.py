"""Global simulation state."""

import random
from omega_sim.sim.tank import TankState
from omega_sim.sim.battlefield import Battlefield
from omega_sim.config import BATTLEFIELD_SIZE, OBJECT_TYPE_TANK_FLAG


class SimState:
    """Top-level simulation state — battlefield + all tanks."""

    def __init__(self, grid, tank_data_list):
        """Initialize simulation from battlefield grid and tank data.

        Args:
            grid: 64×64 list of tile indices (from load_battlefield)
            tank_data_list: list of TankData objects
        """
        self.battlefield = Battlefield(grid)
        self.tanks = []
        self.active_count = len(tank_data_list)
        self.idle_counter = 0
        self.toggle_flag = False
        self.tracked_tank = 0
        self.visual_events = []  # for rendering projectiles/explosions

        # Create tank states with random starting positions
        for i, td in enumerate(tank_data_list):
            team = i + 1  # simple: tank 0 = team 1, tank 1 = team 2
            tank = TankState(td, i, team)
            self._place_tank_randomly(tank, i)
            self.tanks.append(tank)

    def _place_tank_randomly(self, tank, index):
        """Place a tank at a random open position on the battlefield."""
        for _ in range(1000):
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

    def find_tank_at(self, y, x):
        """Find the tank index at position (y, x), or -1."""
        for i, t in enumerate(self.tanks):
            if not t.is_dead and t.get_var('TANKX') == x and t.get_var('TANKY') == y:
                return i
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
