/*
 * FILESEL.H - what filesel.c defines for the other modules.
 */
#ifndef FILESEL_H
#define FILESEL_H

EXTERN BOOLEAN filesel();		/* 0x15132 */
EXTERN BOOLEAN selopen();		/* 0x15428 -- the Open file selector */
EXTERN VOID delfile();			/* 0x1544a -- pick a file of this type, Fdelete it */
EXTERN BOOLEAN selsave();		/* 0x154ae -- the Save file selector */

#endif
