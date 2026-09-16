/*
 * TXTRES.H - what txtres.c defines for the other modules.
 */
#ifndef TXTRES_H
#define TXTRES_H

EXTERN BOOLEAN txt_header();		/* 0x2de0c */
EXTERN BOOLEAN txt_resource();		/* 0x2de9c */
EXTERN BYTE *cmdtab[];			/* 0x35a3c -- the NTOKEN words, then 0L */
EXTERN BYTE gcmdlst[];			/* 0x35cec -- the NCMDWORD non-variable words */
EXTERN BYTE varword[];			/* 0x35d54 -- system register -> cmdtab index */

#endif
