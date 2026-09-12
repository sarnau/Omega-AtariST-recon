/*
 * BUTENTER.C - enter one assembled command into the tank program, at
 * 0x1d58e, 342 bytes.
 *
 * One link a6 frame between the rts at 0x1d58c and the next link at 0x1d6e4,
 * and nothing else in the block: 0x1d58e..0x1d6e4 is one function.
 *
 * This is the button panel's commit step.  ButTitle (0x1d3fc) renders the
 * command the panel has built into the title bar; when the walker at 0x1d7f2
 * sees that the selected item is a whole command it calls here instead, with
 * the command's number, and the finished line goes into the editor's program
 * text.  0x1d83e is the only call site in the image.
 *
 * The command's words live in NEW_SYN.DAT, the 1024-byte image nsyndat
 * (0x39146) points at: 109 words of offset table at the front, then the
 * token run at +218 (0x6d * 2, the table's own length).  Command n owns the
 * tokens from ofs[n] to ofs[n + 1], which is why both ends are read through
 * the same pointer, the second at a displacement of 2.  Each token is turned
 * into a word by ButCatWord (0x1cfc0, the name the "ButCatWord: Too Long"
 * literal at 0x33042 gives it), into a 160-byte line rather than ButTitle's
 * 60-byte one.
 *
 * Token 0xAB marks an optional word, the same convention ButTitle walks: the
 * token after it is emitted only when Edit menu item 10 -- "Expanded Text" --
 * is ticked, and either way the run steps past both.  The optional word is
 * always followed by a space; a plain word gets one only when it is not the
 * last token of the command, which is the `i < ofs[n + 1] - 1' test.  The
 * line then gets "\n\t" so that what is inserted is a whole program line,
 * indented, with the cursor left at the start of the next one.
 *
 * edcmd = 9 before EdSaveUndo() is the undo protocol of the editor cluster:
 * the command code goes in the global first and the checkpoint routine reads
 * it back (0x918e compares it against the previous one and snapshots the
 * buffer only when they differ).  9 is the insert code -- 0xf4a2, the paste
 * path, writes the same 9 into the same byte before its own insert.
 *
 * EdInsStr returns zero when the text fitted, and the function is then done;
 * the non-zero arm is the one that marks the program changed and scrolls the
 * insertion point back into view.  There is no tst.w before the branch: the
 * caller uses the condition code EdInsStr's own last instruction left, which
 * is c168 -v's rule for a call result under `!'.
 *
 * NAMES.  ButCatWord (0x1cfc0) and EdShowPnt (0x11784) are the binary's own:
 * the first names itself in the alert string above, the second in "No window
 * in EdShowPnt" at 0x3245a, which it passes at 0x11792, fourteen bytes into
 * its own frame.  nsyndat is from simstrt.c.  COINED HERE: ButEnter itself,
 * EdSaveUndo (0x918e), EdInsStr (0x1025e), edcmd (0x38f8c) and edchg
 * (0x390ba).  edchg is a byte set to -1 by every editing operation in the
 * cluster -- 0x9300, 0x9356, 0x939e, 0xabee, 0xf520, 0x11ab2, 0x11bd2,
 * 0x11c30, 0x12a34 all write the same move.b #-1 -- cleared by clr.b at
 * 0x951a, 0x99fa and 0x2c908 and read once, at 0x2c932: a modified flag.
 * edcmd is the command code EdSaveUndo reads; nineteen sites touch it, all
 * but two of them inside the editor's command dispatch at 0x8f36..0x93ae.
 * Ghidra calls the five ButtonBuilder_enter_token, Ed_save_undo_checkpoint,
 * Ed_AppendStr, gEditorLastCommandForUndo and gFileLoadSuccess; the last of
 * those is a misreading -- nothing about it is a file load.
 * The neighbours at 0x1d3fc (ButTitle) and 0x1d6e4 (synkind) are other
 * agents' targets this round and their names are used here as provisional.
 *
 * PINNING IS NOT REQUIRED.  33 of the object's 171 words are masked by the
 * relocation stream; scanning the whole text for the remaining skeleton
 * finds exactly one address, 0x1d58e.  Stronger: resolving all ten externals
 * out of the object's own symbol table and relocation stream and patching
 * the real addresses in makes all 342 bytes equal to the image with nothing
 * masked at all.
 *
 * FLAGS, each measured by dropping it on its own from the working set:
 *   c068 -s                  340/22 without it
 *   c168 -p                  372/126      -v  346/95      -C  334/107
 *        -Y   "& 255" loads the byte straight into the mask, no ext.w
 *                              348/108
 *        -@memarra  lea 218(a0),a0 for the token run's base, where the
 *             kit writes adda.l #218,a0.  348/109 without it.
 *        -@idxreg   the indexed form is affordable from d1 as well as d0;
 *             without it the three ofs[] reads are added up by hand.
 *                              344/48
 *        -J -@cmpidx  the loop's own compare is cmp.w 2(a0,d1.w),d0 in
 *             place rather than a load and a register compare.
 *                              344/23 and 344/28
 *        -@ptrbase  NEW, see below.   344/31 without it.
 *   optimize -x 340/99, -a 342/4.  -r is inert: nothing here zeroes a
 *        register.  Every as68 flag is inert -- no branch in this function
 *        sits near a width boundary, and an empty ASFLAGS gives 342 bytes.
 *   Inert c168 flags of the set: -i -b -k -y -z -q -B -E -F -G -H -S -O -R -I.
 *
 * -@ptrbase is a new flag: a pointer variable is as good an indexed base as
 * an array's address.  Two rules hang off it, both in smatch, and both are
 * the same statement:  (1) ct_asgsrc, "-p: an assignment whose source is an
 * indexed array element, straight into memory", is offered for a pointer
 * base too -- idxptr(), which codegen already carries beside idxframe(), is
 * exactly that test; without it `i = *(WORD *)(nsyndat + cmd * 2)' adds the
 * scaled index into an address register by hand.  (2) In the skeleton
 * path's indexed-address builder, a base that is ADDRESSABLE goes straight
 * to a0: the existing arm hands it DREG(nreg), the register the subscript
 * was just compiled into, so the index is overwritten before the mode that
 * uses it is written -- wrong code, not merely a different shape, and the
 * reason -J -@cmpidx alone cannot render this loop's compare.  codegen's own
 * indexed arm already asks for AREG(0) under dxreg; this is the same rule on
 * the other path.  Measured: rebuilding all 244 objects of recon/omega with
 * the patched c168 and their own Makefile flags gives files byte-identical
 * to recon/build -- 244 compared, 0 differ.  The flag is off by default and
 * no committed module passes it.
 */
