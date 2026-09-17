/*
 * EDCMDS.C - the program editor's Edit and File commands, at 0x0914e..0x0960e
 * (1216 bytes).  Twelve link a6 frames, no tail gap, one literal ("%s").
 *
 *   0x0914e  edreset    empty the undo buffer, relabel Undo
 *   0x0918e  EdSaveUndo keep the text for undo unless the command repeats
 *   0x091d2  edundo     Undo / Redo: swap the text with the undo buffer
 *   0x09258  edcopyc    Copy the selection into buffer 1
 *   0x092cc  edcut      Cut (EC_CUT)
 *   0x09308  edpaste    Paste (EC_PASTE)
 *   0x09362  edclear    Clear (EC_CLEAR)
 *   0x093a6  edselal    Select All (EC_SELECT)
 *   0x093f8  rdcyb      fileact() reader: the design header, then the source
 *   0x09498  ednew      a new design named after simname, owned by the user
 *   0x09522  edopen     open a design; refuse one with another user's password
 *   0x095a0  edprint    print the listing a line at a time
 *
 * edcmd's codes are the Undo menu's, EC_CUT .. EC_INSERT in edcmds.h
 * (dsgscr.c's undomnu).  undocmd 0x31508 is the
 * command last saved; redoflg 0x3677c and redocmd 0x36780 remember what a
 * Redo would redo.  A design whose password is set and is not the user's
 * own is refused as an illegal cybertank, and its paths are cleared.
 *
 * NAMES.  edreset and EdSaveUndo are the committed callers'; undomnu is
 * dsgscr.c's, cybpart/cybspcl chasscr.c's, EdBuffSwap edbswap.c's.  COINED:
 * the other ten functions, undocmd, redoflg, redocmd, cybpass 0x38f7d.
 *
 * FLAGS: c068 -s -c; c168 base plus -W -1 -K.
 */
#include "portab.h"
#include "commons.h"
#include "cyberr.h"
#include "dlgtone.h"
#include "dsgscr.h"
#include "edbswap.h"
#include "edcmds.h"
#include "edinsdel.h"
#include "editor.h"
#include "editscr.h"
#include "edmarks.h"
#include "edsel.h"
#include "edshow.h"
#include "fileact.h"
#include "newsim.h"
#include "omega.h"
#include "osbind.h"
#include "path.h"
#include "prtline.h"
#include "string.h"
#include "user.h"

VOID edreset()
{
	edcmd = EC_NONE;
	undomnu();
	edsel(EB_UNDO);
	edmark(MK_START);
	delrgn(MK_END);
	edsel(EB_TEXT);
}

VOID EdSaveUndo()
{
	if (edcmd != undocmd && edcmd != EC_REDO)
		EdBuffSwap(0, EB_TEXT, EB_UNDO);
	undocmd = edcmd;
	undomnu();
}

BOOLEAN edundo()
{
	edcursw(0);
	if (edcmd == EC_NONE)
		return 0;
	if (edcmd != EC_REDO) {
		redocmd = edcmd;
		redoflg = 0;
	} else
		redoflg = (redoflg == 0);
	edcmd = EC_REDO;
	EdBuffSwap((BYTE) -1, EB_TEXT, EB_UNDO);
	EdShowPnt();
	EdSaveUndo();
	return (BYTE) -1;
}

BOOLEAN edcopyc()
{
	if (!edselon())
		return 0;
	EdSaveUndo();
	edsel(EB_CLIP);
	edmark(MK_START);
	delrgn(MK_END);
	edsel(EB_TEXT);
	if (!copyrgn(MK_ANCHOR, EB_CLIP)) {
		beep();
		return 0;
	}
	edcursw(0);
	return (BYTE) -1;
}

VOID edcut()
{
	edcmd = EC_CUT;
	if (!edselon() || !edcopyc()) {
		return;
	}
	delrgn(MK_ANCHOR);
	edwrap();
	edchg = -1;
}

BYTE edpaste()
{
	BYTE r;

	edcmd = EC_PASTE;
	EdSaveUndo();
	eddelsl();
	edsel(EB_CLIP);
	edmark(MK_START);
	r = copyrgn(MK_END, EB_TEXT);
	edsel(EB_TEXT);
	edchg = -1;
	return r;
}

VOID edclear()
{
	if (!edselon()) {
		return;
	}
	edcmd = EC_CLEAR;
	EdSaveUndo();
	edcursw(0);
	delrgn(MK_ANCHOR);
	edwrap();
	edchg = -1;
}

VOID edselal()
{
	edcmd = EC_SELECT;
	EdSaveUndo();
	edcursw(0);
	edmark(MK_END);
	edsetmk(MK_ANCHOR);
	edmark(MK_START);
	edcursw((BYTE) -1);
}

BOOLEAN rdcyb(fd)
WORD fd;
{
	return Fread(fd, cybdsgn.cybname, sizeof(cybdsgn.cybname))
		== sizeof(cybdsgn.cybname)
	    && Fread(fd, cybdsgn.cybpart, sizeof(cybdsgn.cybpart))
		== sizeof(cybdsgn.cybpart)
	    && Fread(fd, cybdsgn.cybspcl, sizeof(cybdsgn.cybspcl))
		== sizeof(cybdsgn.cybspcl)
	    && Fread(fd, cybdsgn.cybpass, sizeof(cybdsgn.cybpass))
		== sizeof(cybdsgn.cybpass)
	    && rdsrc(fd);
}

VOID ednew()
{
	BYTE name[80];

	memset(cybdsgn.cybname, sizeof(cybdsgn), 0);
	getname(simname, name);
	strcpy(cybdsgn.cybname, name);
	strcpy(cybdsgn.cybpass, usrrec.ur_pass);
	edsel(EB_TEXT);
	edcursw(0);
	edmark(MK_START);
	delrgn(MK_END);
	newsim();
	edchg = 0;
}

BOOLEAN edopen()
{
	edsel(EB_TEXT);
	if (fileact(DISK_USER, simname, FA_READ, rdcyb, (BYTE) -1))
		edchg = 0;
	if (cybdsgn.cybpass[0] && !stricmp(cybdsgn.cybpass, usrrec.ur_pass)) {
		error_illegal_cybertank();
		dsgpath[0] = 0;
		simname[0] = 0;
		prtkind = PK_NONE;
		return 0;
	}
	return (BYTE) -1;
}

VOID edprint()
{
	BYTE line[70];

	edsel(EB_TEXT);
	edsetmk(MK_POINT);
	edmark(MK_START);
	while (edmkpos(MK_END) > 0) {
		edcopy(line, 69);
		prtline("%s", line);
		ednextp();
	}
	edmark(MK_POINT);
}
