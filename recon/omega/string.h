/*
 * STRING.H - the string and memory functions OMEGA.PRG links.
 *
 * Origin's own library (string.c, strsearch.c, stricmp.c, tolower.c, mem.c),
 * not the Developer's Kit's: several of these differ from the C standard.
 * memset takes (p, n, c), memchr returns an index rather than a pointer,
 * strcpy/strcat return nothing, and stricmp is an equality test, not a
 * three-way compare.  The kit's STRING.H would declare them
 * differently, so this header takes its place.
 */
#ifndef STRING_H
#define STRING_H

EXTERN VOID strcpy();			/* 0x2fd3e -- string.c */
EXTERN VOID strcat();			/* 0x2fcc8 -- string.c */
EXTERN WORD strlen();			/* 0x2fd64 -- string.c */
EXTERN WORD strcmp();			/* 0x2fcea -- string.c */
EXTERN BOOLEAN stricmp();		/* 0x2f526 -- stricmp.c: TRUE when equal, case-blind */
EXTERN BYTE *strchr();			/* 0x2fd8a -- strsearch.c */
EXTERN VOID strlower();			/* 0x2f4ba -- tolower.c: in place */
EXTERN VOID strupper();			/* 0x2f4f0 -- tolower.c: in place */

EXTERN VOID memset();			/* 0x308d4 -- mem.c: memset(p, n, c) */
EXTERN WORD memchr();			/* 0x308fe -- mem.c: memchr(p, n, c), an index */
EXTERN VOID memmove_src2dest();		/* 0x30894 -- mem.c: (src, dest, n) */

#endif
