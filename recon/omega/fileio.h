/*
 * FILEIO.H - what fileio.c defines for the other modules.
 */
#ifndef FILEIO_H
#define FILEIO_H

EXTERN WORD fopensearch();		/* 0x2f98e */
EXTERN VOID addext();			/* 0x2fb44 */
EXTERN VOID appendsep();		/* 0x2fbcc */
EXTERN BYTE fs_sep;			/* 0x36386 -- the separator this TOS answers with */

#endif
