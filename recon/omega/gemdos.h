/*
 * GEMDOS.H - what gemdos.c defines for the other modules.
 */
#ifndef GEMDOS_H
#define GEMDOS_H

EXTERN WORD Fseek128();			/* 0x2f8ea */
EXTERN BYTE *get_BSS_top();		/* 0x2f926 */
EXTERN BYTE *stackprobe();		/* 0x2f934 */

#endif
