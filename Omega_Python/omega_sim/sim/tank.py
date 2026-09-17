"""Tank simulation state."""

from omega_sim.config import (
    SYSVAR_NAME_TO_INDEX, VAR_COUNT, SCANNER_RANGES, SCANNER_ANGLES,
    SPECIAL_REPAIR_KIT, SPECIAL_LAUNCHER, SPECIAL_ENERGY_MISER,
    DRIVE_WEIGHTS,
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
        # Roster slot (simcur in the C).
        self.index = tank_index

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

        # Per-tank fuel-burn counter. SIM_tank_burn_fuel_cycle decrements
        # this by 3 every call, and only when it drops below 1 does the
        # actual FUELLEVEL go down by 1. The counter then resets to the
        # drive system's weight (doubled if Energy Miser is equipped).
        # This makes fuel drain proportional to drive type — heavy
        # drives have higher weight = slower drain. The earlier
        # implementation burned 1 fuel per call, ~30-50x faster than
        # canonical, which is why EIDOLON ran out of fuel in seconds.
        self.fuel_cycle_weight = self._reset_fuel_cycle_weight()

        # Initialize system variables
        self._init_vars(tank_index)

    def _reset_fuel_cycle_weight(self):
        """Return the per-tank weight reset value used by burn_fuel.

        Mirrors the reset path of SIM_tank_burn_fuel_cycle (decomp
        line 13619-13624): the canonical weight is the drive
        system's table entry, doubled when Energy Miser is equipped.
        """
        if 0 < self.drive_system < len(DRIVE_WEIGHTS):
            weight = DRIVE_WEIGHTS[self.drive_system]
        else:
            weight = 0
        if self.special_items[SPECIAL_ENERGY_MISER]:
            weight <<= 1
        return weight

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
            try:
                idx = SYSVAR_NAME_TO_INDEX[name_or_index]
            except KeyError:
                raise KeyError(f'Unknown variable: {name_or_index}')
            return self.vars[idx]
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
            try:
                idx = SYSVAR_NAME_TO_INDEX[name_or_index]
            except KeyError:
                raise KeyError(f'Unknown variable: {name_or_index}')
            if name_or_index in self._DIRECTION_VARS:
                self.vars[idx] = value & 0x07
            else:
                self.vars[idx] = value & 0xFF
            return
        self.vars[name_or_index] = value & 0xFF

    @property
    def dead_state(self):
        """R_ISDEAD as the signed C byte: DEAD_NO 0, DEAD_HIT 1, DEAD_GONE -1.

        Registers are stored unsigned here, so DEAD_GONE reads back as
        255 through ``get_var``; this undoes that.
        """
        v = self.get_var('ISDEAD')
        return v - 256 if v > 127 else v

    @property
    def is_dead(self):
        """``tr_reg[R_ISDEAD] != 0``, the test simexec.c:137 skips on.

        True from the moment tnkhurt/SELF DESTRUCT writes DEAD_HIT.
        A tank that ran out of fuel is NOT dead (usefuel.c never
        writes R_ISDEAD). Use ``dead_state < 0`` for the tnkat/tnkhere
        test (the tank has been blown up and left its square).
        """
        return self.get_var('ISDEAD') != 0

    @is_dead.setter
    def is_dead(self, value):
        # Test convenience: True marks the tank as already blown up
        # (DEAD_GONE), False revives it (DEAD_NO).
        self.set_var('ISDEAD', -1 if value else 0)

    @property
    def shield_up(self):
        return self.get_var('SHIELDUP') != 0

    @shield_up.setter
    def shield_up(self, val):
        self.set_var('SHIELDUP', 1 if val else 0)
