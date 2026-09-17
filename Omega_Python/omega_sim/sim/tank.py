"""Tank simulation state (struct tnkrec, tnkrec.h)."""

from omega_sim.config import (
    SYSVAR_NAME_TO_INDEX, VAR_COUNT,
    SPECIAL_REPAIR_KIT, SPECIAL_LAUNCHER, SPECIAL_ENERGY_MISER,
    DRIVE_WEIGHTS,
)

# tnkrec.h register numbers the named table does not cover.
R_COMMLINK = 64
R_USER = 66
NUSERVAR = 32
NREG = 98


def _c_mod(a, b):
    """C's ``%``: the result takes the sign of the dividend."""
    r = abs(a) % abs(b)
    return -r if a < 0 else r


class TankState:
    """Runtime state for one cybertank during simulation.

    ``team`` is TEAMOF(i), the .SIM team nibble: 0 (TEAM_NONE), 1 or 2.
    ``place`` is PLACEOF(i), the tank's number within its team.
    ``wins`` is R_WINS, the one register batlset.c keeps across battles.
    """

    def __init__(self, tank_data, tank_index, team=0, place=0, wins=0):
        self.name = tank_data.name
        self.tank_class = tank_data.tank_class
        self.fuel_cells = tank_data.fuel_cells
        self.drive_system = tank_data.drive_system
        self.weapon = tank_data.weapon
        self.scanner = tank_data.scanner
        self.special_items = list(tank_data.special_items)
        self.team = team
        self.place = place
        # Roster slot (simcur in the C).
        self.index = tank_index

        # P-code
        self.pcode = tank_data.pcode
        self.pc = 0
        self.call_stack = []  # tr_seg[8] / tr_depth

        # tr_wait: CPU cycles still owed for the last opcode
        self.needed_cycles = 0

        # Registers 0..63, indexed like tr_reg[] (config.SYSVAR).
        self.vars = [0] * VAR_COUNT

        # R_COMMLINK (64): the CommLink is switched on. SimState's
        # ``commlink_enabled`` set is a view over this flag.
        self.commlink = 0

        # User variables, tr_reg[R_USER + n]. The game has 32
        # (tnkrec.h NUSERVAR); OP_SET stores to ``reg & 31`` (operand.c
        # opset). The list is kept 48 long so that an operand byte for
        # user variable 32..47, which the C reads past the register file
        # (see ``reg``), still indexes; those 16 slots are never written
        # by a program.
        self.user_vars = [0] * 0x30

        # tkclock[i]: batlset.c:101 fills it from cpuspd[] WITHOUT the
        # Energy Miser doubling; only usefuel's refill doubles it.
        self.fuel_cycle_weight = self._initial_fuel_clock()

        self._init_vars(wins)

    def _initial_fuel_clock(self):
        """batlset.c:101: ``tkclock[i] = cpuspd[tr_part[PART_DRIVE]]``."""
        if 0 <= self.drive_system < len(DRIVE_WEIGHTS):
            return DRIVE_WEIGHTS[self.drive_system]
        return 0

    def _reset_fuel_cycle_weight(self):
        """usefuel.c:74-77, the refill: cpuspd[drive], doubled by the Miser."""
        weight = self._initial_fuel_clock()
        if self.special_items[SPECIAL_ENERGY_MISER]:
            weight <<= 1
        return weight

    def _init_vars(self, wins):
        """The per-tank register setup of batlset.c:82-116.

        ``memset(tr_reg, NREG, 0)`` keeps only R_WINS; placement, the
        destination (clrdest) and the team registers (ALLYHQ, COMMLINK)
        are SimState's part of batlset.
        """
        self.set_var('WINS', wins)
        n = self.scanner
        if n == 10:
            self.set_var('SCANANGLE', 4)
        else:
            # (n - 1) % 3 + 1 with C's truncating %: part 0 gives 0.
            self.set_var('SCANANGLE', _c_mod(n - 1, 3) + 1)
        self.set_var('SCANRANGE', 20 if n < 4 else 35 if n < 7 else 50)
        self.set_var('FUELLEVEL', self.fuel_cells * 10)
        # batlset.c:103: TANKNUM = PLACEOF(i) & TM_TEAM.
        self.set_var('TANKNUM', self.place & 15)
        # batlset.c:104
        self.set_var('TANKWEAPON', self.weapon)
        if self.special_items[SPECIAL_REPAIR_KIT]:
            self.set_var('KITSLEFT', 4)
        if self.special_items[SPECIAL_LAUNCHER]:
            self.set_var('REMOTESLEFT', 4)

    # ------------------------------------------------------------ registers

    @property
    def tkteams(self):
        """simcpu.tkteams[i], the signed BYTE: place << 4 | team."""
        v = ((self.place & 15) << 4) | (self.team & 15)
        return v - 256 if v > 127 else v

    @property
    def placeof(self):
        """PLACEOF(i) (commons.h): ``tkteams[i] >> 4``, sign and all.

        A place of 8..15 reads negative, as the BYTE shift gives it.
        """
        return self.tkteams >> 4

    @property
    def c_team(self):
        """TEAMOF(i) (commons.h), the same as ``team``."""
        return self.team

    @c_team.setter
    def c_team(self, value):
        self.team = value

    def reg(self, n):
        """``tr_reg[n]`` read as the C's signed BYTE, for n in 0..113.

        opval() (operand.c) reaches registers 0..79 through a system
        operand and 66..113 through a user operand. tr_reg[] is 98 bytes
        and tr_mem (the program) follows it in struct tnkrec, so
        ``tr_reg[98 + k]`` is program byte k.
        """
        if n < VAR_COUNT:
            v = self.vars[n]
        elif n == R_COMMLINK:
            v = self.commlink
        elif n < R_USER:
            v = 0                       # R_UNUSED65
        elif n < R_USER + len(self.user_vars) and n < NREG:
            v = self.user_vars[n - R_USER]
        else:
            k = n - NREG
            v = self.pcode[k] if 0 <= k < len(self.pcode) else 0
        v &= 0xFF
        return v - 256 if v > 127 else v

    def get_var(self, name_or_index):
        """Get a register by name or index (unsigned byte)."""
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
        """Set a register by name or index."""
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
    def wins(self):
        """R_WINS (40): battles won, kept across battles."""
        return self.get_var('WINS')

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
