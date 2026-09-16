/*
 * PATH.H - what path.c defines for the other modules.
 */
#ifndef PATH_H
#define PATH_H

EXTERN VOID getdir();			/* 0x2eee0 -- the directory part of a path */
EXTERN VOID getname();			/* 0x2ef2e -- base name of a path */
EXTERN VOID getext();			/* 0x2ef64 */
EXTERN VOID getfilename();		/* 0x2efa6 */
EXTERN VOID makepath();			/* 0x2efc8 */
EXTERN VOID forcedir();			/* 0x2f026 */
EXTERN BYTE *basename();		/* 0x2f08a */
EXTERN WORD haspath();			/* 0x2f0ea */
EXTERN VOID pathinit();			/* 0x2f14e */
EXTERN VOID pathdone();			/* 0x2f156 */

#endif
