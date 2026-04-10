"""GameData — loads all game files from the original disk."""

import os
from omega_sim.data.file_readers import (
    TLBReader, load_tank, load_battlefield, load_scantbl, load_font,
    load_btx, load_newsyn, load_sim, save_sim,
)


class GameData:
    """Loads and caches all game data files from the original OMEGA disk.

    Parameters
    ----------
    disk_path:
        Directory containing the OMEGA game files.
    load_assets:
        When True (default) load TLB tile libraries and OMEGA.FON glyphs.
        These require Pillow (PIL). Set to False for headless tools that
        only need .DAT/.BTX/.TN/.FL data — for example the p-code
        disassembler.
    """

    def __init__(self, disk_path, load_assets=True):
        self.disk_path = disk_path
        self.tiles = {}        # {filename: [OmegaTile, ...]}
        self.font = None       # {ascii_code: PIL.Image}
        self.scantbl = None    # (offsets, scan_data)
        self.newsyn = None     # [bytes, ...] per opcode
        self.messages = []     # BTX strings
        self.errors = []       # BTX error strings

        self._load_all(load_assets=load_assets)

    def _find_file(self, name):
        """Find a file in the disk path, case-insensitive."""
        for f in os.listdir(self.disk_path):
            if f.upper() == name.upper():
                return os.path.join(self.disk_path, f)
        return None

    def _find_file_with_user_fallback(self, name):
        """Like ``_find_file`` but also searches the USER/ subdirectory.

        The original game stored player-authored content (custom tanks,
        battlefields, .SIM line-ups) under USER/ on the player's ID disk.
        Several pre-built scenarios reference USER/ files (for example
        ORIENTAT.SIM ships VIPER tanks that live in disk/USER/VIPER.TNK).
        """
        path = self._find_file(name)
        if path is not None:
            return path
        user_dir = os.path.join(self.disk_path, 'USER')
        if os.path.isdir(user_dir):
            for f in os.listdir(user_dir):
                if f.upper() == name.upper():
                    return os.path.join(user_dir, f)
        return None

    def _install_palette(self, tlb_reader):
        """Install ALWAYS.TLB entry 0 as the shared 16-color palette.

        Every TLB tile decode shares one ``color_table`` on the reader.
        ALWAYS.TLB entry 0 is a special version-10 palette record that
        parses without colors set up (it IS the colors), so we load it
        once before touching any other entry.
        """
        always_path = self._find_file('ALWAYS.TLB')
        if always_path is None:
            return
        palette = tlb_reader.load(always_path, 0)
        if isinstance(palette, list) and palette and isinstance(palette[0], tuple):
            tlb_reader.setup_colors(palette)

    def _load_all(self, load_assets=True):
        """Load all shared game data at startup."""
        if load_assets:
            tlb_reader = TLBReader()
            self._install_palette(tlb_reader)
            for tlb_name in ['ALWAYS.TLB', 'TERRAIN.TLB', 'TANKS.TLB', 'COMBAT.TLB']:
                path = self._find_file(tlb_name)
                if not path:
                    continue
                try:
                    self.tiles[tlb_name] = tlb_reader.load(path)
                    print(f'  Loaded {tlb_name}: {len(self.tiles[tlb_name])} tiles')
                except Exception as e:
                    print(f'  Warning: Failed to load {tlb_name}: {e}')

            # Load font
            path = self._find_file('OMEGA.FON')
            if path:
                self.font = load_font(path)
                print(f'  Loaded OMEGA.FON: {len(self.font)} glyphs')

        # Load scanner table
        path = self._find_file('SCANTBL.DAT')
        if path:
            self.scantbl = load_scantbl(path)
            print(f'  Loaded SCANTBL.DAT')

        # Load opcode descriptions
        path = self._find_file('NEW_SYN.DAT')
        if path:
            self.newsyn = load_newsyn(path)
            print(f'  Loaded NEW_SYN.DAT: {len(self.newsyn)} opcodes')

        # Load text messages
        for btx_name, attr in [('MESSAGES.BTX', 'messages'), ('ERRORS.BTX', 'errors')]:
            path = self._find_file(btx_name)
            if path:
                setattr(self, attr, load_btx(path))
                print(f'  Loaded {btx_name}: {len(getattr(self, attr))} strings')

    def load_tank(self, name):
        """Load a .TN/.TNK tank file by name (without extension).

        Falls back to USER/ where player-authored tanks are stored.
        """
        for ext in ['.TN', '.TNK']:
            path = self._find_file_with_user_fallback(name + ext)
            if path:
                return load_tank(path)
        raise FileNotFoundError(f'Tank file not found: {name}')

    def load_battlefield(self, name):
        """Load a .FL/.FLD battlefield file by name (without extension).

        Falls back to USER/ where player-authored battlefields live.
        """
        for ext in ['.FL', '.FLD']:
            path = self._find_file_with_user_fallback(name + ext)
            if path:
                return load_battlefield(path)
        raise FileNotFoundError(f'Battlefield file not found: {name}')

    def load_sim(self, name):
        """Load a .SIM simulation configuration file by name."""
        path = self._find_file_with_user_fallback(name + '.SIM')
        if path is None:
            raise FileNotFoundError(f'.SIM file not found: {name}')
        return load_sim(path)

    def save_sim(self, name, sim):
        """Save a .SIM configuration file back to disk.

        Writes to the USER/ subdirectory (creating it if needed).
        Used after running a .SIM series to persist updated rankings.
        """
        user_dir = os.path.join(self.disk_path, 'USER')
        os.makedirs(user_dir, exist_ok=True)
        path = os.path.join(user_dir, name.upper() + '.SIM')
        save_sim(path, sim)
