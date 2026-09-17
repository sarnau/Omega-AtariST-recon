/*
 * OMEGA.C - main(), the screen dispatcher, at 0x2c536..0x2c822 (748 bytes).
 *
 * Called from startup.c (0x2f722) and from vidinit.c's stack trick
 * (0x28f82).  Brings every subsystem up, runs the screen loop -- each
 * screen returns the number of the next (SCR_..., commons.h), SCR_QUIT
 * leaves -- and takes it all down again.  The switch is a c068 -T jump
 * table (0x3586c, 18 words, default = mainscr), and -L writes it after this
 * file's five literals, as the image has it: .data 0x35834..0x35890 matches
 * byte for byte.
 *
 * DATA.  This file also defines, after main, clrtab (0x357a2), the 20-byte
 * user record usrrec (0x357ce), the five tile maps (0x357e2..0x35832) and
 * drvnum (0x35832).  Data order proves it: their in-place data precedes
 * main's literals, and clrtab's eleven strings (0x35890..) follow main's
 * jump table.  The file reproduces .data 0x357a2..0x35900 exactly (350
 * bytes).  The user record must be one struct: c068 pads every initialised
 * object to an even size, so three separate names (the tree's old tnkclr,
 * empname and emppass) would not fit the 20 bytes.
 *
 * NAMES.  main is startup.c's; clrtab is gtclear.c's; tmapa and tmapb are
 * btlscr.c's; credmap is credits.c's; splmap is splash.c's; drvnum is
 * fileact.c's.  COINED: alwmap 0x357e2 (the map main sets for TLoad(0,
 * "always", 0)), usrrec and USRREC.  fileio_read_disk_config 0x2cf84 is
 * dlgtone.c's; every other callee is its defining module's.
 *
 * FLAGS: c068 -s -T -L; c168 the group baseline; as68 -j -k -q -r -m -d.
 * -d keeps the four word branches of the last case bodies (they span case
 * labels named in the .dc table).
 */
#include "portab.h"
#include "authscr.h"
#include "batmenu.h"
#include "btlscr.h"
#include "chasscr.h"
#include "commons.h"
#include "dlglist.h"
#include "dlgtone.h"
#include "dsgscr.h"
#include "dupscr.h"
#include "editor.h"
#include "editscr.h"
#include "fileact.h"
#include "fsinit.h"
#include "ldfont.h"
#include "login.h"
#include "mainscr.h"
#include "moudraw.h"
#include "omega.h"
#include "opening.h"
#include "osbind.h"
#include "posset.h"
#include "prntat.h"
#include "promo.h"
#include "savechg.h"
#include "simset.h"
#include "sndfree.h"
#include "sndidle.h"
#include "sndload.h"
#include "stdlib.h"
#include "teamsel.h"
#include "terscr.h"
#include "tlib.h"
#include "tload.h"
#include "tmouse.h"
#include "tsave.h"
#include "user.h"

WORD main(argc, argv)
WORD argc;
BYTE *argv[];
{
	WORD nxt;
	WORD prev;
	WORD cur;

	sysinit(argc, argv);
	ldfont(0, "omega");
	if ((mempool = alloc(15376)) == 0)
		Error("Out of memory for BigBuff");
	grpinit(79);
	dlginit();
	opening();
	Tsetmap(alwmap);
	TLoad(DISK_SYSTEM, "always", TG_ALWAYS);
	TPallette(TG_ALWAYS, 0, 0);
	Tsetmap(tmapa);
	TLoad(DISK_SYSTEM, "iobox", TG_IOBOX);
	sndload();
	fileproc(1, "disk.cfg", 0, fileio_read_disk_config);
	Tmouse(TG_ALWAYS, PTR_ITEM);
	edbinit(EB_TEXTSIZE, EB_TEXTSIZE, EB_TEXTSIZE, EB_FIELDSIZE);
	fsinit();
	moudraw();
	prev = cur = SCR_LOGIN;
	while (cur != SCR_QUIT) {
		switch (cur) {
		case SCR_LOGIN:
			nxt = login(prev);
			break;
		case SCR_MAIN:
		default:
			nxt = mainscr(prev);
			break;
		case SCR_EVAL:
			nxt = evlscr(prev);
			break;
		case SCR_SIMSET:
			nxt = simset(prev);
			break;
		case SCR_TEAMS:
			nxt = teamsel(prev);
			break;
		case SCR_DESIGN:
			nxt = dsgscr(prev);
			break;
		case SCR_CHASSIS:
			nxt = chasscr(prev);
			break;
		case SCR_EDITOR:
			nxt = editscr(prev);
			break;
		case SCR_TERRAIN:
			nxt = terscr(prev);
			break;
		case SCR_SIM:
			nxt = simscr(prev);
			break;
		case SCR_POSITION:
			nxt = posset(prev);
			break;
		case SCR_BATTLE:
			nxt = btlscr(prev);
			break;
		case SCR_DUP:
			nxt = dupscr(prev);
			break;
		case SCR_AUTH:
			nxt = authscr(prev);
			break;
		case SCR_VERIFY:
			nxt = vrfyscr(prev);
			break;
		case SCR_TEST:
			nxt = tstscr(prev);
			break;
		case SCR_PROMO:
			nxt = promo(prev);
			break;
		}
		prev = cur;
		cur = nxt;
	}
	edbdone();
	fsterm();
	Tfree(TG_IOBOX);
	Tfree(TG_ALWAYS);
	sndfree();
	dlgterm();
	grpterm();
	systerm();
	Pterm(0);
}

BYTE *clrtab[] = {			/* 0x357a2 -- the clearance names */
	"None",
	"STANDARD",
	"CONFIDENTIAL",
	"SENSITIVE",
	"RESTRICTED",
	"CLASSIFIED",
	"PRIVILEGED",
	"SECRET",
	"TOP SECRET",
	"EYES ONLY",
	"OMEGA"
};
USRREC usrrec = {10, "Fred"};		/* 0x357ce */
BYTE alwmap[] = {0x00, 0x01, 0x11, 0x11, 0x01, 0x10, 0x11, 0x00, 0x00, 0x10, 0x11, 0x00, 0x10, 0x10, 0x11, 0x01};
BYTE tmapa[] = {0x00, 0x01, 0x11, 0x11, 0x01, 0x10, 0x10, 0x10, 0x00, 0x10, 0x11, 0x00, 0x10, 0x10, 0x1e, 0x01};
BYTE tmapb[] = {0x00, 0x01, 0x13, 0x15, 0x01, 0x12, 0x14, 0x16, 0x1b, 0x1c, 0x17, 0x1d, 0x18, 0x1a, 0x19, 0x01};
BYTE credmap[] = {0x00, 0x01, 0x11, 0x00, 0x00, 0x01, 0x00, 0x11, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10};
BYTE splmap[] = {0x00, 0x01, 0x11, 0x11, 0x01, 0x10, 0x10, 0x00, 0x11, 0x01, 0x01, 0x11, 0x10, 0x10, 0x11, 0x10};
BYTE drvnum = 0;			/* 0x35832 -- the drive being tried */
