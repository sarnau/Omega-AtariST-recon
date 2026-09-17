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
#include "commons.h"
#include "edinsdel.h"
#include "osbind.h"
#include "wrtdsn.h"

BOOLEAN wrtdsn(fh)
WORD fh;
{
	return (Fwrite(fh, cybdsgn.cybname, sizeof(cybdsgn.cybname))
		    == sizeof(cybdsgn.cybname)
		&& Fwrite(fh, cybdsgn.cybpart, sizeof(cybdsgn.cybpart))
		    == sizeof(cybdsgn.cybpart)
		&& Fwrite(fh, cybdsgn.cybspcl, sizeof(cybdsgn.cybspcl))
		    == sizeof(cybdsgn.cybspcl)
		&& Fwrite(fh, cybdsgn.cybpass, sizeof(cybdsgn.cybpass))
		    == sizeof(cybdsgn.cybpass)
		&& wrtsrc(fh));
}
