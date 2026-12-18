#!/usr/bin/env python3
"""Which release's files the readers read.

Every reader in this directory defaults to the Atari ST tree, which is the
one the C reconstruction in recon/omega was built against.  The Amiga and
Macintosh releases carry most of the same files -- 68 of the Amiga's 110 are
byte-identical to the ST's -- so the readers can be pointed at them:

    python3 Tile_reader.py --platform amiga
    python3 Map_reader.py --platform mac
    python3 BTX_Text_reader.py --root "/path/to/a/tree/of/your/own"

The trees are laid out differently.  The ST keeps its data files in one
directory with USER/ and RESOURCE/ beneath it; the Amiga the same, with the
subdirectories in lower case; the Macintosh splits them, with the data in
OMEGA_DATA and the user files in a sibling OMEGA_USER.  data_root() is where
the game's own files live, and search_roots() adds the directories a reader
should walk for user files.
"""

import os
import sys

_HERE = os.path.dirname(os.path.abspath(__file__))
_IMAGES = os.path.join(_HERE, '..', 'Disk Images')

# name: (the disk image's directory, the data files, extra trees to walk)
PLATFORMS = {
	'st': ('Omega (Atari ST)',
	       'Omega - Omega',
	       ()),
	'amiga': ('Omega (Amiga)',
	          os.path.join('Omega - OMEGA', 'OMEGA'),
	          ()),
	'mac': ('Omega (Macintosh)',
	        os.path.join('Omega Macintosh', 'Omega', 'OMEGA_DATA'),
	        (os.path.join('Omega Macintosh', 'Omega', 'OMEGA_USER'),
	         os.path.join('Omega Macintosh', 'Omega', 'Resource'))),
}
DEFAULT = 'st'

_ALIASES = {
	'atari': 'st', 'atarist': 'st', 'ataríst': 'st', 'tos': 'st',
	'macintosh': 'mac', 'macos': 'mac',
}


def _usage(bad=None):
	if bad:
		sys.stderr.write('%s: %s\n' % (os.path.basename(sys.argv[0]), bad))
	sys.stderr.write('usage: %s [--platform st|amiga|mac] [--root PATH]\n'
	                 % os.path.basename(sys.argv[0]))
	sys.exit(2)


def _choice(argv=None):
	"""(platform or None, root or None) from the command line."""
	argv = list(sys.argv[1:] if argv is None else argv)
	platform = root = None
	while argv:
		arg = argv.pop(0)
		if arg in ('-p', '--platform'):
			if not argv:
				_usage('--platform needs a name')
			platform = argv.pop(0)
		elif arg.startswith('--platform='):
			platform = arg.split('=', 1)[1]
		elif arg == '--root':
			if not argv:
				_usage('--root needs a path')
			root = argv.pop(0)
		elif arg.startswith('--root='):
			root = arg.split('=', 1)[1]
		elif arg in ('-h', '--help'):
			_usage()
		else:
			_usage('unknown argument %r' % arg)
	if platform is not None and root is not None:
		_usage('give --platform or --root, not both')
	return platform, root


def platform(argv=None):
	"""The chosen platform's name, or None when --root named a tree."""
	name, root = _choice(argv)
	if root is not None:
		return None
	name = (name or DEFAULT).lower()
	name = _ALIASES.get(name, name)
	if name not in PLATFORMS:
		_usage('unknown platform %r; known: %s'
		       % (name, ', '.join(sorted(PLATFORMS))))
	return name


def data_root(argv=None):
	"""The directory holding the game's own data files."""
	name, root = _choice(argv)
	if root is not None:
		path = os.path.abspath(root)
	else:
		image, data, _ = PLATFORMS[platform(argv)]
		path = os.path.abspath(os.path.join(_IMAGES, image, data))
	if not os.path.isdir(path):
		_usage('no such directory: %s' % path)
	return path


def search_roots(argv=None):
	"""Every directory a reader should walk: the data root first."""
	roots = [data_root(argv)]
	name = platform(argv)
	if name:
		image, _, extra = PLATFORMS[name]
		for more in extra:
			path = os.path.abspath(os.path.join(_IMAGES, image, more))
			if os.path.isdir(path):
				roots.append(path)
	return roots
