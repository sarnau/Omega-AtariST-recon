/*
 * BUTTITLE.C - the tank editor's title line, at 0x1d3fc, 402 bytes.
 *
 * One link a6 frame between the rts at 0x1d3fa and the next link at 0x1d58e,
 * and nothing else in the block: 0x1d3fc..0x1d58e is one function.
 *
 * It renders a run of cybertank-program tokens into the title bar the AI
 * editor draws at the top of the CP area -- the routine at 0xe576 is the one
 * that prints titlbuf, centred in a bordered text box.  Each token is turned
 * into a word by ButCatWord (0x1cfc0, the name the "ButCatWord: Too Long"
 * literal at 0x33042 gives it, five bytes above this module's own literals),
 * with a space between words.  Two token codes are special:
 *
 *   0xFE ends a list.  When syntype says the selected item is not a whole
 *        command (70), the loop below first skips forward over the token run
 *        to that terminator, so the title shows what follows it.
 *   0xAB is a parameter.  Its operand token is printed only when Edit menu
 *        item 10 -- "Expanded Text" -- is ticked and the title has not
 *        already overflowed; otherwise both tokens are stepped over.
 *
 * synend (0x36f24) is the byte past the end of the token run, set by the
 * caller at 0x1d7f2 out of NEW_SYN.DAT; every step tests the cursor against
 * it rather than trusting the 0xFE.  If the run ends without one the whole
 * function returns with titlbuf untouched.
 *
 * When the finished line is longer than 32 characters the whole pass runs
 * again with toolong set, which suppresses the 0xAB operands and so shortens
 * it; toolong is never cleared, so the second pass is the last.
 *
 * COINED HERE, all four: ButTitle, synend, syntype and titlbuf.  Only
 * ButCatWord is attested, and it is not this function.  Ghidra calls them
 * ButtonBuilder_build_title, gButtonBuilder_ptr, gButtonBuilder_itemWidth
 * and gTitleStringBuffer.  The two neighbours at 0x1d394 and 0x1d58e are
 * other agents' targets this round and are deliberately not named here.
 *
 * Flags, each one measured by dropping it on its own:
 *   -s -c                 (c068)  400/32 and 402/4 without them
 *   -P   the pointer arithmetic's promoted word goes to the scratch d3
 *        rather than a temporary -- ct_bopscrl.  402/12 without it, and it
 *        is why "cmd + i + 1L" carries the L: an int 1 would take the same
 *        road instead of the addq the original has.
 *   -Y   "cmd[i] & 255" loads the byte straight into the mask with no
 *        ext.w.  410/133 without it.
 *   -K   the cmpi.w #32 at the strlen test.  402/1 without it.
 *   -@relmask  and the two cmp.w's that -K must not touch, the ones whose
 *        left operand is that byte mask.  402/2 without it.
 * Every as68 flag is inert here: no branch in this function sits near a
 * width boundary, so -j -k -q -r -m -g, any one of them dropped, and an
 * empty ASFLAGS all give the same 402 bytes.  (-n, which suppresses the
 * shortening pass outright, does not: 424 bytes.)
 */
#include "portab.h"

EXTERN WORD mnuqry();			/* 0x227ae -- read one menu item back */
EXTERN VOID ButCatWord();		/* 0x1cfc0 -- one token onto the line */
EXTERN VOID strcat();			/* 0x2fcc8 */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN WORD strlen();			/* 0x2fd64 */

EXTERN BYTE *synend;			/* 0x36f24 -- past the last token */
EXTERN WORD syntype;			/* 0x3927e -- the selected item's code */
EXTERN BYTE titlbuf[];			/* 0x39282 -- the title the editor draws */

VOID ButTitle(cmd)
BYTE *cmd;
{
	BYTE toolong;
	BYTE buf[60];
	WORD i;

	toolong = FALSE;
	do {
		strcpy(buf, "");
		i = 0;
		if (syntype != 70) {
			for (i = 0; (cmd[i] & 255) != 0xFE; i++)
				if (cmd + i >= synend) {
					return;
				}
		} else
			i--;
		i++;
		for (; cmd + i < synend; i++) {
			if ((cmd[i] & 255) == 0xAB) {
				if (mnuqry(3, 10, 18) && !toolong) {
					i++;
					ButCatWord(buf, 60, cmd[i] & 255);
					if (cmd + i + 1L < synend)
						strcat(buf, " ");
				} else
					i++;
			} else {
				ButCatWord(buf, 60, cmd[i] & 255);
				if (cmd + i + 1L < synend)
					strcat(buf, " ");
			}
		}
		toolong = strlen(buf) > 32;
	} while (toolong);
	strcpy(titlbuf, buf);
}
