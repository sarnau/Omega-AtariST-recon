/*
 * DUPGO.C - the disk Duplicator's copy step and its list callbacks, at
 * 0x0dde4..0x0e21c (1080 bytes, three link a6 frames, no tail gap).
 *
 *   0x0dde4  dupgo    the Destination/Copy button.  Choosing sources: collect
 *                     the lines marked 127 as 9-byte names and remember the
 *                     source directory.  Choosing the destination: copy each
 *                     file with its category's extension, prompting for a
 *                     disc swap when both paths are on one drive.  A tank
 *                     design whose byte 23 is set must carry the user's own
 *                     password, or it is refused as an illegal Cybertank.
 *   0x0e142  dupidle  the dlgrun idle procedure: relabel item 7 "Select" or
 *                     "De-Select" as the line under the cursor changes.
 *   0x0e1b2  duplist  the list key handler, token-identical to fsstep.c's
 *                     fslist at 0x150c8 (curpane.c's "two identical list
 *                     handlers").
 *
 * One of three modules of the Duplicator; see dupmode.c for the evidence
 * that it is probably one file and for the reconciled names.
 *
 * FLAGS: baseline plus c068 -c -Z, c168 -W -Q, as68 without -k.
 */
#include "portab.h"

#include "dialog.h"
#include "dupscr.h"
/*
 * edchar() returns a BYTE, but the calls here were compiled against
 * a WORD declaration; EDCHAR_WORD keeps edinsdel.h from declaring it BYTE.
 */
#define EDCHAR_WORD
EXTERN WORD edchar();			/* 0x10842 */

#include "commons.h"
#include "curpane.h"
#include "cyberr.h"
#include "dlgpoll.h"
#include "dlgtone.h"
#include "dupgo.h"
#include "dupmode.h"
#include "edinsdel.h"
#include "editor.h"
#include "edmarks.h"
#include "fileact.h"
#include "fileio.h"
#include "fsrepl.h"
#include "fsstep.h"
#include "kbwait.h"
#include "keyget.h"
#include "omega.h"
#include "path.h"
#include "savechg.h"
#include "string.h"
#include "tnkpane.h"
#include "user.h"

VOID dupgo()
{
	WORD i;
	BYTE from[80];
	BYTE to[80];
	BYTE swap;

	switch (dupdest) {
	case 0:
		edsetmk(MK_POINT);
		edmark(MK_START);
		dupnsel = 0;
		while (edmkpos(MK_END) > 0) {
			if ((BYTE) edchar() == 127) {
				fsgetnm(to);
				if (!dupnsel) {
					strcpy(duppath, to);
					getdir(duppath, duppath);
				}
				getname(to, to);
				strcpy((LONG) dupnsel * 9L + dupnams, to);
				dupnsel++;
			}
			ednextl();
		}
		edmark(MK_POINT);
		if (dupnsel)
			dupmode(1);
		else
			beep();
		break;
	case 1:
		fldpath(0 * 9L + dupnams, to);
		getdir(to, to);
		if (hdmode)
			swap = stricmp(duppath, to);
		else
			swap = duppath[0] == to[0];
		for (i = 0; i < dupnsel; i++) {
			strcpy(from, duppath);
			fs_replace_filename(from, (LONG) i * 9L + dupnams);
			addext(from, dupexts[dupcat], (BYTE) -1);
			fldpath((LONG) i * 9L + dupnams, to);
			addext(to, dupexts[dupcat], (BYTE) -1);
			if (swap) {
				dupmsg("Insert the SOURCE", "disc and press a", "key to continue.");
				kbwait();
			}
			dupwait();
			if (fileact(DISK_USER, from, FA_READ, rdcopy,
			    (BYTE) -1)) {
				if (swap) {
					dupmsg("Insert the DEST.", "disc and press a", "key to continue.");
					kbwait();
				}
				dupwait();
				if (!dupcat) {
					if (((BYTE *) mempool)[23] && !stricmp(mempool + 9 + 5 + 9, usrrec.ur_pass)) {
						error_illegal_cybertank();
						continue;
					}
					memset(mempool + 9 + 5 + 9, 9, 0);
				}
				fileact(DISK_USER, to, FA_CREATE, wrcopy,
				    (BYTE) -1);
			}
		}
		dupmode(0);
		break;
	}
}

WORD dupidle()
{
	BYTE sel;

	sel = !dupdest && (BYTE) edchar() == 127;
	if (dupmark != sel) {
		dupmark = sel;
		DLItem(DU_SELECT, DA_TEXT, dupmark ? "De-Select" : "Select");
	}
	return (-1);
}

WORD duplist(item, key)
WORD item;
WORD key;
{
	return (key == K_UP && fsstep(item, -1)
	    || key == K_DOWN && fsstep(item, 1)
	    || key == 13 && curpane() == 0 && fsstep(item, 0) ? (BYTE) -1 : 0);
}
