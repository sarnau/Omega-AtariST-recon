/*
 * DUPMODE.H - what dupmode.c defines for the other modules.
 */
#ifndef DUPMODE_H
#define DUPMODE_H

#include "editor.h"

EXTERN BOOLEAN rdcopy();		/* 0x0d9f6 */
EXTERN BOOLEAN wrcopy();		/* 0x0da22 */
EXTERN VOID catbtn();			/* 0x0da4e */
EXTERN VOID dupmenu();			/* 0x0daa6 */
EXTERN VOID dupsel();			/* 0x0daec */
EXTERN VOID dupmsg();			/* 0x0db5c */
EXTERN VOID dupmode();			/* 0x0dbd0 */
EXTERN VOID dupclr();			/* 0x0dd22 */
EXTERN VOID dupwait();			/* 0x0ddc0 */
EXTERN BYTE *dupexts[];			/* 0x320e6 */
EXTERN WORD dupdest;			/* 0x36a8c */
EXTERN BYTE duppath[80];		/* 0x36a8e */
EXTERN LONG dupnams;			/* 0x36ade -- 9-byte names; dupgo.c indexes it as a LONG */
EXTERN WORD cpylen;			/* 0x36ae2 */
EXTERN WORD dupnsel;			/* 0x36ae4 */
EXTERN BYTE dupmark;			/* 0x36ae6 */
EXTERN WORD dupcat;			/* 0x36ae8 */
EXTERN WORD edscrl;			/* 0x36aea */
EXTERN BYTE edspcl;			/* 0x36aec -- a special command is running */
EXTERN BYTE edrepl[16];			/* 0x36aee */
EXTERN BYTE edshpnt;			/* 0x36afe -- scroll the point into view on entry */
EXTERN WORD pnlncol;			/* 0x36b00 */
EXTERN WORD butrows;			/* 0x36b02 */
EXTERN WORD pnldx;			/* 0x36b04 */
EXTERN WORD pnlx;			/* 0x36b06 */
EXTERN BYTE srchstr[16];		/* 0x36b08 */
EXTERN WORD pnldy;			/* 0x36b18 */
EXTERN WORD pnlbw;			/* 0x36b1a */
EXTERN WORD pnly;			/* 0x36b1c */
EXTERN BYTE edfound;			/* 0x36b1e */
EXTERN WORD pnlnrow;			/* 0x36b20 */
EXTERN WORD edmaxln;			/* 0x36b22 -- edfmt's length limit */
EXTERN struct edbuf *edbufp;		/* 0x36b24 -- the current edit buffer */
EXTERN struct edbuf edbufs[4];		/* 0x36b28 -- the four edit buffers */
EXTERN WORD edline;			/* 0x36ba0 -- the point's line number */
EXTERN BYTE *edcur;			/* 0x36ba2 -- the point */
EXTERN BYTE *edbase;			/* 0x36ba6 -- start of the current text */
EXTERN struct edwin *edwin;		/* 0x36baa -- the current text window */
EXTERN BYTE *edend;			/* 0x36bae -- end of the current text */
EXTERN WORD edsvsiz;			/* 0x36bb2 -- 0x0fe3e's saved capacity */
EXTERN struct edwin edwins[2];		/* 0x36bb4 -- the two text windows */
EXTERN BYTE *edsvtxt;			/* 0x36be0 -- 0x0fe3e's saved text */
EXTERN BYTE edfilt;			/* 0x36be4 -- edfmt's input filter */
EXTERN LONG edbtime;			/* 0x36be6 -- next cursor blink tick */
EXTERN WORD edpane;			/* 0x36bea -- the text window in use, 2 or 3 */
EXTERN WORD dlgres;			/* 0x36bec -- the last dlgrun() result */

#endif
