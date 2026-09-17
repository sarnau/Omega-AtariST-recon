"""The game's random number generator, ported from rand.c.

The original keeps one 32-bit ``LONG rseed`` (commons.c, 0x390c2),
seeded once at program start from XBIOS ``Random()`` (rand.c
``rndinit``) and never reseeded per battle. Every random decision in a
battle goes through ``rand(n)``:

    WORD rand(n)
    {
        LONG lim;

        if (n <= 1)
            return 0;
        lim = 0x3fffffffL + n;
        lim = lim / n;
        rseed = rseed * 27941 + 1;
        return (rseed & 0x3fffffffL) / lim;
    }

The seed is NOT advanced when ``n <= 1``. The battle call sites are
usefuel.c:96 (tnkhurt), repair.c:109, tnkmove.c:164,175,
fldrnd.c:55-56, fireops.c:350,358 and grpkill.c:91.

Callers use ``rng.rand(n)`` (module attribute lookup) so tests can
monkeypatch ``omega_sim.sim.rng.rand``; ``rng.seed(x)`` makes a run
reproducible.
"""

import random as _pyrandom

_MASK32 = 0xFFFFFFFF
_MASK30 = 0x3FFFFFFF

# rseed, kept as the unsigned 32-bit bit pattern of the C LONG. Only the
# low 30 bits are ever read, so the sign of the C value never matters.
_rseed = 0


def seed(value=None):
    """Set ``rseed`` (rand.c rndinit).

    ``None`` stands in for XBIOS ``Random()``, a 24-bit random number.
    """
    global _rseed
    if value is None:
        value = _pyrandom.SystemRandom().getrandbits(24)
    _rseed = value & _MASK32


def get_seed():
    """Return the current ``rseed`` as an unsigned 32-bit value."""
    return _rseed


def rand(n):
    """0..n-1, or 0 without touching the seed when ``n <= 1`` (rand.c)."""
    global _rseed
    # n is a C WORD: callers may pass a sign-extended register value.
    n = ((n + 0x8000) & 0xFFFF) - 0x8000
    if n <= 1:
        return 0
    lim = (_MASK30 + n) // n
    _rseed = (_rseed * 27941 + 1) & _MASK32
    return (_rseed & _MASK30) // lim


seed()
