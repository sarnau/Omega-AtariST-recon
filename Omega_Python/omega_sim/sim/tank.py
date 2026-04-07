"""Tank simulation state."""

from omega_sim.config import (
    SYSVAR, VAR_COUNT, SCANNER_RANGES, SCANNER_ANGLES,
    SPECIAL_REPAIR_KIT, SPECIAL_LAUNCHER
)


class TankState:
    """Runtime state for one cybertank during simulation."""

    def __init__(self, tank_data, tank_index, team=0):
        self.name = tank_data.name
        self.tank_class = tank_data.tank_class
        self.fuel_cells = tank_data.fuel_cells
        self.drive_system = tank_data.drive_system
        self.weapon = tank_data.weapon
        self.scanner = tank_data.scanner
        self.special_items = list(tank_data.special_items)
        self.team = team  # 0 = no team, 1 or 2

        # P-code
        self.pcode = tank_data.pcode
        self.pc = 0
        self.call_stack = []  # max 8 levels

        # CPU cycles remaining for current action
        self.needed_cycles = 0

        # System variables. Indexed by the SYSVAR table (0..0x3B);
        # the named accessors get_var/set_var go through this array.
        self.vars = [0] * VAR_COUNT

        # User variables. CCL programs allocate up to 48 of these
        # (indices 0..0x2F). They MUST live in separate storage from
        # system variables: in the byte stream, ``var = 0x86`` means
        # "user var 6", which a CCL script using OBJY (sysvar at index
        # 6) must NOT collide with. The original game stores them in
        # a separate 48-byte region of the TANK_SIMULATOR_STRUCT.
        self.user_vars = [0] * 0x30

        # Death flag
        self.is_dead = False

        # Initialize system variables
        self._init_vars(tank_index)

    def _init_vars(self, tank_index):
        """Initialize system variables from chassis data (mirrors SIM_startup)."""
        # Scanner setup
        if self.scanner > 0:
            scanner_type = self.scanner
            if scanner_type == 10:  # 50Hm-90°
                self.set_var('SCANANGLE', 4)
            else:
                self.set_var('SCANANGLE', ((scanner_type - 1) % 3) + 1)
            self.set_var('SCANRANGE', SCANNER_RANGES[scanner_type])

        # Fuel
        self.set_var('FUELLEVEL', self.fuel_cells * 10)

        # Tank identity
        self.set_var('TANKNUM', tank_index)

        # Weapon type (stored for reference)
        # self.set_var('TANKWEAPON', self.weapon)  # internal var

        # Repair kits: 4 charges
        if self.special_items[SPECIAL_REPAIR_KIT]:
            self.set_var('KITSLEFT', 4)

        # Remote launcher: 4 charges
        if self.special_items[SPECIAL_LAUNCHER]:
            self.set_var('REMOTESLEFT', 4)

        # Destination = current position (no movement)
        self.set_var('TANKDESTX', 0)
        self.set_var('TANKDESTY', 0)

    def get_var(self, name_or_index):
        """Get a variable by name or index."""
        if isinstance(name_or_index, str):
            for idx, n in SYSVAR.items():
                if n == name_or_index:
                    return self.vars[idx]
            raise KeyError(f'Unknown variable: {name_or_index}')
        return self.vars[name_or_index]

    # Direction-typed system variables are always normalized to the
    # 8-direction range [0, 7] on write. Without this, CCL scripts that
    # do ``Set TankDir = 42`` (perfectly legal) would leave a value
    # in the var that the renderer's DIR_NAMES[] lookup and various
    # opcode handlers' DIR_DY[]/DIR_DX[] indexing cannot handle.
    _DIRECTION_VARS = frozenset({'TANKDIR', 'SCANDIR'})

    def set_var(self, name_or_index, value):
        """Set a variable by name or index."""
        if isinstance(name_or_index, str):
            for idx, n in SYSVAR.items():
                if n == name_or_index:
                    if n in self._DIRECTION_VARS:
                        self.vars[idx] = value & 0x07
                    else:
                        self.vars[idx] = value & 0xFF
                    return
            raise KeyError(f'Unknown variable: {name_or_index}')
        self.vars[name_or_index] = value & 0xFF

    @property
    def shield_up(self):
        return self.get_var('SHIELDUP') != 0

    @shield_up.setter
    def shield_up(self, val):
        self.set_var('SHIELDUP', 1 if val else 0)
