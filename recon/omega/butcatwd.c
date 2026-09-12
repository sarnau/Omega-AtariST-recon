/*
 * BUTCATWD.C - append one syntax token to a button/title line, at 0x1cfc0,
 * 512 bytes.
 *
 * One link a6 frame in the block: the rts at 0x1cfbe closes the function
 * below, the link at 0x1d1c0 opens committed butgetwd.c, and between them
 * 0x1cfc0 is the only link.  0x1cfc0..0x1d1c0 is one function.
 *
 * The name is the binary's own.  This function is the one that passes
 * "ButCatWord: Too Long" (0x33042) to Error (0x15be4) against itself, the
 * same self-naming convention as EdShowPnt, EdDisplay, EdBuffSwap and FCLoad.
 *
 * WHAT IT DOES.  Every renderer of the tank-program editor's word buttons
 * funnels one token through here: butgetwd.c calls it three times (0x1d274,
 * 0x1d2b2, 0x1d382) into its 20-byte label buffer, buttitle.c twice (0x1d4bc,
 * 0x1d50e) into its 60-byte title line and butenter.c twice (0x1d612,
 * 0x1d654) into its 160-byte program line.  Those seven are every reference
 * to this address in the image.  The buffer, its capacity and the token are
 * the three arguments, in that order, and the capacity is the reason the
 * length is re-measured with strlen() before every append: nothing else
 * knows how full the caller's buffer already is.  An append that would not
 * fit is dropped and the fatal alert is raised instead -- once, at the end,
 * which is what the toolong flag is for.
 *
 * Four token ranges, in the order the chain tests them:
 *
 *   > 182, == 181, < 0   are not tokens at all and do nothing.  (The < 0 arm
 *        is dead: the value has just been masked to 0..255.  The original
 *        emits it, so the source has it.)
 *   172..182, not 181    is the pending operand.  butnum (0x32ffa) is the
 *        number the panel last read from the user -- 0xf922 fills it from a
 *        dialog field, 0x1ce42/0x1ce92/0x1ceba from the keypad -- and it is
 *        appended and then emptied, so it is consumed once.
 *   0..9                 is a literal digit, turned into a string by the
 *        routine at 0x1cdda and appended.  Its length is known to be one, so
 *        the fit test is "strlen(buf) + 1", not a second strlen.
 *   10..171              indexes cmdtab (0x35a3c), the 172-entry keyword
 *        table butgetwd.c and pcmdsrc.c also use, and the word is appended
 *        raw.  Token 152 is "THEN", and it is the only one with a tail: when
 *        the Branch-To dialog has left a target pending (butthen, 0x38f88,
 *        set at 0xf94c) the line continues " DO <n>" or, in branch mode and
 *        only when Edit menu item 10 "Expanded Text" is ticked,
 *        " BRANCH TO <n>", and the pending flag is cleared.  butbrch
 *        (0x390b8) is what picks between them: 0xecae sets it when
 *        synkind() answers 2 and the panel relabels its button "Branch To",
 *        and 0xed22 keeps it in step with the pane mode.
 *
 * NAMES.  ButCatWord is attested (above).  Error, mnuqry, strcat, strlen and
 * cmdtab come from committed sources (mnuadd.c/prnt.c, buttitle.c/mnubar.c,
 * buttitle.c/butenter.c, butskip.c/buttitle.c, butgetwd.c).
 * COINED HERE, three:
 *   butnum  0x32ffa -- an 18-byte initialised array holding "0", filled by
 *        0xf928 with a 15-character field read and by 0x1cdda's two callers
 *        with one keypad digit, appended and emptied here.  It is not this
 *        module's data: this module's .data is exactly 0x33030..0x33057.
 *   butthen 0x38f88 -- a byte with three references in the whole image:
 *        set to -1 at 0xf94c beside "syntype = 252", tested at 0x1d12c and
 *        cleared at 0x1d19c, both here.  A one-shot "a THEN operand is
 *        waiting" flag.
 *   butbrch 0x390b8 -- four references: set to 1 at 0xecae on the Branch-To
 *        panel, written at 0xed22 from "mode == 4", read at 0x1d134 here.
 * PROVISIONAL: ButDigit (0x1cdda) is another agent's target this round.  It
 * is strcpy(s,"") followed by, for 0 <= n <= 9, s[0] = n + '0' and
 * s[1] = '\0'; the name is mine and should yield to theirs.
 * Ghidra calls this function ButtonBuilder_append_word.
 *
 * PINNING IS NOT REQUIRED.  33 of the object's 256 words are masked by the
 * relocation stream; scanning the whole text for the remaining skeleton
 * finds exactly one address, 0x1cfc0.  Stronger: resolving all nine
 * externals out of the object's own symbol table and relocation stream and
 * patching the real addresses in makes all 512 text bytes equal to the image
 * with nothing masked at all, and the 40 data bytes equal at 0x33030.
 *
 * FLAGS, each measured by dropping it on its own from the working set:
 *   c068 -s   504/161 without it (the (sp) argument slot)
 *        -c   512/8 -- toolong and num[] share the four-byte frame only when
 *             the char is packed into one byte
 *   c168 -p   520/94      -v  538/61
 *        -Y   "tok & 255" loads the byte straight into the mask with no
 *             ext.w.  530/192 without it.
 *        -@relmask  the two cmp.w #0,d0 at 0x1cfec and 0x1d05e, where -K's
 *             gate would otherwise let the mask stand for its own condition
 *             codes.  504/174 without it.  This is the widening butgetwd.c
 *             already committed, and it cites these two sites by address.
 *        -@bopvh  "strlen(buf) + strlen(x)" is a binop with a bare call on
 *             the right: ct_bopvhcl spills the LEFT operand long and brings
 *             it back into the compare's own register, which is what 0x1d004
 *             and 0x1d0be have.  Without it c168 takes ct_bopright, computes
 *             strlen(x) first and stacks it at word width: 504/160.
 *             An existing flag -- prnt.o, ctrtext.o and prnsim.o pass it --
 *             so nothing new is proposed here.
 *        inert: -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I.
 *   optimize -x 510/41, -a 512/7; -r inert, and no optimize flags at all is
 *        510/41.
 *   as68 -j -k -q -r -m -g: every one of the six is inert on its own, but an
 *        empty ASFLAGS is 514/52 and -n (no shortening) is 546/203 -- one
 *        forward branch only shortens on a second look, so either -r
 *        (iterate the pass) or -g (measure a forward branch as the shortened
 *        form it will become) restores it, and the group's set has both.
 *
 * SPELLINGS THAT CARRY BYTES.
 *   The first arm's body really is empty.  "if (a || b || c) ; else if ..."
 *   puts the empty then-arm's own "bra" at 0x1cff2 and sends the first two
 *   tests to it as short branches; folding the same test into a positive
 *   "if (t <= 182 && t != 181 && t >= 0) { ... }" guard is 514/188.  Braces
 *   in place of the ";" are identical.
 *   "if (!butbrch)" loads and branches; "butbrch == 0" would tst in place --
 *   518/52.
 *   "toolong = -1" is move.b #-1; TRUE would be #1 -- 512/3.
 *   The locals are in declaration order with toolong nearest the frame
 *   pointer.  Swapping them is 512/6.  num[2] and num[3] are
 *   indistinguishable (the slot is even-aligned); num[4] is 512/3.
 *   size and tok are char parameters read at the odd half of their stacked
 *   words; declaring them WORD is 504/180.
 *
 * MODULE BOUNDARY.  Nothing places a boundary between this function and
 * butgetwd.c below it.  The seven callers all lie inside three other
 * committed modules -- butgetwd (0x1d274, 0x1d2b2, 0x1d382), buttitle
 * (0x1d4bc, 0x1d50e) and butenter (0x1d612, 0x1d654) -- so this is nobody's
 * private helper.  The .data is exactly 40 bytes and lands byte-for-byte at
 * 0x33030..0x33057, abutting the 0x1cdda module's last literal at 0x33026
 * below and butgetwd's first at 0x33058 above, with every literal in the run
 * 0x3300c..0x3305f referenced in strict text order (0x1ca5e, 0x1ca8c,
 * 0x1cde0, 0x1ce7c, then this module's four, then 0x1d1c6, 0x1d224,
 * 0x1d406) -- which is exactly the gapless run the brief warns cannot decide
 * a boundary.  For the record the concatenation test does pass: this file
 * followed by committed butgetwd.c, under the union of their flags plus
 * c068 -c, is one 980-byte object at 0x1cfc0 with nothing masked
 * mismatching and 48 data bytes equal at 0x33030.  Each also builds exactly
 * under the other's flags (-P is inert here, -@bopvh and -c are inert
 * there), so the flag sets do not separate them either.  That is evidence
 * for the larger-file bracket, not a merge.
 */
