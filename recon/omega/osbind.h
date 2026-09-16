/*
 * OSBIND.H - the GEMDOS file calls OMEGA.PRG links.
 *
 * Real functions in gemdos.c and fileio.c that wrap trap #1, not the
 * Developer's Kit's trap macros.  Fopen and Fcreate upper-case the name
 * first; Fread and Fwrite take a WORD count.
 */

EXTERN VOID Pterm();			/* 0x2f72c -- gemdos.c */
EXTERN WORD Fopen();			/* 0x2f744 -- gemdos.c */
EXTERN WORD Fcreate();			/* 0x2f786 -- gemdos.c */
EXTERN WORD Fread();			/* 0x2f7c6 -- gemdos.c */
EXTERN WORD Fwrite();			/* 0x2f7e8 -- gemdos.c */
EXTERN WORD Fclose();			/* 0x2f80a -- gemdos.c */
EXTERN WORD Fdelete();			/* 0x2f822 -- gemdos.c */
EXTERN WORD Frename();			/* 0x2f860 -- gemdos.c */
EXTERN LONG Fseek();			/* 0x2f8ca -- gemdos.c */
EXTERN LONG Fsize();			/* 0x2faee -- fileio.c */
