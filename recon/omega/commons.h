/*
 * COMMONS.H - what commons.c defines for the other modules.
 *
 * Two of the commons carry a second name, which C cannot define: simcpu is
 * the 272-byte simulation image that starts at numtank, and simstat the
 * 48-byte status record that starts at stalltm.  And simkey and simflip, one
 * byte each at 0x392b8, are the two bytes of simkeyfl, since commons.c rounds
 * a lone BYTE to a word.  All four are macros below.
 */
#ifndef COMMONS_H
#define COMMONS_H

#include "dialog.h"
#include "sound.h"
#include "tile.h"
#include "tnkrec.h"

EXTERN BYTE simname[];			/* 0x38eb2 -- the name the selector filled in */
EXTERN BYTE lastval[];			/* 0x38f04 -- the value last drawn per item */
EXTERN WORD omapx;			/* 0x38f16 -- write-only shadow of mapx */
EXTERN BYTE simrun;			/* 0x38f18 -- advance the battle one pass */
EXTERN WORD mapx;			/* 0x38f1a -- viewport column, 0-based */
EXTERN BYTE simstep;			/* 0x38f1c -- single-step mode is on */
EXTERN WORD clipbot;			/* 0x38f1e */
EXTERN SNDSLOT sndslot[];		/* 0x38f20 */
EXTERN BYTE cybname[];			/* 0x38f66 -- the prototype design's name */
EXTERN BYTE cybpart[];			/* 0x38f6f -- the design's five choices */
EXTERN BYTE cybspcl[];			/* 0x38f74 -- its nine special-item flags */
EXTERN BYTE cybpass[];			/* 0x38f7d */
EXTERN WORD cliplft;			/* 0x38f86 */
EXTERN BYTE butthen;			/* 0x38f88 -- a THEN operand is waiting */
EXTERN BYTE ismono;			/* 0x38f8a -- high-resolution monochrome screen */
EXTERN BYTE edcmd;			/* 0x38f8c -- the edit command code */
EXTERN WORD prtkind;			/* 0x38f8e -- which report is being printed */
EXTERN BYTE numtank;			/* 0x38f90 -- entries in tkteams -- simcpu[0] */
EXTERN BYTE numbatl;			/* 0x38f92 -- battles fought so far */
EXTERN BYTE tanknam[][9];		/* 0x38f94 -- the roster; [0] is the primary */
EXTERN BYTE othname[][9];		/* 0x38f9d -- the O.S.I. tanks this screen lists */
EXTERN BYTE tkteams[];			/* 0x3901b -- team and place, a nibble each */
EXTERN BYTE fldname[];			/* 0x3902a -- "SMALL"/"HOUSTON"/"AUSTIN" */
EXTERN BYTE strty[];			/* 0x39033 -- the two teams' start rows */
EXTERN BYTE strtx[];			/* 0x39035 -- the teams' start columns */
EXTERN BYTE tkranks[][7];		/* 0x39037 -- times finished in each place */
EXTERN LONG idleptr;			/* 0x390a0 */
EXTERN BYTE *symtab;			/* 0x390a4 -- the tested tank's symbol table */
EXTERN BYTE *butdata;			/* 0x390aa -- the BUTTONS.DAT image */
EXTERN BYTE *pcend;			/* 0x390ae */
EXTERN LONG mempool;			/* 0x390b2 -- the 15376-byte Malloc pool */
EXTERN BYTE butbrch;			/* 0x390b8 -- the panel is in branch mode */
EXTERN BYTE edchg;			/* 0x390ba -- the program text is modified */
EXTERN WORD nxtscr;			/* 0x390bc -- why the loop ended */
EXTERN LONG rseed;			/* 0x390c2 */
EXTERN WORD curlist;			/* 0x390c6 -- the list shown; 0 = pool */
EXTERN WORD cursel;			/* 0x390c8 -- the highlighted line in it */
EXTERN BYTE *scantbl;			/* 0x390ca -- scantbl.dat, read into the pool */
EXTERN UWORD linewds;			/* 0x390ce -- words per scan line */
EXTERN BYTE hdmode;			/* 0x390d0 -- hard-drive mode: no ID disk to insert */
EXTERN WORD mapy;			/* 0x390d4 -- viewport row, 0-based */
EXTERN struct dlgitem *dlgbase;		/* 0x390d6 -- the dialog item array */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */
EXTERN WORD nbattle;			/* 0x390dc */
EXTERN WORD savpage;			/* 0x390e0 */
EXTERN BYTE currow;			/* 0x390e2 -- viewport centre row */
EXTERN TLBHDR tlbhdr[];			/* 0x390e4 */
EXTERN WORD batlcur;			/* 0x39134 -- the battle now under way */
EXTERN BYTE clickon;			/* 0x39136 */
EXTERN UBYTE *synbuf;			/* 0x39138 -- COINED */
EXTERN WORD *synidx;			/* 0x3913c -- COINED */
EXTERN WORD batltot;			/* 0x39140 -- battles in the run */
EXTERN BYTE curcol;			/* 0x39142 -- viewport centre column */
EXTERN WORD cliptop;			/* 0x39144 */
EXTERN BYTE *nsyndat;			/* 0x39146 -- the NEW_SYN.DAT image */
EXTERN WORD varofs[];			/* 0x3914a -- one offset per variable */
EXTERN WORD varend[];			/* 0x3914c */
EXTERN WORD planecnt;			/* 0x3922a */
EXTERN UWORD nplanes;			/* 0x3922c -- words between plane-mates */
EXTERN struct tnkrec *tnkptr[];		/* 0x39230 -- where the next tank's code goes */
EXTERN struct tnkrec *tnkend[];		/* 0x39234 -- and the byte past it */
EXTERN LONG scrdraw;			/* 0x39270 -- the page being drawn into */
EXTERN BYTE numvar;			/* 0x39276 -- variables in the table */
EXTERN WORD optword;			/* 0x39278 -- the simulation option bits */
EXTERN WORD simmode;			/* 0x3927a -- which screen owns the machine */
EXTERN WORD butwid;			/* 0x3927c -- widest label, in characters */
EXTERN WORD syntype;			/* 0x3927e -- the menu record's type byte */
EXTERN WORD synarg;			/* 0x39280 -- and its argument byte */
EXTERN BYTE titlbuf[];			/* 0x39282 -- the title the editor draws */
EXTERN BYTE *synptr;			/* 0x392a2 -- current run of syntax bytes */
EXTERN BYTE iscolor;			/* 0x392a6 -- low-resolution 4-plane colour screen */
EXTERN WORD cliprgt;			/* 0x392a8 */
EXTERN WORD stalltm;			/* 0x392aa -- passes since anything happened */
EXTERN WORD tmlive[];			/* 0x392ac -- live tanks per side */
EXTERN WORD numlive;			/* 0x392b2 -- live tanks in all */
EXTERN WORD delrow;			/* 0x392b4 -- how far the view has to scroll */
EXTERN WORD delcol;			/* 0x392b6 */
EXTERN BYTE simkeyfl[];		/* 0x392b8 -- simkey, simflip */
EXTERN BYTE posrow[];			/* 0x392ba -- chosen starting row */
EXTERN BYTE poscol[];			/* 0x392ca */
EXTERN BYTE numlbl;			/* 0x392da -- labels in the table */
EXTERN LONG toffset[][97];		/* 0x392dc -- tlib.c's */
EXTERN WORD omapy;			/* 0x39efc -- write-only shadow of mapy */
EXTERN BYTE gCurLbl[];			/* 0x39efe -- ptokinp.c's */
EXTERN WORD varpage;			/* 0x39f0c */
EXTERN BYTE fldmap[64][64];		/* 0x39f0e -- bit 7 tank (here: marked), bits 0..6 terrain */
EXTERN BYTE varmap[];			/* 0x3af0e -- label -> user variable, < 0 unused */
EXTERN LONG drawadr;			/* 0x3af80 -- where drwmove() left the draw address */
EXTERN BYTE uidfile[];			/* 0x3af84 -- the .UID path */
EXTERN LONG scralt;			/* 0x3afd4 -- the other page */
EXTERN BYTE butbuf[];			/* 0x3afd8 -- the label ButGetWd returns */
EXTERN BYTE *pcbase;			/* 0x3afec */

#define simcpu	((BYTE *) &numtank)	/* 0x38f90 -- the simulation image */
#define SIMCPUSZ 272			/* its size; (UWORD) SIMCPUSZ is what sizeof gave */
#define simstat	((BYTE *) &stalltm)	/* 0x392aa -- the status record, */
#define SIMSTSZ	48			/* struct sstat in status.h */
#define simkey	simkeyfl[0]		/* 0x392b8 */
#define simflip	simkeyfl[1]		/* 0x392b9 -- odd pass, only the quick run */

#endif
