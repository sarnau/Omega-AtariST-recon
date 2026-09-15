/*
 * LOGDLG.C - the login screens' dialog machinery, at 0x12d0e..0x1329e.
 *
 * Seven link a6 frames and no tail gap, 1424 bytes, and 148 bytes of .data at
 * 0x324fe: the button-bar preset table, then every string literal of the file.
 *
 *   0x12d0e  logedit  212  the name/password field procedure: Tab swaps panes
 *   0x12de2  edidle   150  idle: enable button 1 only while the field has text
 *   0x12e78  pwmask   110  idle: echo the password as X's
 *   0x12ee6  dlgmsg   262  sprintf into the message box, one row per line;
 *                          a line starting 'c' is centred
 *   0x12fec  btnbar   310  load a preset into buttons 1..3; 0L hides one
 *   0x13122  logkey    20  the login dialog's key handler: key 17
 *   0x13136  logdraw  360  draw the login screen and build its dialog
 *
 * The presets are Verify/New/Orient (the login screen), Enter/Cancel/Locate,
 * Yes/No, OK, and Enter/Cancel (the ID disk's name and password screens).
 *
 * ONE FILE, AND THE DATA PROVES IT.  Two agents reconstructed 0x12d0e and
 * 0x12fec separately, and each piece's text is byte-identical on its own.
 * But c068 emits an initialised table where it is defined and pools every
 * string literal to the end of the file.  In the image, the preset table at
 * 0x324fe comes first, then pwmask's "%(X%)%( %)" and dlgmsg's "%r", then
 * the table's own strings "Verify".."Cancel", then logdraw's "off".  That
 * order is only possible if the table is defined after dlgmsg in the same
 * file.  Built that way, the text is 1424 bytes with 0 masked and 0 strong
 * mismatches, every string byte matches, and all fifteen table pointers
 * resolve to the right strings.
 *
 * NAMES.  edidle, pwmask, dlgmsg, btnbar and logdraw are the committed
 * callers'.  logedit, logkey, btntab, dlgeach 0xd906 and edclean 0x11542 are
 * COINED.  The 0x12fec agent had declared 0x12d0e as a provisional idedit;
 * it is logedit, defined here before logdraw uses it.
 *
 * SOURCE FORMS PINNED BY A BYTE.  dlgmsg's loop bound is written buf + len,
 * and p = q + 1L needs the L under -P.  logedit's default case returns
 * edarea() with no break after it.
 *
 * FLAGS: the base without -q, plus -W -Q -X -P, with c068 -j (the switch's
 * jmp default) and as68 -x -- dlgmsg.c's set, which btnbar's half builds
 * under unchanged.
 */
#include "portab.h"

EXTERN VOID DLItem();			/* 0xd890 */
EXTERN WORD edempty();			/* 0x1082c */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN VOID EdDisplay();			/* 0x110d2 */
EXTERN WORD edclean();			/* 0x11542 */
EXTERN VOID edblink();			/* 0x11670 */
EXTERN WORD edarea();			/* 0x11ad2 */
EXTERN VOID paneswp();			/* 0x12c7a */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN VOID ctrtext();			/* 0x23a5e */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN WORD strlen();			/* 0x2fd64 */
EXTERN BYTE *strchr();			/* 0x2fd8a */
EXTERN VOID sprintf();			/* 0x300e4 */
EXTERN WORD edpane;			/* 0x36bea */
EXTERN VOID dlgeach();			/* 0xd906 -- send a message to items first..last */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID dlgnew();			/* 0xd1c2 */
EXTERN VOID dlgadd();			/* 0xd1ea */
EXTERN VOID dlgdraw();			/* 0xd4b4 */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID tnkinfo();			/* 0x1d93a */

WORD logedit(item, action, x, y)
BYTE *item;
WORD action;
WORD x;
WORD y;
{
	switch (action) {
	case 5:
		if ((item[28] & 3) == 0 && x == 9) {
			paneswp();
			return ((BYTE) -1);
		}
		break;
	case 3:
		edsel(5 - edpane);
		if (edarea(item, action, x, y)) {
			edsel(edpane);
			paneswp();
			return ((BYTE) -1);
		}
		edsel(edpane);
		break;
	default:
		return (edarea(item, action, x, y));
	}
	return (0);
}

WORD edidle()
{
	edsel(5 - edpane);
	EdDisplay(0);
	if (edpane == 3)
		DLItem(1, edempty() ? 24 : 16);
	edsel(edpane);
	EdDisplay(0);
	if (edpane == 2)
		DLItem(1, edempty() ? 24 : 16);
	return (-1);
}

WORD pwmask()
{
	if (edclean()) {
		edblink(0);
		edblink((BYTE) -1);
		prntat(8049, 8040, -2, "%(X%)%( %)", edempty(), 8 - edempty());
	}
	EdDisplay(2);
	return (-1);
}

VOID dlgmsg(fmt)
BYTE *fmt;
{
	WORD	line;
	WORD	len;
	BYTE	buf[126];
	BYTE	*p;
	BYTE	*q;

	sprintf(buf, "%r", fmt, &fmt + 1);
	fillrec(8038, 8008, 8062, 8110, 1);
	len = strlen(buf);
	line = 0;
	for (p = buf; p < buf + len; ) {
		q = strchr(p, '\n');
		*q = 0;
		if (*p == 'c') {
			p++;
			ctrtext(8039 + 4 * line, 8008, 100, 16, p);
		} else
			prntat(8039 + 4 * line, 8008, 16, p);
		p = q + 1L;
		line++;
	}
}

/* the button-bar presets btnbar(n) loads into items 1..3; 0L hides one */
BYTE *btntab[][3] = {
	"Verify", "New", "Orient",		/* 0 login.c */
	"Enter", "Cancel", "Locate",
	"Yes", "No", 0L,
	"OK", 0L, 0L,
	"Enter", "Cancel", 0L			/* 4 idinfo.c, retscan.c */
};

VOID btnbar(n)
WORD n;
{
	dlgeach(1, 3, 17);
	dlgeach(1, 3, 24);
	DLItem(1, 39, btntab[n][0]);
	DLItem(2, 39, btntab[n][1]);
	if (!btntab[n][1])
		DLItem(2, 16);
	DLItem(3, 39, btntab[n][2]);
	if (!btntab[n][2])
		DLItem(3, 16);
	dlgeach(1, 3, 25);
	DLItem(3, 32, n ? 0 : 81);
	DLItem(3, 33, n ? 0 : 17);
}

/* logdraw's dialog key handler: true for key 17 */
WORD logkey(item, key)
WORD item;
WORD key;
{
	return (key == 17);
}

VOID logdraw()
{
	setshow(0);
	Tdraw(8000, 8000, 0, 41);
	Tdraw(8000, 8000, 1, 0);
	ctrtext(8081, 8057, 50, 16, "off");
	dlgnew();
	dlgadd(8, tnkinfo,
	       1, 8031, 8124, 0L, 20, 22, 38, 209, 37, 42, 32, 64,
	       1, 8040, 8124, 0L, 20, 22, 38, 209, 37, 42,
	       1, 8049, 8124, 0L, 20, 22, 38, 209, 37, 42,
	       8, edarea, 42, 4, 36, 38, 17,
	       8, logedit, 42, 4, 36, 38, 17,
	       7, logkey, 20, 17, 0);
	dlgdraw((BYTE) -1);
	scrflip();
	setshow((BYTE) -1);
}
