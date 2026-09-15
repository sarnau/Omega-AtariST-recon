/*
 * BTNBAR.C - the login screen's button bar and drawing, at 0x12fec..0x1329e
 * (690 bytes): btnbar 0x12fec, logkey 0x13122, logdraw 0x13136.
 *
 * HELD, NOT IN THE BUILD.  The text is byte-identical on its own (690 bytes,
 * 0 masked, 0 strong).  It is waiting for the module at 0x12d0e..0x12fec,
 * because the data below proves the two are one source file; it will be
 * merged with that module and registered then.  Kept here, not only in the
 * scratchpad, so the work survives.
 *
 * DATA.  btntab is the 60-byte table at 0x324fe.  Its strings ("Verify" at
 * 0x3254a .. "Cancel") and logdraw's "off" (0x3258e) follow pwmask's
 * "%(X%)%( %)" (0x3253a) and dlgmsg's "%r" (0x32546): c068 pools every
 * literal to the end of the file but emits an initialised table in place,
 * so this table was defined after dlgmsg in the SAME file as 0x12e78 and
 * 0x12ee6.  Standalone, the text verifies but the .data order does not.
 *
 * NAMES.  btnbar and logdraw are the committed callers'.  COINED: logkey
 * (0x13122, only reference the pea at 0x131a0), btntab, dlgeach (0xd906, the
 * item walker mainscr.c describes).  idedit 0x12d0e is PROVISIONAL.
 *
 * FLAGS: the base plus c168 -W -Q.
 */
#include "portab.h"

EXTERN VOID dlgeach();			/* 0xd906 -- send a message to items first..last */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID ctrtext();			/* 0x23a5e */
EXTERN VOID dlgnew();			/* 0xd1c2 */
EXTERN VOID dlgadd();			/* 0xd1ea */
EXTERN VOID dlgdraw();			/* 0xd4b4 */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN WORD edarea();			/* 0x11ad2 */
EXTERN WORD idedit();			/* 0x12d0e -- PROVISIONAL: the name/password pane proc, Tab swaps */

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
	       8, idedit, 42, 4, 36, 38, 17,
	       7, logkey, 20, 17, 0);
	dlgdraw((BYTE) -1);
	scrflip();
	setshow((BYTE) -1);
}
