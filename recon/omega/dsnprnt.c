/*
 * DSNPRNT.C - the design printouts, the design's serial number, and the capsule (.CAP)
 * file menu's Open/Save/New, at 0x0960e..0x09ad0 (1218 bytes).  Six link a6
 * frames, no tail gap.
 *
 *   0x0960e  serial   fill in "OSI-*****-*****-***" (0x3151c) for the design
 *   0x0975c  dsnprnt  print the design: chassis spec sheet, then the listing
 *   0x099c4  capopen  read a capsule into edit buffer 0 (fileact + rdsrc)
 *   0x09a02  capsave  write edit buffer 0 out (fileact + wrtsrc)
 *   0x09a48  capnew   empty edit buffer 0
 *   0x09a80  capprnt  print the capsule: cover page and the listing
 *
 * The serial is the printer cover's second line (prnopen's argument): the
 * first letter of the design name, the program size from edempty in four hex
 * digits, one hex digit per chassis choice (cybpart), the first special item
 * and the other eight as two hex digits of a bit mask.  Its parameter is never
 * read; `serbuf ? '-' : 0' tests the array's own address, as the image does.
 * The scanner line is rewritten in place: "20 Hm - 30\036" -> "20 Hm. AT 30 degrees".
 * Tank class 3 prints as "Olympia V" whatever its table entry says.
 *
 * NAMES.  dsnprnt, capopen, capsave, capnew, capprnt are menucmd.c's; edprint
 * 0x95a0 is edcmds.c's; cybpart/cybspcl are chasscr.c's; parts is crdok.c's.
 * The sixth descriptor is written parts[5] rather than spitem: the image leas
 * parts+380 and adds the member offset separately, which a scalar symbol
 * cannot give (its first constant is the member, and folds).
 * COINED: serial 0x0960e, hexdig 0x3150a ("0123456789ABCDEF"), serbuf 0x3151c.
 *
 * BOUNDARIES: no flag conflict with edcmds.c below or menucmd.c above -- all
 * three concatenate byte-identically under the union of their flags, and
 * the literals run in file order across them.  Weak; kept as three files.
 *
 * FLAGS: c068 -s -c; c168 base plus -9 -W -V -Q -@fold1 -@memarra -@memneg
 * -@idxthru -@idxaddb -@asgbyte -@addchar.  Needs the fold1/addchar c168
 * change (t_ssp cleared in cenalloc; -@fold1 also gates the ADD-parent fold;
 * new -@addchar).
 */
#include "portab.h"

typedef struct {
	LONG	pt_title;			/* 0  "Tank Class", "Special Items" */
	LONG	pt_abbr;			/* 4  the one-line caption */
	BYTE	pt_cnt;				/* 8  live entries in pt_name and pt_cost */
	BYTE	pt_pad9;
	LONG	pt_name[11];		/* 10 "None", "Cougar X", ... */
	WORD	pt_cost[11];		/* 54 what each one costs in credits */
} PART;

EXTERN VOID edprint();			/* 0x95a0 -- print the listing */
EXTERN VOID delrgn();			/* 0x104fe */
EXTERN WORD edempty();			/* 0x1082c */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN VOID edmark();			/* 0x10fc6 */
EXTERN VOID edcursw();			/* 0x11706 */
EXTERN VOID Tmouse();			/* 0x17970 */
EXTERN VOID prnopen();			/* 0x23ea8 */
EXTERN VOID prnclos();			/* 0x23edc */
EXTERN VOID endpage();			/* 0x23ef0 */
EXTERN VOID prnt();			/* 0x23fda */
EXTERN VOID skip();			/* 0x24252 */
EXTERN VOID prncovr();			/* 0x24272 */
EXTERN VOID prhead();			/* 0x2466e */
EXTERN BOOLEAN fileact();		/* 0x2caec */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID memmove_src2dest();		/* 0x30894 */
EXTERN BOOLEAN rdsrc();			/* 0xff9e */
EXTERN BOOLEAN wrtsrc();		/* 0x100a8 */

EXTERN PART parts[];			/* 0x31340 -- the six chassis descriptors */
EXTERN BYTE hexdig[];			/* 0x3150a -- "0123456789ABCDEF" */
EXTERN BYTE serbuf[];			/* 0x3151c -- "OSI-*****-*****-***" */
EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN BYTE cybname[];			/* 0x38f66 */
EXTERN BYTE cybpart[];			/* 0x38f6f */
EXTERN BYTE cybspcl[];			/* 0x38f74 */
EXTERN BYTE edchg;			/* 0x390ba */

BYTE *
serial(flag)
WORD flag;
{
	WORD	n;
	WORD	i;
	WORD	bits;

	serbuf[4] = cybname[0] == 0 ? '0' : cybname[0];
	n = edempty();
	for (i = 0; i < 4; i++)
		(&serbuf[5])[i] = hexdig[(n >> (3 - i) * 4) & 15];
	for (i = 0; i < 5; i++)
		(&serbuf[10])[i] = hexdig[cybpart[i]];
	serbuf[16] = hexdig[cybspcl[0]];
	for (bits = i = 0; i < 8; i++)
		if ((&cybspcl[1])[i])
			bits |= 1 << i;
	serbuf[17] = hexdig[bits >> 4];
	serbuf[18] = hexdig[bits & 15];
	serbuf[9] = serbuf ? '-' : 0;
	return (serbuf);
}

VOID
dsnprnt()
{
	WORD	i;
	BYTE	line[40];
	BYTE	first;
	BYTE	*s;

	s = serial(0);
	prnopen((BYTE) -1, s);
	prncovr();
	prhead("C H A S S I S");
	prnt("%31 Tank Class:%6 %s", cybpart[0] == 3 ? "Olympia V" : parts[0].pt_name[cybpart[0]]);
	skip(1);
	prnt("%31 Fuel Cells:%6 %s", parts[1].pt_name[cybpart[1]]);
	skip(1);
	prnt("%29 Drive System:%6 %s", parts[2].pt_name[cybpart[2]]);
	skip(1);
	prnt("%35 Weapon:%6 %s", parts[3].pt_name[cybpart[3]]);
	skip(1);
	strcpy(line, parts[4].pt_name[cybpart[4]]);
	memmove_src2dest(line + 7, line + 9, 5);
	line[5] = '.';
	line[6] = ' ';
	line[7] = 'A';
	line[8] = 'T';
	strcpy(line + 12, " degrees");
	prnt("%34 Scanner:%6 %s", line);
	skip(1);
	first = (BYTE) -1;
	for (i = 0; i < 9; i++) {
		if (cybspcl[i]) {
			if (first) {
				prnt("%28 Special Items:%6 %s", parts[5].pt_name[i]);
				first = 0;
			} else
				prnt("%48 %s", parts[5].pt_name[i]);
		}
	}
	if (first)
		prnt("%28 Special Items:%6 None");
	endpage();
	prhead("A I");
	edprint();
	prnclos();
}

VOID
capopen()
{
	edsel(0);
	if (fileact(2, simname, 0, rdsrc, (BYTE) -1))
		edchg = 0;
}

VOID
capsave()
{
	Tmouse(0, 3);
	edsel(0);
	if (fileact(2, simname, 4, wrtsrc))
		edchg = 0;
}

VOID
capnew()
{
	edsel(0);
	edcursw(0);
	edmark(0);
	delrgn(1);
	edchg = 0;
}

VOID
capprnt()
{
	BYTE	*s;

	s = serial((BYTE) -1);
	prnopen((BYTE) -1, s);
	prncovr();
	prhead("A I   C A P S U L E");
	edprint();
	prnclos();
}
