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
#include "colours.h"
#include "coords.h"
#include "ctrtext.h"
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgpoll.h"
#include "dupmode.h"
#include "edarea.h"
#include "edbswap.h"
#include "eddisp.h"
#include "edinsdel.h"
#include "editor.h"
#include "edsel.h"
#include "edshow.h"
#include "fillrec.h"
#include "logdlg.h"
#include "prntat.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "stdio.h"
#include "string.h"
#include "tdraw.h"
#include "tile.h"
#include "txtprnt.h"

WORD logedit(item, action, x, y)
BYTE *item;
WORD action;
WORD x;
WORD y;
{
	switch (action) {
	case DM_KEY:
		if ((item[28] & (DF_DISABLED | DF_HIDDEN)) == 0 && x == 9) {
			paneswp();
			return ((BYTE) -1);
		}
		break;
	case DM_PRESS:
		edsel(EB_ALTFIELD + EB_FIELD - edpane);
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
	edsel(EB_ALTFIELD + EB_FIELD - edpane);
	EdDisplay(0);
	if (edpane == 3)
		DLItem(LG_BUTTON1, edempty() ? DC_DISABLED : DS_DISABLED);
	edsel(edpane);
	EdDisplay(0);
	if (edpane == 2)
		DLItem(LG_BUTTON1, edempty() ? DC_DISABLED : DS_DISABLED);
	return (-1);
}

WORD pwmask()
{
	if (edclean()) {
		edblink(0);
		edblink((BYTE) -1);
		prntat(AT(49), AT(40), TX_INVERSE, "%(X%)%( %)", edempty(),
		    8 - edempty());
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
	fillrec(AT(38), AT(8), AT(62), AT(110), CLR_WHITE);
	len = strlen(buf);
	line = 0;
	for (p = buf; p < buf + len; ) {
		q = strchr(p, '\n');
		*q = 0;
		if (*p == 'c') {
			p++;
			ctrtext(AT(39) + CHR * line, AT(8), 100, INK_TEXT, p);
		} else
			prntat(AT(39) + CHR * line, AT(8), INK_TEXT, p);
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
	dlgeach(LG_BUTTON1, LG_BUTTON3, DS_HIDDEN);
	dlgeach(LG_BUTTON1, LG_BUTTON3, DC_DISABLED);
	DLItem(LG_BUTTON1, DA_TEXT, btntab[n][0]);
	DLItem(LG_BUTTON2, DA_TEXT, btntab[n][1]);
	if (!btntab[n][1])
		DLItem(LG_BUTTON2, DS_DISABLED);
	DLItem(LG_BUTTON3, DA_TEXT, btntab[n][2]);
	if (!btntab[n][2])
		DLItem(LG_BUTTON3, DS_DISABLED);
	dlgeach(LG_BUTTON1, LG_BUTTON3, DC_HIDDEN);
	DLItem(LG_BUTTON3, DA_KEY, n ? DK_NONE : 'Q');
	DLItem(LG_BUTTON3, DA_KEY2, n ? DK_NONE : DK_F(2));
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
	Tdraw(AT(0), AT(0), TG_ALWAYS, AL_BACKDROP);
	Tdraw(AT(0), AT(0), TG_SCREEN, TL_BACKDROP);
	ctrtext(AT(81), AT(57), 50, INK_TEXT, "off");
	dlgnew();
	dlgadd(DI_PROC, tnkinfo,
	       DI_BUTTON, AT(31), AT(124), 0L, DS_EXIT, DS_ALT,
	       DA_COLOR, INK_LABEL, DA_IMG, IMG_SHORT, DA_KEY, DK_RETURN,
	       DI_BUTTON, AT(40), AT(124), 0L, DS_EXIT, DS_ALT,
	       DA_COLOR, INK_LABEL, DA_IMG, IMG_SHORT,
	       DI_BUTTON, AT(49), AT(124), 0L, DS_EXIT, DS_ALT,
	       DA_COLOR, INK_LABEL, DA_IMG, IMG_SHORT,
	       DI_PROC, edarea, DA_H, LG_FIELDH, DA_W, LG_FIELDW, DS_HIDDEN,
	       DI_PROC, logedit, DA_H, LG_FIELDH, DA_W, LG_FIELDW, DS_HIDDEN,
	       DI_KEY, logkey, DS_EXIT, DS_HIDDEN, DA_END);
	dlgdraw((BYTE) -1);
	scrflip();
	setshow((BYTE) -1);
}
