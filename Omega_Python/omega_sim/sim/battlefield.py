"""Battlefield state — 64×64 tile grid with type lookup."""

from omega_sim.config import (
    TILE_TO_TYPE, OBJECT_TYPE_TANK_FLAG, BATTLEFIELD_SIZE,
    TILE_CRATER, TILE_DAMAGED_STUMP, TILE_DAMAGED_HQ, TILE_WATER_DEEP,
    TILE_HQ_PYRAMID, TILE_BRIDGE_NS, TILE_BRIDGE_EW,
    OBJECT_TYPE_BUILDINGS, OBJECT_TYPE_WATER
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

    def destroy_tile(self, y, x):
        """Destroy a tile (replace with appropriate rubble/crater).

        Mirrors SIM_tank_damage_battlefield_tile from the binary.
        """
        tile_idx = self.get_tile_index(y, x)
        tile_type = TILE_TO_TYPE[tile_idx] if tile_idx < len(TILE_TO_TYPE) else 0

        # Indestructible buildings and water can't be destroyed
        if tile_type == OBJECT_TYPE_BUILDINGS or tile_type == OBJECT_TYPE_WATER:
            return

        if tile_idx == TILE_HQ_PYRAMID:
            new_tile = TILE_DAMAGED_HQ
        elif tile_idx in (TILE_BRIDGE_NS, TILE_BRIDGE_EW):
            new_tile = TILE_WATER_DEEP
        else:
            new_tile = TILE_CRATER

        had_tank = self.is_occupied_by_tank(y, x)
        self.grid[y][x] = new_tile
        if had_tank:
            self.grid[y][x] |= OBJECT_TYPE_TANK_FLAG

    def crush_tree(self, y, x):
        """Replace a tree with a damaged stump (tank drove through it)."""
        had_tank = self.is_occupied_by_tank(y, x)
        self.grid[y][x] = TILE_DAMAGED_STUMP
        if had_tank:
            self.grid[y][x] |= OBJECT_TYPE_TANK_FLAG
