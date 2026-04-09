"""CCL source language compiler (scanner, parser, linker, .TN writer).

The original Origin Systems OMEGA game shipped with a CCL-to-p-code
compiler inside OMEGA.PRG. We reproduce it in Python so users can
author cybertanks in a text editor and compile them into the same
.TN file format the game engine already loads. The reproduction is
SYNTAX.DAT-driven: we don't reinvent the grammar, we replay the
exact parse table the original compiler used.

Module layout
-------------

* ``keywords.py``   — 171-entry CCL keyword table shared across every
                      CCL tooling module (tokenizer, compiler,
                      disassembler). Single source of truth.
* ``tokenizer.py``  — source text → list of typed lines
                      (``LabelLine`` / ``StatementLine``) with
                      per-token source locations for error messages.
* ``symbols.py``    — *(planned)* pass-1 label + user-variable
                      collector.
* ``compiler.py``   — *(planned)* SYNTAX.DAT-driven state-machine
                      emitter, two-pass linker.
* ``tank_writer.py`` — *(planned)* .TN file emission (header +
                      p-code + checksum).
"""
