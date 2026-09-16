/*
 * COMMONS.C - OMEGA.PRG's commons, the tail of its bss: 0x38eb2..0x3aff0.
 *
 * Not a reconstruction of any Origin file: a layout.  OMEGA.PRG's bss is
 * each source file's own bss, file by file in link order (0x36488..0x38eb2),
 * followed by the commons -- every global that a C file defined without an
 * initialiser, which c068 wrote as .comm and link68 allocated (asgncomn)
 * after all the modules' own bss.  link68 lays the commons out in the order
 * of its hash table, and that order follows from Origin's own names, which
 * are lost; so the order cannot be recreated by choosing names.  This file
 * lays them out explicitly instead: with -G, c068 puts each definition into
 * the file's own bss in the order written.  It is linked after every other
 * module, so its bss is the last, and each global defined here absorbs the
 * .comm of the same name in the other objects -- ldiv.s's and lrem.s's
 * `comm _ldivr,4' among them.  No other module may define these names.
 *
 * c068 rounds a definition to a word, as it rounded every common, so a lone
 * BYTE takes two bytes here.  Eight names sit at odd addresses (cybpart,
 * cybpass, othname, tkteams, strty, strtx, tkranks, simflip), which is what
 * -N is for: it leaves a char array its own size.  A name can only sit on
 * such an address as a symbol of its own -- a field of a record costs every
 * indexed use an adda -- so the arrays are split where the program names
 * them: tanknam is its first row and othname the other fourteen, varofs is
 * the first word of varend's table, tnkptr the first pointer of tnkend's.
 * simcpu and simstat, the second names of numtank and stalltm, and simkey
 * and simflip, the two bytes of simkeyfl, are commons.h's macros.
 *
 * Bytes no module names: 0x390a8, 0x390b6, 0x390d2, 0x390de, 0x3922e and
 * 0x39274, two bytes each.  No object in the tree, C or assembly, refers to
 * them; they are the statics below.
 *
 * butbuf (0x3afd8) is butgetwd.c's name, ldivr (0x390be) Alcyon's.
 *
 * Flags: c068 -G -N.
 */
#include "portab.h"
#include "commons.h"

BYTE simname[82];			/* 0x38eb2 */
BYTE lastval[18];			/* 0x38f04 */
WORD omapx;				/* 0x38f16 */
BYTE simrun;				/* 0x38f18 */
WORD mapx;				/* 0x38f1a */
BYTE simstep;				/* 0x38f1c */
WORD clipbot;				/* 0x38f1e */
SNDSLOT sndslot[5];			/* 0x38f20 */

/* the prototype design; edcmds.c reads and writes its 32 bytes in turn */
BYTE cybname[9];			/* 0x38f66 */
BYTE cybpart[5];			/* 0x38f6f */
BYTE cybspcl[9];			/* 0x38f74 */
BYTE cybpass[9];			/* 0x38f7d */

WORD cliplft;				/* 0x38f86 */
BYTE butthen;				/* 0x38f88 */
BYTE ismono;				/* 0x38f8a */
BYTE edcmd;				/* 0x38f8c */
WORD prtkind;				/* 0x38f8e */

/* the simulation image, simcpu: 272 bytes that rdsim.c reads whole */
BYTE numtank;				/* 0x38f90 */
BYTE numbatl;				/* 0x38f92 */
BYTE tanknam[1][9];			/* 0x38f94 -- the primary */
BYTE othname[14][9];			/* 0x38f9d -- tanknam[1..14] */
BYTE tkteams[15];			/* 0x3901b */
BYTE fldname[9];			/* 0x3902a */
BYTE strty[2];				/* 0x39033 */
BYTE strtx[2];				/* 0x39035 */
BYTE tkranks[15][7];			/* 0x39037 */

LONG idleptr;				/* 0x390a0 */
BYTE *symtab;				/* 0x390a4 */
static WORD un390a8;			/* 0x390a8 */
BYTE *butdata;				/* 0x390aa */
BYTE *pcend;				/* 0x390ae */
LONG mempool;				/* 0x390b2 */
static WORD un390b6;			/* 0x390b6 */
BYTE butbrch;				/* 0x390b8 */
BYTE edchg;				/* 0x390ba */
WORD nxtscr;				/* 0x390bc */
LONG ldivr;				/* 0x390be -- ldiv's remainder */
LONG rseed;				/* 0x390c2 */
WORD curlist;				/* 0x390c6 */
WORD cursel;				/* 0x390c8 */
BYTE *scantbl;				/* 0x390ca */
UWORD linewds;				/* 0x390ce */
BYTE hdmode;				/* 0x390d0 */
static WORD un390d2;			/* 0x390d2 */
WORD mapy;				/* 0x390d4 */
struct dlgitem *dlgbase;		/* 0x390d6 */
BYTE curtank;				/* 0x390da */
WORD nbattle;				/* 0x390dc */
static WORD un390de;			/* 0x390de */
WORD savpage;				/* 0x390e0 */
BYTE currow;				/* 0x390e2 */
TLBHDR tlbhdr[8];			/* 0x390e4 */
WORD batlcur;				/* 0x39134 */
BYTE clickon;				/* 0x39136 */
UBYTE *synbuf;				/* 0x39138 */
WORD *synidx;				/* 0x3913c */
WORD batltot;				/* 0x39140 */
BYTE curcol;				/* 0x39142 */
WORD cliptop;				/* 0x39144 */
BYTE *nsyndat;				/* 0x39146 */
WORD varofs[1];				/* 0x3914a */
WORD varend[111];			/* 0x3914c -- varofs[1..111] */
WORD planecnt;				/* 0x3922a */
UWORD nplanes;				/* 0x3922c */
static WORD un3922e;			/* 0x3922e */
struct tnkrec *tnkptr[1];		/* 0x39230 */
struct tnkrec *tnkend[15];		/* 0x39234 -- tnkptr[1..15] */
LONG scrdraw;				/* 0x39270 */
static WORD un39274;			/* 0x39274 */
BYTE numvar;				/* 0x39276 */
WORD optword;				/* 0x39278 */
WORD simmode;				/* 0x3927a */
WORD butwid;				/* 0x3927c */
WORD syntype;				/* 0x3927e */
WORD synarg;				/* 0x39280 */
BYTE titlbuf[32];			/* 0x39282 */
BYTE *synptr;				/* 0x392a2 */
BYTE iscolor;				/* 0x392a6 */
WORD cliprgt;				/* 0x392a8 */

/* the simulation status, simstat: struct sstat's 48 bytes */
WORD stalltm;				/* 0x392aa */
WORD tmlive[3];				/* 0x392ac */
WORD numlive;				/* 0x392b2 */
WORD delrow;				/* 0x392b4 */
WORD delcol;				/* 0x392b6 */
BYTE simkeyfl[2];			/* 0x392b8 -- simkey, simflip */
BYTE posrow[16];			/* 0x392ba */
BYTE poscol[16];			/* 0x392ca */

BYTE numlbl;				/* 0x392da */
LONG toffset[8][97];			/* 0x392dc */
WORD omapy;				/* 0x39efc */
BYTE gCurLbl[14];			/* 0x39efe */
WORD varpage;				/* 0x39f0c */
BYTE fldmap[64][64];			/* 0x39f0e */
BYTE varmap[114];			/* 0x3af0e */
LONG drawadr;				/* 0x3af80 */
BYTE uidfile[80];			/* 0x3af84 */
LONG scralt;				/* 0x3afd4 */
BYTE butbuf[20];			/* 0x3afd8 */
BYTE *pcbase;				/* 0x3afec */
