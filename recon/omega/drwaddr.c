/*
 * DRWADDR.C - the two draw-address accessors, at 0x2a1b8.
 *
 * setdraw() at 0x2a0e6 folds a (y,x) pair and the current screen base into
 * drawadr, picking the row and column arithmetic from ismono/iscolor.  The
 * result is a byte address, so it can land on an odd byte in the eight-pixel
 * cases.  Everything that then draws through it wants a word address, hence
 * the two readers here: drwaddr clears the low bit, drwbyte hands back what
 * setdraw stored.
 *
 * Both are plain returns of a global, so the module is two link A6,#0 frames
 * and nothing else -- no locals, no register variables, d0 touched only as
 * the return value.
 *
 * drwaddr is the one with callers: blt_mask, blt_copy and boxfill in
 * gfxasm.s each jsr it and drop the result straight into an address register.
 *
 * The mask is spelled "& ~1" here, but the bytes do not decide it: ~1, ~1L,
 * -2L and 0xFFFFFFFEL all reach c168 as the long -2 and all assemble to the
 * same and.l #-2,d0.
 */

#include "portab.h"
#include "commons.h"
#include "drwaddr.h"

/*
 * drwaddr() -- 0x2a1b8, the word-aligned draw address.
 */
LONG drwaddr()
{
	return (drawadr & ~1);
}

/*
 * drwbyte() -- 0x2a1cc, the same address with the odd byte kept.
 */
LONG drwbyte()
{
	return (drawadr);
}
