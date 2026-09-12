/*
 * WRTSTAT.C - the battle-status write step at 0x1c944 and the mouschk
 * alias at 0x1c96c.  74 bytes, two link a6,#0 frames, no tail gap.
 *
 * wrtstat() 0x1c944 is the write half of rdstat() 0x1fffc, which
 * rdstat.c already names here in prose: one Fwrite (0x2f7e8) of the
 * 48-byte simulation-status record simstat at 0x392aa, true only on a
 * full-length write.  Its one caller is 0x06804, inside the saved-game
 * writer at 0x067b4, which writes simcpu (272 bytes at 0x38f90) and
 * fldmap (4096 bytes at 0x39f0e) inline and then calls here for the
 * third record -- the exact mirror of rdbatl's read order.
 *
 * getmous() 0x1c96c is a named alias of mouschk (0x2b962), the same
 * kind of forwarder clrtnks.c documents: link a6,#0, push the three
 * arguments through unchanged, jsr, unlk, rts.  It is the first of a
 * run of seven consecutive thin forwarders -- 0x1c96c, 0x1c98e, 0x1c9a6,
 * 0x1c9be, 0x1c9cc, 0x1c9da and 0x1c9e8, to 0x2b962, 0x2ba7e, 0x2bb2e,
 * 0x2bb5e (mouse), 0x2bc8c (kbd_stat), 0x2bcb0 (keyget) and 0x2c512.
 * Two call sites, both passing the mask 7 that mnurun.c passes straight
 * to mouschk: 0xd5d4 inside dlgrun (0xd530), which stores the result in
 * a local, and 0x1577c inside abtwait (0x1575a), which spins on it.
 * abtwait reaches keyget and kbd_stat through the aliases 0x1c9da and
 * 0x1c9cc too, never directly, so the run is a deliberate shim layer.
 *
 * NOT DISTINGUISHABLE FROM THE OBJECT: writing getmous as VOID with a
 * bare "mouschk(mask, yp, xp);" statement assembles to the same 34
 * bytes (verified, 0 mismatches).  WORD with an explicit return is
 * chosen because both call sites use the value.
 *
 * PINNING IS NOT NEEDED.  The masked skeleton of the whole 74-byte
 * object occurs exactly once in the text, at 0x1c944.  (wrtstat's own
 * 40-byte skeleton alone matches 0x1c944 and 0x1fffc -- rdstat, as
 * rdstat.c predicts -- but the pair is unique.)  With _Fwrite, _mouschk
 * and _simstat resolved into the three relocated longs, all 74 bytes
 * compare equal with nothing masked.
 *
 * Flags: the baseline, unchanged.  Only -v (the seq/and #1 form of the
 * == in wrtstat's return) and -k (the lea 10(sp),sp stack pop in
 * getmous) are load-bearing; dropping any other CGFLAG, any ASFLAG, or
 * the whole of OPTFLAGS still gives 74 bytes and 0 mismatches.
 */
#include "portab.h"

EXTERN WORD Fwrite();			/* 0x2f7e8 -- GEMDOS 0x40 */

EXTERN BYTE simstat[];			/* 0x392aa -- the 48-byte status record */

BOOLEAN wrtstat(fh)
WORD fh;
{
	return (Fwrite(fh, simstat, 48) == 48);
}

