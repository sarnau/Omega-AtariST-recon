/*
 * STDIO.H - the formatted output functions OMEGA.PRG links.
 *
 * Origin's own (parse.c, over doprint.c's doprnt), not the Developer's
 * Kit's: the kit's STDIO.H also turns min, max and abs into macros, which
 * this program calls as functions (stdlib.h).
 */
#ifndef STDIO_H
#define STDIO_H

EXTERN VOID sprintf();			/* 0x300e4 -- parse.c */
EXTERN VOID printf();			/* 0x300a4 -- parse.c */
EXTERN VOID putchar();			/* 0x307f8 -- cmd2.c: the console output hook */

#endif
