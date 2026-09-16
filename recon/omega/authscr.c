/*
 * AUTHSCR.C - the Authorize / Verify screens, at 0x00074..0x00722 (1710
 * bytes), and their 96 bytes of .data at 0x30b9c..0x30bfb ("mainscr" ..
 * "SYM").  The first C code after crunts1.s.
 *
 *   0x00074  authmnu  152  the screens' menu-bar handler (also polled by
 *                          preserr's wait loop at 0x7dc)
 *   0x0010c  authvfy 1266  the screen body: load, compile, write, dialog loop
 *   0x005fe  authscr   28  screen 10 (menucmd's design menu, item 7):
 *                          authvfy(n, (BYTE) -1) -- "Authorizing"
 *   0x0061a  vrfyscr   22  screen 16 (menucmd's capsule menu, item 5):
 *                          authvfy(n, 0) -- "Verifying"
 *   0x00630  crdchk   242  crdok.c's budget test on the design record
 *                          (cybpart/cybspcl), printing BTX errors 17 and 20
 *
 * authvfy loads SYNTAX.DAT through rdsyntx, runs the parser once per visit
 * (parsprg), and when authorizing writes <name>.TNK (wrttnk) and, if that
 * worked, <name>.SYM (wrtsym).  BTX messages 15/16, 18/19 and 22/23 are
 * picked by `k + save', save being normalised to 0 or 1 first.
 *
 * NAMES.  COINED: authmnu, authvfy, authscr, vrfyscr, crdchk (from the
 * "Authorizing"/"Verifying" captions and crdok.c).  PROVISIONAL externs,
 * other agents' targets: parsprg 0x884 (Ghidra: "parser"), rdsyntx 0x9f6,
 * wrttnk 0xa76, wrtsym 0x2d88a (Ghidra: the .SYM writer), pcontfl 0x3648a
 * (the flag pcontin 0x876 returns; preserr clears it on Cancel).
 *
 * FLAGS: c068 -s -c; c168 base plus -@memarra -@eqopidx -@idx2dld (crdok.c's
 * set) -Q -W -P -1; optimize -r -x -a; as68 -j -k -q -r -m -g -c.
 */
#include "portab.h"
#include "menu.h"
#include "string.h"

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

typedef struct {
	LONG	pt_title;			/* 0  "Tank Class", "Special Items" */
	LONG	pt_abbr;			/* 4  the one-line caption */
	BYTE	pt_cnt;				/* 8  live entries in pt_name and pt_cost */
	BYTE	pt_pad9;
	LONG	pt_name[11];		/* 10 "None", "Cougar X", ... */
	WORD	pt_cost[11];		/* 54 what each one costs in credits */
} PART;

EXTERN WORD mnusel();			/* 0x2293a */
EXTERN VOID dokey();			/* 0x23832 */
EXTERN BOOLEAN chksave();		/* 0x2c910 */
EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID btx_load();			/* 0x2dc6c */
EXTERN VOID btx_release();		/* 0x2dcd0 */
EXTERN VOID fileproc();			/* 0x2cc86 */
EXTERN BOOLEAN fileact();		/* 0x2caec */
EXTERN VOID parsinit();			/* 0x2d79a */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID mnubar();			/* 0x237a8 */
EXTERN VOID mnuitms();			/* 0x22778 */
EXTERN VOID mnuitem();			/* 0x2271a */
EXTERN VOID getname();			/* 0x2ef2e */
EXTERN VOID pnltitl();			/* 0x2389e */
EXTERN VOID dlgnew();			/* 0xd1c2 */
EXTERN VOID dlgadd();			/* 0xd1ea */
EXTERN VOID dlgdraw();			/* 0xd4b4 */
EXTERN WORD dlgrun();			/* 0xd530 */
EXTERN VOID dlgend();			/* 0xd86a */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID txtopen();			/* 0x3750 */
EXTERN VOID txtclos();			/* 0x37b4 */
EXTERN VOID txtprt();			/* 0x3a9c */
EXTERN VOID txtmsg();			/* 0x3b02 */
EXTERN VOID txtnopg();			/* 0x3c48 */
EXTERN VOID kbwait();			/* 0x15792 */
EXTERN VOID addext();			/* 0x2fb44 */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN VOID dlgnul();			/* 0x22860 */
EXTERN VOID tmlist();			/* 0x27e00 */
EXTERN BYTE parsprg();			/* 0x00884 -- PROVISIONAL */
EXTERN BYTE rdsyntx();			/* 0x009f6 -- PROVISIONAL */
EXTERN BYTE wrttnk();			/* 0x00a76 -- PROVISIONAL */
EXTERN BYTE wrtsym();			/* 0x2d88a -- PROVISIONAL */

EXTERN PART parts[];			/* 0x31340 */
EXTERN PART spitem;			/* 0x314bc */
EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN BYTE cybpart[];			/* 0x38f6f */
EXTERN BYTE cybspcl[];			/* 0x38f74 */
EXTERN WORD prtkind;			/* 0x38f8e */
EXTERN BYTE *pcend;			/* 0x390ae */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN BYTE *pcbase;			/* 0x3afec */

