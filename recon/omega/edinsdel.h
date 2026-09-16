/*
 * EDINSDEL.H - what edinsdel.c defines for the other modules.
 */
#ifndef EDINSDEL_H
#define EDINSDEL_H

EXTERN BOOLEAN wrtsrc();		/* 0x100a8 */
EXTERN BOOLEAN EdInsChr();		/* 0x101a4 -- insert one character */
EXTERN BOOLEAN EdInsStr();		/* 0x1025e -- insert at the selection */
EXTERN VOID edins();			/* 0x10336 -- insert a line in sorted order */
EXTERN BOOLEAN delchr();		/* 0x103bc */
EXTERN BOOLEAN eddelc();		/* 0x1043a */
EXTERN VOID delrgn();			/* 0x104fe */
EXTERN BOOLEAN copyrgn();		/* 0x1067e */
EXTERN WORD edrow();			/* 0x10808 */
EXTERN WORD edlines();			/* 0x10816 -- lines in the current buffer */
EXTERN WORD edempty();			/* 0x1082c */
#ifndef EDCHAR_WORD		/* dupgo.c, dupmode.c, edmarks.c, fspane.c, tnkpane.c: edchar() as WORD */
EXTERN BYTE edchar();			/* 0x10842 */
#endif

#endif
