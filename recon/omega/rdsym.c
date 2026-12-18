/*
 * RDSYM.C - the .SYM read callback, at 0x1e158.
 *
 * 164 bytes, one link a6,#-4 frame, no tail gap: 0x1e156 is the rts of
 * rdsim2 (0x1e130) and 0x1e1fc is ldtnk's link.
 *
 * WHAT IT IS.  A registered file callback, like rdfld and rdtnk: the only
 * reference to 0x1e158 anywhere in the image is the `pea 0x1e158' at
 * 0x1e956, inside the committed simstrt at 0x1e692, where simstrt.c already
 * has it as fileact(2, fname, 0, rdsym, 0).  So the signature comes from
 * the dispatcher -- BOOLEAN f(WORD fh) -- and simstrt.c's own declaration,
 * `EXTERN BOOLEAN rdsym();', settles the name.
 *
 * WHAT IT DOES.  A .SYM file is a two-byte header -- the USER-VARIABLE
 * count then the LABEL count -- followed by (numvar + 1) words of label
 * offsets and (numlbl + numvar) fourteen-byte symbol table entries.  The
 * reader drops the three pieces straight into numlbl/numvar, varofs[] and
 * the block symtab points at, and is true only when all three reads are
 * full length.  Both counts are BYTEs: they are stored with move.b and
 * every arithmetic use of them in the image is a move.b/ext.w pair.
 *
 * THE TWO NAMES ARE TRANSPOSED, and this tree coined both, so the mistake
 * is ours and not Origin's: the shipped binary is stripped and keeps no
 * identifier at all.  numlbl holds the USER-VARIABLE count -- ptokstr.c
 * fills it one variable at a time and stops at 32 with ER_MAXVARS, and
 * varshow.c turns an index below it into register R_USER + i -- while
 * numvar holds the LABEL count, the number of varofs[] entries that are
 * not negative.  wrtsym.c, shwcode.c and varshow.c all read them that way.
 * They are kept as they are because every earlier note, both markdown
 * references and the Ghidra database name these addresses so; the
 * comments here say what they hold.
 *
 * THE ONE NAME COINED HERE.  varofs 0x3914a, the word array read second.
 * Its size here is (numvar + 1), and the lookup at 0xade6 confirms the
 * shape exactly: it walks `for (i = 0; i < numvar + 1; i++)' over the same
 * array looking for the first entry past the offset it was handed, returns
 * i - 1, and when it falls out of the loop prints "Offset %d/%d not found"
 * (0x31cb4) with varofs[numvar] and that offset.  So the entries ARE
 * offsets, one per LABEL plus a closing sentinel, and the caller at
 * 0xb0de adds numlbl to the returned index to reach the matching
 * fourteen-byte symtab entry -- which is also why the user variables come
 * first in the table.  "varofs" collides with nothing in recon/omega and
 * _varofs is seven characters, inside Alcyon's eight-with-underscore limit.
 *
 * PINNING IS NOT REQUIRED.  20 of the object's 82 words are masked by the
 * relocation stream; scanning the whole text for the remaining skeleton
 * finds one address, 0x1e158.  Stronger: resolving the five externals out
 * of the object's own symbol table (_Fread 0x2f7c6, _numlbl 0x392da,
 * _symtab 0x390a4, _varofs 0x3914a, _numvar 0x39276) and patching them into
 * the text makes all 164 bytes equal to the image with nothing masked.
 *
 * FLAGS.  The region's base set plus -K and -P; dropping either leaves 1
 * and 3 mismatched words.
 *   -K   cmpi.w #2,d0 at 0x1e170, not cmp.w.
 *   -P   the second operand of `numlbl + numvar' is promoted in the scratch
 *        register d3 -- move.b 0x39276,d3 / ext.w d3 / add.w d3,d0 at
 *        0x1e1c6 -- and not in d1.  simstrt.c predicted this: it records
 *        that "rdsym at 0x1e158 renders the same sum the same way".
 */
#include "portab.h"
#include "commons.h"
#include "osbind.h"
#include "rdsym.h"

BOOLEAN rdsym(fh)
WORD fh;
{
	WORD len;
	BYTE hdr[2];

	if (Fread(fh, hdr, sizeof(hdr)) != sizeof(hdr))
		return (FALSE);
	numlbl = hdr[0];
	numvar = hdr[1];
	len = (numvar + 1) * 2;
	if (Fread(fh, varofs, len) != len)
		return (FALSE);
	len = (numlbl + numvar) * 14;
	return (Fread(fh, symtab, len) == len);
}
