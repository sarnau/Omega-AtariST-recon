/*
 * BUTDIGIT.C - one decimal digit as a string, at 0x1cdda, 64 bytes.
 *
 * The rts at 0x1cdd8 and the link at 0x1ce1a bracket exactly one link a6
 * frame, so 0x1cdda..0x1ce18 is one function and there is no tail gap.
 *
 * It empties the caller's buffer and, when the value handed to it is a
 * single decimal digit, writes that digit and a NUL.  A value outside 0..9
 * leaves the buffer empty, which is how the callers say "nothing to show"
 * without a second test of their own.
 *
 * Four call sites, in two functions, so this is nobody's private helper:
 *   0x1ce42, 0x1ce92, 0x1ceba   all inside the unnamed function that owns
 *                               0x1ce1a..0x1cfbe -- the one that folds an
 *                               operand into butword (0x36f22).  Each
 *                               passes the 16-byte global at 0x32ffa.
 *   0x1d080                     inside ButCatWord (0x1cfc0..0x1d1be, the
 *                               name its own "ButCatWord: Too Long" at
 *                               0x33042 gives it), which passes a 4-byte
 *                               frame local and then strcats it.
 *
 * The unsigned-looking guard really is signed: the parameter is a WORD, the
 * tst.w/blt pair at 0x1cdf0 is the n < 0 half, and ButCatWord reaches here
 * with a byte it has already masked to 0..255, so the low half never fires
 * from that side.
 *
 * The braces around the return are what shape the block.  c068 folds an
 * unbraced `if (E) return;' into IFGOTO(TRUE, <function end>), and c168's
 * condbr then sends both halves of the || straight to the end -- blt/bgt to
 * the unlk, 62 bytes.  Braced, c068 emits IFGOTO(FALSE, <past the if>), and
 * condbr's LOR/dir==FALSE arm makes a private label for the left operand:
 * blt L3, ble L4, L3: bra <end>, L4: the body.  That island is the original,
 * and the bra is the two bytes that make 64.
 *
 * COINED HERE: ButDigit.  Nothing in the image names it.  The But prefix is
 * the binary's own (ButCatWord), and ButCatWord is one of the two callers.
 * namecheck reports no hazard: _ButDigi is unique in the first 8.
 *
 * Flags, each measured by dropping it on its own from the round's baseline.
 * Only three are load-bearing here:
 *   -s  (c068)  without it the frame becomes link #-4 and the first
 *               argument goes out as move.l #L2,(sp).  64/3.
 *   -B  (c168)  the pointer goes to a0; without it a1.  64/2.
 *   -a  (optimize)  turns move.l #L2,-(sp) into pea L2.  64/1.
 * Every other c168 flag of the baseline, and every as68 flag including an
 * empty ASFLAGS, is inert: no branch here sits near a width boundary.
 */
#include "portab.h"
#include "butdigit.h"
#include "string.h"

VOID ButDigit(s, n)
BYTE *s;
WORD n;
{
	strcpy(s, "");
	if (n < 0 || n > 9) {
		return;
	}
	s[0] = n + '0';
	s[1] = '\0';
}
