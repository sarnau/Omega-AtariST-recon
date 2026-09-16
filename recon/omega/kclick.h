/*
 * KCLICK.H - what kclick.c defines for the other modules.
 */
#ifndef KCLICK_H
#define KCLICK_H

EXTERN VOID setkclk();			/* 0x2ad84 */
EXTERN VOID set_keyclick();		/* 0x2ada2 */
EXTERN VOID snd_set_register();		/* 0x2ade4 */
EXTERN VOID snd_silence();		/* 0x2ae3e */
EXTERN WORD mshand[258];		/* 0x3532a */
EXTERN WORD notefrq[12];		/* 0x3552e */
EXTERN WORD msarrow[258];		/* 0x35546 */
EXTERN BYTE gmouok;			/* 0x3574a -- the mouse handler is installed */
EXTERN BYTE vblidle;			/* 0x3574c -- the VBL is inside the idle timer */
EXTERN BYTE gCopyProtCheckDone;		/* 0x3574e */
EXTERN WORD gmsavey;			/* 0x37012 -- screen y the cursor was drawn at */
EXTERN BYTE gmrdown;			/* 0x37014 */
EXTERN WORD gmhide;			/* 0x37016 -- draws to swallow before showing again */
EXTERN BYTE gmclick;			/* 0x37018 */
EXTERN BYTE gmrdbl;			/* 0x3701a */
EXTERN BYTE gmbutn;			/* 0x3701c */
EXTERN BYTE gmldown;			/* 0x3701e */
EXTERN LONG mvfunc;			/* 0x37020 -- handler svblvec() installs */
EXTERN BYTE gmldbl;			/* 0x37024 */
EXTERN BYTE kclkflg;			/* 0x37026 */
EXTERN WORD gmousey;			/* 0x37028 */
EXTERN WORD mvslot;			/* 0x3702a -- VBL slot setvbl() asked for */
EXTERN BYTE gmimage[256];		/* 0x3702c -- the words under the cursor */
EXTERN BYTE gmright;			/* 0x3712c */
EXTERN WORD mvsaved;			/* 0x3712e -- the VBL slot the handler went into */
EXTERN WORD gmsvcnt;			/* 0x37130 -- rows saved in gmimage */
EXTERN WORD svbot;			/* 0x37132 */
EXTERN BYTE gmouse[516];		/* 0x37134 -- the installed cursor */
EXTERN BYTE gmleft;			/* 0x37338 */
EXTERN WORD gmdrawn;			/* 0x3733a -- cursor-on-screen nesting count */
EXTERN WORD svrgt;			/* 0x3733c */
EXTERN WORD gmldx;			/* 0x3733e */
EXTERN WORD gmldy;			/* 0x37340 */
EXTERN WORD gmrdx;			/* 0x37342 */
EXTERN WORD gmrdy;			/* 0x37344 */
EXTERN WORD svlft;			/* 0x37346 */
EXTERN WORD gmlrx;			/* 0x37348 */
EXTERN WORD gmlry;			/* 0x3734a */
EXTERN LONG *kbdvbas;			/* 0x3734c -- Kbdvbase(), whose [4] is kb_mousevec */
EXTERN WORD gmrrx;			/* 0x37350 */
EXTERN WORD gmrry;			/* 0x37352 */
EXTERN WORD gmlpx;			/* 0x37354 */
EXTERN WORD gmlpy;			/* 0x37356 */
EXTERN WORD gmsavex;			/* 0x37358 -- screen x the cursor was drawn at */
EXTERN WORD svtop;			/* 0x3735a */
EXTERN LONG oldmvec;			/* 0x3735c -- the kb_mousevec we replaced */
EXTERN WORD gmrpx;			/* 0x37360 */
EXTERN LONG ghz200;			/* 0x37362 -- the tick count startup latched */
EXTERN WORD gmrpy;			/* 0x37366 */
EXTERN UWORD gmsvofs;			/* 0x37368 -- word offset of the saved block */
EXTERN WORD gmousex;			/* 0x3736a */

#endif
