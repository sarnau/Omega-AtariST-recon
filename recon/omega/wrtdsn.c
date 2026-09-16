/*
 * WRTDSN.C - the .DSN write callback, at 0x2c822.
 *
 * The sibling of wrtsim(): a file callback that writes a cybertank design as
 * four fixed-length header records followed by the AI source text.  The four
 * lengths are checked against themselves, so each count appears twice, and
 * the whole thing is one && chain -- a short-circuit failure leaves the false
 * in d0 and falls straight through to the sne/and #1 that materialises the
 * BOOLEAN.  The last term is a call used directly as a truth value, so it
 * gets no tst.w of its own; the callee's flags are used as they stand.
 *
 * This module needs -K.  A computed value compared against an immediate is
 * cmpi here, not cmp with an immediate source: OMEGA.PRG has 768 cmp.w #imm,Dn
 * against 136 cmpi.w #imm,Dn (word-aligned scan of the whole 199568-byte text
 * for 0c40-0c47 and b07c/b27c/..., so both shapes were counted), and all four
 * sites in this function are the cmpi form.
 */
#include "portab.h"

EXTERN WORD Fwrite();			/* 0x2f7e8 */
EXTERN BOOLEAN wrtsrc();			/* 0x100a8 */

EXTERN BYTE cybname[];			/* 0x38f66 */
EXTERN BYTE cybpart[];			/* 0x38f6f */
EXTERN BYTE cybspcl[];			/* 0x38f74 */
EXTERN BYTE cybpass[];			/* 0x38f7d */

BOOLEAN wrtdsn(fh)
WORD fh;
{
	return (Fwrite(fh, cybname, 9) == 9
		&& Fwrite(fh, cybpart, 5) == 5
		&& Fwrite(fh, cybspcl, 9) == 9
		&& Fwrite(fh, cybpass, 9) == 9
		&& wrtsrc(fh));
}
