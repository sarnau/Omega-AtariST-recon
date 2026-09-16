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

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

EXTERN VOID DLItem();			/* 0xd890 */
EXTERN BOOLEAN rdcopy();		/* 0xd9f6 */
EXTERN BOOLEAN wrcopy();		/* 0xda22 */
EXTERN VOID dupmsg();			/* 0xdb5c */
EXTERN VOID dupmode();			/* 0xdbd0 */
EXTERN VOID dupwait();			/* 0xddc0 */
EXTERN WORD edchar();			/* 0x10842 */
EXTERN BOOLEAN ednextl();		/* 0x10d1e */
EXTERN VOID edsetmk();			/* 0x10f62 */
EXTERN VOID edmark();			/* 0x10fc6 */
EXTERN WORD edmkpos();			/* 0x1102c */
EXTERN VOID fsgetnm();			/* 0x14e8a */
EXTERN WORD fsstep();			/* 0x14f66 */
EXTERN VOID fldpath();			/* 0x1566a */
EXTERN VOID kbwait();			/* 0x15792 */
EXTERN WORD curpane();			/* 0x1d92e */
EXTERN BOOLEAN fileact();		/* 0x2caec */
EXTERN VOID beep();			/* 0x2cfac */
EXTERN VOID error_illegal_cybertank();	/* 0x2d05c */
EXTERN VOID fs_replace_filename();	/* 0x2e5c4 */
EXTERN VOID getdir();			/* 0x2eee0 */
EXTERN VOID getname();			/* 0x2ef2e */
EXTERN BOOLEAN stricmp();		/* 0x2f526 */
EXTERN VOID addext();			/* 0x2fb44 */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID memset();			/* 0x308d4 */

EXTERN BYTE *dupexts[];			/* 0x320e6 */
EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN WORD dupdest;			/* 0x36a8c */
EXTERN BYTE duppath[];			/* 0x36a8e */
EXTERN LONG dupnams;			/* 0x36ade */
EXTERN WORD dupnsel;			/* 0x36ae4 */
EXTERN BYTE dupmark;			/* 0x36ae6 */
EXTERN WORD dupcat;			/* 0x36ae8 */
EXTERN LONG mempool;			/* 0x390b2 */
EXTERN BYTE hdmode;			/* 0x390d0 */

VOID dupgo()
{
	WORD i;
	BYTE from[80];
	BYTE to[80];
	BYTE swap;

	switch (dupdest) {
	case 0:
		edsetmk(2);
		edmark(0);
		dupnsel = 0;
		while (edmkpos(1) > 0) {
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
		edmark(2);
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
			if (fileact(2, from, 0, rdcopy, (BYTE) -1)) {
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
				fileact(2, to, 4, wrcopy, (BYTE) -1);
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
		DLItem(7, 39, dupmark ? "De-Select" : "Select");
	}
	return (-1);
}

WORD duplist(item, key)
WORD item;
WORD key;
{
	return (key == 264 && fsstep(item, -1) || key == 260 && fsstep(item, 1)
	    || key == 13 && curpane() == 0 && fsstep(item, 0) ? (BYTE) -1 : 0);
}