#include "portab.h"

EXTERN VOID Error();			/* 0x15be4 -- fatal alert */
EXTERN VOID ButDigit();			/* 0x1cdda -- one digit as a string */
EXTERN WORD mnuqry();			/* 0x227ae -- read one menu item back */
EXTERN VOID strcat();			/* 0x2fcc8 */
EXTERN WORD strlen();			/* 0x2fd64 */

EXTERN BYTE *cmdtab[];			/* 0x35a3c, the 172 command words */
EXTERN BYTE butnum[];			/* 0x32ffa, the pending operand */
EXTERN BYTE butthen;			/* 0x38f88, a THEN operand is waiting */
EXTERN BYTE butbrch;			/* 0x390b8, the panel is in branch mode */

VOID ButCatWord(buf, size, tok)
BYTE *buf;
BYTE size;
BYTE tok;
{
	BYTE toolong;
	BYTE num[3];

	toolong = FALSE;
	if ((tok & 255) > 182 || (tok & 255) == 181 || (tok & 255) < 0)
		;
	else if ((tok & 255) > 171) {
		if (strlen(buf) + strlen(butnum) < (size & 255)) {
			strcat(buf, butnum);
			butnum[0] = '\0';
		} else
			toolong = -1;
	} else if ((tok & 255) >= 0 && (tok & 255) <= 9) {
		ButDigit(num, tok & 255);
		if (strlen(buf) + 1 < (size & 255))
			strcat(buf, num);
		else
			toolong = -1;
	} else {
		if (strlen(buf) + strlen(cmdtab[tok & 255]) < (size & 255)) {
			strcat(buf, cmdtab[tok & 255]);
			if ((tok & 255) == 152 && butthen) {
				if (!butbrch)
					strcat(buf, " DO");
				else if (mnuqry(3, 10, 18))
					strcat(buf, " BRANCH TO");
				strcat(buf, " ");
				strcat(buf, butnum);
				butthen = FALSE;
			}
		} else
			toolong = -1;
	}
	if (toolong)
		Error("ButCatWord: Too Long");
}