#include "portab.h"

EXTERN WORD mnuqry();			/* 0x227ae -- read one menu item back */
EXTERN VOID ButCatWord();		/* 0x1cfc0 -- one token onto the line */
EXTERN VOID EdSaveUndo();		/* 0x918e -- snapshot for undo */
EXTERN WORD EdInsStr();			/* 0x1025e -- insert at the selection */
EXTERN VOID EdShowPnt();		/* 0x11784 -- scroll the point into view */
EXTERN VOID strcat();			/* 0x2fcc8 */
EXTERN VOID strcpy();			/* 0x2fd3e */

EXTERN BYTE *nsyndat;			/* 0x39146 -- the NEW_SYN.DAT image */
EXTERN BYTE edcmd;			/* 0x38f8c -- the edit command code */
EXTERN BYTE edchg;			/* 0x390ba -- the program text is modified */

VOID ButEnter(cmd)
WORD cmd;
{
	BYTE line[160];
	WORD i;

	strcpy(line, "");
	for (i = *(WORD *) (nsyndat + cmd * 2);
	     i < *(WORD *) (nsyndat + cmd * 2 + 2); i++) {
		if ((*(nsyndat + 218 + i) & 255) == 0xAB) {
			if (mnuqry(3, 10, 18)) {
				i++;
				ButCatWord(line, 160, *(nsyndat + 218 + i) & 255);
				strcat(line, " ");
			} else
				i++;
		} else {
			ButCatWord(line, 160, *(nsyndat + 218 + i) & 255);
			if (i < *(WORD *) (nsyndat + cmd * 2 + 2) - 1)
				strcat(line, " ");
		}
	}
	strcat(line, "\n\t");
	edcmd = 9;
	EdSaveUndo();
	if (!EdInsStr(line)) {
		return;
	}
	edchg = -1;
	EdShowPnt();
}
