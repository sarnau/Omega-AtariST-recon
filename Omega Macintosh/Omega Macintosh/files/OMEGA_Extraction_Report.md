# Superseded — stale copy of the extraction report

This file was a byte-identical duplicate of
[`../OMEGA_Extraction_Report.md`](../OMEGA_Extraction_Report.md), written at
the same time from the same Ghidra-era notes. Both copies carried the same
errors, so keeping a second, unmaintained one only invites reading the wrong
version.

**The audited and corrected report is `../OMEGA_Extraction_Report.md`.** Its
content is not repeated here; nothing that was in this file has been lost,
because every paragraph of it also stood in the sibling, which was revised
rather than replaced.

The substantive corrections that copy received, in case a search lands here:

* `.CTL` files are not "control definitions". Both `.CTL` and `.TLB` carry the
  Finder type `TLBR` and the `TLBR` tile-library header; the `.CTL` set is a
  near-copy of the Atari ST `.TLB` set and the `.TLB` set is newer Macintosh
  art.
* The `.TNK` and `.DSN` header tables had the drive-system and fuel-cell bytes
  swapped, misread the file-length word as "bytecode flags", and described the
  zero padding as user-variable storage. Corrected versions, with evidence,
  are in [`../OMEGA_Bytecode_Reference.md`](../OMEGA_Bytecode_Reference.md).
* `BUTTONS.DAT` is the editor's statement table, not button graphics.
* "628 functions across 10 code segments" is 628 jump-table entries, which
  counts only inter-segment entry points.
* CODE 0 is 5,040 bytes, not 5,038.
* The data-file inventory omitted the three battlefields and `EXPLODE.IBM`, and
  did not record which files are byte-identical to the Atari ST release. Most
  of them are.

The extraction artefacts this directory exists for — `omega_extract_all/`,
`CODE_MAP.txt`, `omega_src/` — are unaffected and stay where they are. Note
that `omega_src/file_formats.c` repeats the same swapped `.TNK` and `.DSN`
fields and has not been corrected; `../reconstruction/RECONSTRUCTION_STATUS.md`
records it as an unvalidated draft.
