/*
 * MOUHIDE.H - what mouhide.c defines for the other modules.
 */
#ifndef MOUHIDE_H
#define MOUHIDE_H

EXTERN VOID mouexit();			/* 0x2b7ac */
EXTERN VOID mouhide();			/* 0x2b7e4 -- lift the cursor off this rectangle */

/*
 * mouhide() and moudraw() pair.  When the cursor overlaps the rectangle it
 * is lifted and moudraw() puts it back; when it does not, the cursor stays
 * where it is and gmhide holds the VBL's restore-and-redraw off (mouvbl)
 * until moudraw() pays that count back.
 *
 * moufreeze() is the second case asked for on purpose: an empty rectangle,
 * so the cursor is never lifted and only the VBL is stopped.  scrcopy() and
 * scrflip() move whole screens and carry the cursor's saved image across
 * themselves (mousave, mourimg), so the one thing they cannot allow is the
 * VBL drawing the cursor into a buffer while it moves.
 */
#define moufreeze()	mouhide(-1, -1, -1, -1)

#endif
