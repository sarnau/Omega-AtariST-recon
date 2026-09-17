/*
 * FILEACT.H - what fileact.c defines for the other modules.
 */
#ifndef FILEACT_H
#define FILEACT_H

/*
 * The disk a file lives on (fileproc, TLoad, grpload): fileproc names it
 * when it asks for the disk to be put in.
 */
#define DISK_SYSTEM	0
#define DISK_OPS	1	/* the Operations disk */
#define DISK_USER	2	/* the player's User ID disk */

/*
 * fileact()'s modes.
 */
#define FA_READ		0	/* open to read */
#define FA_RECREATE	1	/* open, then create it afresh */
#define FA_UPDATE	2	/* open to read and write */
#define FA_DELETE	3
#define FA_CREATE	4

EXTERN BOOLEAN fileact();		/* 0x2caec -- open, run, close, report */
EXTERN VOID fileproc();			/* 0x2cc86 -- the file walker */

#endif
