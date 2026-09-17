"""CCL source language compiler (tokenizer, parser, tank and symbol writer).

A port of the compiler inside OMEGA.PRG (``recon/omega``: ptokinp.c,
pfindtok.c, ptokniz.c, pline.c, pstep.c, pargs.c, ptokstr.c, plabref.c,
plabfix.c, prserr.c, authscr.c, wrtsym.c). It walks SYNTAX.DAT exactly as
the game does and reproduces the game's own ``.TNK`` files byte for byte.

Module layout
-------------

* ``keywords.py``    -- the 171 words (txtres.c cmdtab), the 104 command
                        words (gcmdlst), the 59 system registers (varword),
                        token classes, syntax bytes, limits, error texts.
* ``tokenizer.py``   -- source text -> ``LabelLine`` / ``StatementLine``
                        (the game's line reader and token classifier).
* ``symbols.py``     -- label pre-pass and the symbol table the compiler fills.
* ``compiler.py``    -- the parser: p-code, label chains, INCLUDE, limits,
                        and the ``.SYM`` file.
* ``tank_writer.py`` -- the tank file: header, 4-byte pad, checksum, and the
                        chassis checks (crdchk).
* ``formatter.py``   -- a tank's program as compilable CCL (shwcode.c text).
* ``sourcemap.py``   -- the ``.MAP`` sidecar for the debugger.
"""
