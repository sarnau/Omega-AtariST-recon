/*
 * BUTMAXL.C - widest word-button label in the current syntax list, at 0x1d756.
 *
 * This is the word-button layer of the tank program editor.  synptr (0x392a2)
 * points at a run of bytes in the syntax table read from NEW_SYN.DAT (the name
 * is a literal at 0x3300c) and synend (0x36f24) is its end; 0xFE closes the
 * run.  Each entry names one word the editor may offer next, and ButGetWd()
 * (0x1d1c0) renders one into the shared 0x3afd8 buffer: a byte at or below 171
 * indexes the 172-entry keyword table at 0x35a3c, whose contents are the
 * language itself -- "ALLYENEMYDIST", "GOSUB", "OBSTACLETYPE", "THEN" -- and a
 * 0xFB byte introduces the two- and three-part forms.
 *
 * ButMaxLen() walks that run once and leaves the longest rendered label in
 * butwid.  The dialog builder at 0x1d756's grandparent reads it at 0xe79c and
 * turns it straight into a box width, butwid * 4 + 8 into the item field at
 * 0x36b1a, which is what says butwid is a character count and not a byte
 * count.  strlen() is called twice on the same string in the tall arm; that is
 * the original's, not a transcription slip, and writing it once through a
 * temporary costs the second call and a frame slot.
 *
 * The But prefix is the binary's own: 0x1cfc0 reports "ButCatWord: Too Long"
 * (0x33042) against itself, the same way EdBuffSwap, EdDisplay and FCLoad name
 * themselves in their messages.  The MaxLen half is coined, as are butwid,
 * synptr and synend.  ButGetWd (0x1d1c0) and butskip (0x1d394) are other
 * agents' targets this round and their names here are provisional.
 *
 * butskip() counts the spaces in a rendered label and answers twice that, so
 * a label built from n words steps the walk on by 2n + 1 bytes.
 *
 * Flags: -P for the pointer walk -- without it the word index is extended in
 * d1, where the original uses d3 -- -Y for the bare and #255 on the 0xFE test,
 * -F for the signed bge closing the synptr + off < synend compare, -p, and
 * c068 -s.  Every other flag in the standard set is inert here.
 */
#include "portab.h"

EXTERN WORD butwid;			/* 0x3927c, widest label, in characters */
EXTERN BYTE *synptr;			/* 0x392a2, current run of syntax bytes */
EXTERN BYTE *synend;			/* 0x36f24, one past the syntax table */
EXTERN BYTE *ButGetWd();		/* 0x1d1c0, render the label at an offset */
EXTERN WORD butskip();			/* 0x1d394, twice the spaces in a label */
EXTERN WORD strlen();			/* 0x2fd64 */

VOID ButMaxLen()
{
	WORD off;

	butwid = 0;
	off = 0;
	while (synptr + off < synend && (synptr[off] & 0xFF) != 0xFE) {
		if (strlen(ButGetWd(off)) > butwid)
			butwid = strlen(ButGetWd(off));
		off += butskip(ButGetWd(off));
		off++;
	}
}