/*
 * This file's own bss (c068 -G), in the image's order: 0x36488..0x36492.
 */
BYTE prsok;			/* 0x36488 */
BYTE pcontfl;			/* 0x3648a */
BYTE prswarn;			/* 0x3648c */
BYTE *prsline;			/* 0x3648e */

BYTE crdchk();

VOID authmnu()
{
	WORD	sel;

	sel = mnusel();
	switch (sel >> 8) {
	case 1:
		dokey(sel & 0xff);
		break;
	case 2:
		switch (sel & 0xff) {
		case 5:
			nxtscr = 8;
			break;
		case 6:
			nxtscr = 9;
			break;
		case 10:
			if (chksave()) {
				nxtscr = 2;
				prtkind = 0;
			} else
				nxtscr = -2;
		}
	}
}

WORD authvfy(n, save)
WORD n;
BYTE save;
{
	WORD	x;
	BYTE	name[80];
	BYTE	first;

	TLoad(1, "mainscr", 2);
	TLoad(1, "edit", 1);
	btx_load(1, "errors", 8);
	if (save)
		save = 1;
	fileproc(1, "SYNTAX.DAT", 0, rdsyntx);
	parsinit();
	first = (BYTE) -1;
	do {
		setshow(0);
		Tdraw(8000, 8000, 0, 41);
		Tdraw(8000, 8000, 2, 0);
		Tdraw(8000, 8000, 1, 0);
		mnubar(4, 0, 6, 7, 8);
		mnuitms(2, 1, 10, MA_DISABLE);
		mnuitms(3, 1, 10, MA_DISABLE);
		mnuitms(4, 1, 7, MA_DISABLE);
		getname(simname, name);
		pnltitl(9976, 11956, 88, "%s %s",
			save ? "Authorizing" : "Verifying", name);
		scrflip();
		setshow((BYTE) -1);
		dlgnew();
		dlgadd(8, dlgnul, 20, 8, tnkinfo, 8, tmlist, 40, 8018, 9988,
			42, 43, 36, 0, 35, &x,
			1, 9987, 11936, "ECM", 38, 209, 20, 16,
			1, 9987, 12008, "Design", 38, 209, 20, 16, 0);
		dlgdraw(0);
		txtopen(8013, 8008, 14, 34, 1);
		txtprt("\n\n\n\n\n\n\n\n\n\n\n\n\n");
		txtnopg();
		if (first) {
			if (save && !crdchk())
				nxtscr = 8;
			else if (!parsprg((WORD) save))
				nxtscr = 9;
			else {
				nxtscr = 0;
				if (pcend <= pcbase) {
					txtmsg(8, 15 + save);
					nxtscr = 9;
				} else {
					*pcend++ = 0;
					*pcend++ = 0;
					*pcend++ = 0;
					*pcend++ = 0;
				}
			}
			if (nxtscr) {
				if (pcontfl) {
					txtmsg(8, 22 + save);
					kbwait();
				}
				break;
			}
			txtmsg(8, 18 + save);
			if (save) {
				strcpy(name, simname);
				addext(name, "TNK", (BYTE) -1);
				if (fileact(2, name, 4, wrttnk, (BYTE) -1)) {
					addext(name, "SYM", (BYTE) -1);
					fileact(2, name, 4, wrtsym, (BYTE) -1);
				}
			}
		}
		first = 0;
		DLItem(3, 24);
		DLItem(4, 24);
		mnuitms(2, 5, 6, MA_ENABLE);
		mnuitem(2, 10, MA_ENABLE);
		nxtscr = 0;
		while (!nxtscr) {
			switch (dlgrun(0L, 0L)) {
			case 3:
				if (chksave()) {
					nxtscr = 2;
					prtkind = 0;
				} else
					nxtscr = -2;
				break;
			case 4:
				nxtscr = 9;
				break;
			}
			authmnu();
		}
		dlgend();
	} while (nxtscr < 0);
	txtclos();
	btx_release(8);
	Tfree(1);
	Tfree(2);
	return (nxtscr);
}

WORD authscr(n)
WORD n;
{
	return (authvfy(n, (BYTE) -1));
}

WORD vrfyscr(n)
WORD n;
{
	return (authvfy(n, 0));
}

BYTE crdchk()
{
	WORD	credits;
	WORD	i;

	if (usrrec.ur_clr >= 10)
		credits = 15000;
	else
		credits = usrrec.ur_clr * 1000;
	for (i = 0; i < 5; i++) {
		if (!cybpart[i]) {
			txtmsg(8, 17);
			return (0);
		}
		credits -= parts[i].pt_cost[cybpart[i]];
	}
	for (i = 0; i < 9; i++) {
		if (cybspcl[i])
			credits -= spitem.pt_cost[i];
	}
	if (credits < 0) {
		txtmsg(8, 20);
		return (0);
	}
	return ((BYTE) -1);
}
