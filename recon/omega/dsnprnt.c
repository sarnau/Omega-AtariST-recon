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
#include "commons.h"
#include "design.h"
#include "dsgscr.h"
#include "dsnprnt.h"
#include "edcmds.h"
#include "edinsdel.h"
#include "editor.h"
#include "editscr.h"
#include "edmarks.h"
#include "edsel.h"
#include "edshow.h"
#include "endpage.h"
#include "fileact.h"
#include "prhead.h"
#include "prnclos.h"
#include "prncovr.h"
#include "prnopen.h"
#include "prnt.h"
#include "skip.h"
#include "string.h"
#include "tmouse.h"

BYTE *
serial(flag)
WORD flag;
{
	WORD	n;
	WORD	i;
	WORD	bits;

	serbuf[4] = cybdsgn.cybname[0] == 0 ? '0' : cybdsgn.cybname[0];
	n = edempty();
	for (i = 0; i < 4; i++)
		(&serbuf[5])[i] = hexdig[(n >> (3 - i) * 4) & 15];
	for (i = 0; i < 5; i++)
		(&serbuf[10])[i] = hexdig[cybdsgn.cybpart[i]];
	serbuf[16] = hexdig[cybdsgn.cybspcl[0]];
	for (bits = i = 0; i < 8; i++)
		if ((&cybdsgn.cybspcl[1])[i])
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
	prnt("%31 Tank Class:%6 %s", cybdsgn.cybpart[PART_CLASS] == 3
	    ? "Olympia V"
	    : parts[PART_CLASS].pt_name[cybdsgn.cybpart[PART_CLASS]]);
	skip(1);
	prnt("%31 Fuel Cells:%6 %s",
	    parts[PART_FUEL].pt_name[cybdsgn.cybpart[PART_FUEL]]);
	skip(1);
	prnt("%29 Drive System:%6 %s",
	    parts[PART_DRIVE].pt_name[cybdsgn.cybpart[PART_DRIVE]]);
	skip(1);
	prnt("%35 Weapon:%6 %s",
	    parts[PART_WEAPON].pt_name[cybdsgn.cybpart[PART_WEAPON]]);
	skip(1);
	strcpy(line,
	    parts[PART_SCANNER].pt_name[cybdsgn.cybpart[PART_SCANNER]]);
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
		if (cybdsgn.cybspcl[i]) {
			if (first) {
				prnt("%28 Special Items:%6 %s",
				    parts[PART_SPECIAL].pt_name[i]);
				first = 0;
			} else
				prnt("%48 %s", parts[PART_SPECIAL].pt_name[i]);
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
	edsel(EB_TEXT);
	if (fileact(DISK_USER, simname, FA_READ, rdsrc, (BYTE) -1))
		edchg = 0;
}

VOID
capsave()
{
	Tmouse(TG_ALWAYS, PTR_BUSY);
	edsel(EB_TEXT);
	if (fileact(DISK_USER, simname, FA_CREATE, wrtsrc))
		edchg = 0;
}

VOID
capnew()
{
	edsel(EB_TEXT);
	edcursw(0);
	edmark(MK_START);
	delrgn(MK_END);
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
