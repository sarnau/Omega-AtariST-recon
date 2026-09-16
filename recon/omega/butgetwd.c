/*
 * BUTGETWD.C - the label of one word button, at 0x1d1c0, 468 bytes.
 *
 * One link a6 frame between the rts at 0x1d1be and the next link at 0x1d394:
 * 0x1d1c0..0x1d394 is one function, and the four two-byte literals it uses
 * (0x33058, 0x3305a, 0x3305c, 0x3305e) are the whole of this module's .data.
 *
 * synptr (0x392a2) walks the run of syntax bytes read from NEW_SYN.DAT and
 * synend (0x36f24) is one past its end; both names are butmaxl.c's, and
 * ButGetWd is butmaxl.c's name for this function, read out of the EXTERN it
 * declares at 0x1d1c0.  Given an offset into that run this renders the label
 * the editor puts on the word button at that offset, into a 20-byte buffer
 * it returns; butmaxl.c (0x1d756) and the pane redraw at 0x0e91e both call it
 * and then ask butskip() (0x1d394) how many bytes the label consumed.
 *
 * Two encodings, which is what butskip's "one for a bare opcode, three when
 * an operand follows, five for the two-operand 0xFB form" counts:
 *
 *   0xFB introduces a phrase.  The byte after it indexes cmdtab -- the
 *        172-entry command table at 0x35a3c that pcmdsrc.c binary-searches
 *        -- and its word is appended raw, with no length check, because it
 *        is the phrase's fixed head and not a token.  A second 0xFB in the
 *        next byte means two operands follow rather than one; each operand
 *        goes through ButCatWord (0x1cfc0, which names itself in the
 *        "ButCatWord: Too Long" alert at 0x33042) and is separated from what
 *        precedes it by a single space, which is what butskip counts.
 *
 *   anything else is a bare token, and it is rendered only if it is a real
 *        one: inside the run, not the 0xFE that closes it, not past the end
 *        of the table, and no higher than the 171 that is cmdtab's last
 *        index.  The byte before it is tested the same way, so the first
 *        byte of a run reached from off = 0 never renders.  A token that
 *        fails any of those leaves the buffer empty, and an empty label is
 *        how the callers see the end of the run.
 *
 * COINED HERE: butbuf, the 20-byte buffer at 0x3afd8 -- nothing else in the
 * image touches it, and the 20 is ButCatWord's own bound, which lets it fill
 * the buffer to 19 characters and the NUL.  ButGetWd, synptr, synend and
 * cmdtab all come from committed sources.  Ghidra calls this
 * ButtonBuilder_get_word.
 *
 * Two spellings carry bytes.  "*(synptr + off + 1)" is not "synptr[off+1]":
 * the original folds the 1 into the addressing mode, move.b 1(a0,d0.w), and
 * the subscript form works out off + 1 in d0 first -- the same hard-operand-
 * first rule the L on the "- 1L" above obeys.  And "synptr[off = off + 2]"
 * is not "off += 2" followed by a use: += on a parameter is an addq to the
 * frame slot and reloads, where the original computes the sum in d0, stores
 * it and indexes with what it already has.
 *
 * Module boundary: butskip.c (0x1d394) sits directly above, and the two do
 * concatenate -- one 572-byte object at 0x1d1c0, nothing masked mismatching,
 * under the union of their flags -- but nothing says they should.  butskip
 * has no .data of its own, so the literals cannot speak, and neither
 * function's callers are inside the other: 0x0e91e and 0x1d76c reach this
 * one, 0x0e98c and 0x1d7b0 reach butskip.  In this region .data runs
 * unbroken across boundaries that are certainly real -- ButCatWord's
 * literals end at 0x33057 and this module's begin at 0x33058, and
 * buttitle's begin at 0x33060 where these end -- so contiguity is no
 * evidence here either way.
 *
 * Flags, each one measured by dropping it on its own:
 *   -p   the scratch address register for the indexed loads.  470/140.
 *   -F   the signed bge closing both synptr + off compares.  468/2.
 *   -Y   "synptr[off] & 0xFF" loads the byte straight into the mask with no
 *        ext.w.  484/158.
 *   -P   the promoted word index of synptr + off goes to the scratch d3
 *        rather than a temporary, exactly as butmaxl.c needs it.  468/6, and
 *        it is why "synptr + off - 1L" carries the L: an int 1 would take
 *        that same road instead of the subq the original has.
 *   -@relmask  the gate widening below.  464/29, the whole residual being
 *        the missing cmp.w #0,d0 at 0x1d346.
 * Every other flag in the standard set is inert, and so is c068 -s.  Of the
 * as68 flags only the shortening pass matters: -j -k -q -m -g, any one of
 * them dropped, and an empty ASFLAGS all give the same 468 bytes, while -r
 * dropped from that set gives 470/74 and -n, which suppresses shortening
 * outright, 484/125.  In OPTFLAGS -x and -a are a pair -- -r dropped is
 * inert and no optimize flags at all is inert, but -a dropped from -r -x -a
 * costs the twelve pea's.
 *
 * -@relmask is widened, not a new row.  The flag already says a -Y byte mask
 * standing as a relational's left operand is compared and not believed; that
 * was stated for -K, where it picks cmp.w over cmpi.w.  Against zero the two
 * zero rows branch on the mask's own flags instead (or, under -M, reload and
 * tst), and the original writes cmp.w #0,Dn.  OMEGA.PRG holds 161 and.w
 * #255,Dn: 3 feed a compare against zero and all three are cmp.w #0,Dn
 * (0x1cfe8 and 0x1d05a in ButCatWord, 0x1d342 here), 24 feed a compare
 * against a non-zero immediate, none feed a tst.w, and none feed a
 * conditional branch directly, so the mask never stands for its own
 * condition codes.  The two committed modules that pass -@relmask, buttitle
 * and ldtnk, have no masked compare against zero and are unaffected: all 245
 * objects build byte-identical with the widened gate.
 */
#include "portab.h"

EXTERN VOID ButCatWord();		/* 0x1cfc0 -- one token onto the label */
EXTERN VOID strcat();			/* 0x2fcc8 */
EXTERN VOID strcpy();			/* 0x2fd3e */

EXTERN BYTE *synptr;			/* 0x392a2, current run of syntax bytes */
EXTERN BYTE *synend;			/* 0x36f24, one past the syntax table */
EXTERN BYTE *cmdtab[];			/* 0x35a3c, the 172 command words */

EXTERN BYTE butbuf[];			/* 0x3afd8, the label ButGetWd returns -- commons.s */

BYTE *ButGetWd(off)
WORD off;
{
	strcpy(butbuf, "");
	if ((synptr[off] & 0xFF) == 0xFB) {
		off++;
		strcat(butbuf, cmdtab[synptr[off] & 0xFF]);
		strcat(butbuf, " ");
		if ((*(synptr + off + 1) & 0xFF) == 0xFB) {
			ButCatWord(butbuf, 20, synptr[off = off + 2] & 0xFF);
			strcat(butbuf, " ");
		}
		off++;
		ButCatWord(butbuf, 20, synptr[off] & 0xFF);
	}
	else if (synptr + off >= synend || (synptr[off] & 0xFF) == 0xFE ||
		 synptr + off - 1L >= synend || (synptr[off-1] & 0xFF) == 0xFE ||
		 (synptr[off] & 0xFF) > 171 || (synptr[off] & 0xFF) < 0)
		strcpy(butbuf, "");
	else
		ButCatWord(butbuf, 20, synptr[off] & 0xFF);
	return (butbuf);
}
