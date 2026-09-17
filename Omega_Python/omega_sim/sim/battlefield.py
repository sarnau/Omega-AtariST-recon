"""Battlefield state — 64×64 tile grid with type lookup.

Terrain changes (a shot, a crushed tree or house, a wreck) go through
``SimState.fldset`` (fldset.c), which knows the roster and so can put
the tank bit back the way the game does; see ``SimState.hitfld`` and
``SimState.explode``.
"""

from omega_sim.config import (
    TILE_TO_TYPE, OBJECT_TYPE_TANK_FLAG, BATTLEFIELD_SIZE,
)


class Battlefield:
    """64×64 battlefield grid."""

    def __init__(self, grid):
        """grid: list of 64 rows, each a list of 64 tile indices."""
        self.grid = grid

    def get_tile(self, y, x):
        """Get raw tile byte at (y, x). Bit 7 = tank present."""
        if 0 <= x < BATTLEFIELD_SIZE and 0 <= y < BATTLEFIELD_SIZE:
            return self.grid[y][x]
        return 0

    def get_tile_index(self, y, x):
        """Get tile index (without tank flag)."""
        return self.get_tile(y, x) & 0x7F

    def get_type(self, y, x):
        """Get object type at (y, x)."""
        tile = self.get_tile(y, x)
        if tile & OBJECT_TYPE_TANK_FLAG:
            return 7  # cybertank
        idx = tile & 0x7F
        if idx < len(TILE_TO_TYPE):
            return TILE_TO_TYPE[idx]
        return 0

    def is_occupied_by_tank(self, y, x):
        """Check if a tank is at (y, x)."""
        return bool(self.get_tile(y, x) & OBJECT_TYPE_TANK_FLAG)

    def set_tank_flag(self, y, x):
        """Mark a tile as having a tank on it."""
        if 0 <= x < BATTLEFIELD_SIZE and 0 <= y < BATTLEFIELD_SIZE:
            self.grid[y][x] |= OBJECT_TYPE_TANK_FLAG

    def clear_tank_flag(self, y, x):
        """Remove the tank flag from a tile."""
        if 0 <= x < BATTLEFIELD_SIZE and 0 <= y < BATTLEFIELD_SIZE:
            self.grid[y][x] &= 0x7F
