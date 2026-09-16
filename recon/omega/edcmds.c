/*
 * EDCMDS.C - the program editor's Edit and File commands, at 0x0914e..0x0960e
 * (1216 bytes).  Twelve link a6 frames, no tail gap, one literal ("%s").
 *
 *   0x0914e  edreset    empty the undo buffer, relabel Undo
 *   0x0918e  EdSaveUndo keep the text for undo unless the command repeats
 *   0x091d2  edundo     Undo / Redo: swap the text with the undo buffer
 *   0x09258  edcopyc    Copy the selection into buffer 1
 *   0x092cc  edcut      Cut (edcmd 2)
 *   0x09308  edpaste    Paste (3)
 *   0x09362  edclear    Clear (5)
 *   0x093a6  edselal    Select All (6)
 *   0x093f8  rdcyb      fileact() reader: the design header, then the source
 *   0x09498  ednew      a new design named after simname, owned by the user
 *   0x09522  edopen     open a design; refuse one with another user's password
 *   0x095a0  edprint    print the listing a line at a time
 *
 * edcmd's codes are the Undo menu's: 2 Cut, 3 Paste, 4 Typing, 5 Clear,
 * 6 Select, 7 Redo, 9 Insert (dsgscr.c's undomnu).  undocmd 0x31508 is the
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

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

EXTERN VOID undomnu();			/* 0x8f30 */
EXTERN BOOLEAN rdsrc();		/* 0xff9e */
EXTERN VOID delrgn();			/* 0x104fe */
EXTERN BOOLEAN copyrgn();		/* 0x1067e */
EXTERN VOID edcopy();			/* 0x10852 */
EXTERN BOOLEAN edselon();		/* 0x10a78 */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN VOID ednextp();			/* 0x10d72 */
EXTERN VOID edsetmk();			/* 0x10f62 */
EXTERN VOID edmark();			/* 0x10fc6 */
EXTERN WORD edmkpos();			/* 0x1102c */
EXTERN VOID edcursw();			/* 0x11706 */
EXTERN VOID EdShowPnt();		/* 0x11784 */
EXTERN VOID edwrap();			/* 0x11848 */
EXTERN VOID eddelsl();			/* 0x11a7e */
EXTERN VOID EdBuffSwap();		/* 0x12ac0 */
EXTERN VOID prtline();			/* 0x246be */
EXTERN VOID newsim();			/* 0x2c8c2 */
EXTERN BOOLEAN fileact();		/* 0x2caec */
EXTERN VOID beep();			/* 0x2cfac */
EXTERN VOID error_illegal_cybertank();	/* 0x2d05c */
EXTERN VOID getname();			/* 0x2ef2e */
EXTERN BOOLEAN stricmp();		/* 0x2f526 */
EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID memset();			/* 0x308d4 */

EXTERN BYTE dsgpath[];			/* 0x312f0 */
EXTERN BYTE undocmd;			/* 0x31508 */
EXTERN BYTE redoflg;			/* 0x3677c */
EXTERN BYTE redocmd;			/* 0x36780 */
EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN BYTE cybname[];			/* 0x38f66 */
EXTERN BYTE cybpart[];			/* 0x38f6f */
EXTERN BYTE cybspcl[];			/* 0x38f74 */
EXTERN BYTE cybpass[];			/* 0x38f7d */
EXTERN BYTE edcmd;			/* 0x38f8c */
EXTERN WORD prtkind;			/* 0x38f8e */
EXTERN BYTE edchg;			/* 0x390ba */

VOID edreset()
{
	edcmd = 0;
	undomnu();
	edsel(2);
	edmark(0);
	delrgn(1);
	edsel(0);
}

VOID EdSaveUndo()
{
	if (edcmd != undocmd && edcmd != 7)
		EdBuffSwap(0, 0, 2);
	undocmd = edcmd;
	undomnu();
}

BOOLEAN edundo()
{
	edcursw(0);
	if (edcmd == 0)
		return 0;
	if (edcmd != 7) {
		redocmd = edcmd;
		redoflg = 0;
	} else
		redoflg = (redoflg == 0);
	edcmd = 7;
	EdBuffSwap((BYTE) -1, 0, 2);
	EdShowPnt();
	EdSaveUndo();
	return (BYTE) -1;
}

BOOLEAN edcopyc()
{
	if (!edselon())
		return 0;
	EdSaveUndo();
	edsel(1);
	edmark(0);
	delrgn(1);
	edsel(0);
	if (!copyrgn(4, 1)) {
		beep();
		return 0;
	}
	edcursw(0);
	return (BYTE) -1;
}

VOID edcut()
{
	edcmd = 2;
	if (!edselon() || !edcopyc()) {
		return;
	}
	delrgn(4);
	edwrap();
	edchg = -1;
}

BYTE edpaste()
{
	BYTE r;

	edcmd = 3;
	EdSaveUndo();
	eddelsl();
	edsel(1);
	edmark(0);
	r = copyrgn(1, 0);
	edsel(0);
	edchg = -1;
	return r;
}

VOID edclear()
{
	if (!edselon()) {
		return;
	}
	edcmd = 5;
	EdSaveUndo();
	edcursw(0);
	delrgn(4);
	edwrap();
	edchg = -1;
}

VOID edselal()
{
	edcmd = 6;
	EdSaveUndo();
	edcursw(0);
	edmark(1);
	edsetmk(4);
	edmark(0);
	edcursw((BYTE) -1);
}

BOOLEAN rdcyb(fd)
WORD fd;
{
	return Fread(fd, cybname, 9) == 9 && Fread(fd, cybpart, 5) == 5 &&
	    Fread(fd, cybspcl, 9) == 9 && Fread(fd, cybpass, 9) == 9 && rdsrc(fd);
}

VOID ednew()
{
	BYTE name[80];

	memset(cybname, 32, 0);
	getname(simname, name);
	strcpy(cybname, name);
	strcpy(cybpass, usrrec.ur_pass);
	edsel(0);
	edcursw(0);
	edmark(0);
	delrgn(1);
	newsim();
	edchg = 0;
}

BOOLEAN edopen()
{
	edsel(0);
	if (fileact(2, simname, 0, rdcyb, (BYTE) -1))
		edchg = 0;
	if (cybpass[0] && !stricmp(cybpass, usrrec.ur_pass)) {
		error_illegal_cybertank();
		dsgpath[0] = 0;
		simname[0] = 0;
		prtkind = 0;
		return 0;
	}
	return (BYTE) -1;
}

VOID edprint()
{
	BYTE line[70];

	edsel(0);
	edsetmk(2);
	edmark(0);
	while (edmkpos(1) > 0) {
		edcopy(line, 69);
		prtline("%s", line);
		ednextp();
	}
	edmark(2);
}
