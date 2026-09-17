/*
 * TNKCUR.H - what tnkcur.c defines for the other modules.
 */
#ifndef TNKCUR_H
#define TNKCUR_H

EXTERN VOID tnkcur();			/* 0x2031a -- cache one tank's 23/22/19/62 */
EXTERN WORD tnkcol;			/* 0x36f36 -- INVGet(t, 22) */
EXTERN WORD tnkhul;			/* 0x36f38 -- register 19, the hull heading */
EXTERN BYTE blink;			/* 0x36f3a -- the flasher's phase */
EXTERN LONG blinktm;			/* 0x36f3c -- next tick the flasher flips */
EXTERN WORD tnkrow;			/* 0x36f40 -- attribute 23 of the cached tank */
EXTERN WORD tnkdir;			/* 0x36f42 -- register 62, the turret facing */

#endif
