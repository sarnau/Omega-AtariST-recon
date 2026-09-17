/*
 * DSNPICK.C - the design screen's part picker, at 0x0aae2..0x0ade6 (772 bytes).
 *
 *   0x0aae2  dsnpick  640  di_call of the part rows (dialog items 8..)
 *   0x0ad62  costshw  132  draw one row's price, red when unaffordable
 *
 * DSNPICK is the di_call the design screen installs on eleven rows
 * (pea 0xaae2 at 0xa39e..0xa4e2, dlgadd tag 34).  Items 0..5 are the six
 * category tabs; the one DLGet(i, 16) reports set is the open category.
 * For parts[0..4] a row picks cybpart[sel] (a no-op on the current pick),
 * repaints the old pick's price when overspent, moves crdleft by the
 * price difference and marks the design changed.  For category 5 ("Special
 * Items", parts[5]) a row is a checkbox:
 * crdleft moves by parts[5].pt_cost[idx], cybspcl[idx] takes the box's state,
 * and every row's price is redrawn, red when crdleft cannot pay for it
 * and the box is off.  Either way crdline (0xaa9c) redraws the credit line.
 *
 * FLAGS: c068 -s; c168 -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O
 * -R -I -@idxreg -@idxchar -@memarra -@right -Q -@idxnest -@bopidx -@leftmd
 * -M -W -@idx2dm -@rightnr -@cvtbop -@vextop -@memchr -9 -@fold1 (cybdsgn,
 * parts[5]); as68 -j -k -q -r -m -g;
 * optimize -r -x -a.  -@idx2dm and -@cvtbop are NEW.
 * NAMES: dsnpick, crdline, crdleft, cybpart, cybspcl are chasscr.c's.
 * COINED: costshw (0xad62), called also from 0xa8bc and 0xaa3c.
 *
 * BOUNDARY at 0x0ade6, a flag conflict: this file needs -@right, and pcvar.c
 * above cannot take it (`i < numvar + 1' would load its right side first).
 * costshw is also called from 0xa8bc and 0xaa3c, so this file most likely
 * continues the chassis screen's file below.
 *
 * -@IDX2DM and -@CVTBOP are new.  -@idx2dm parks a member array's address
 * in a data register before adding a plain column (t[i].m[j], at 0xabb0,
 * 0xaca6, 0xad8a -- the byte shape is found only in 0xa7b4..0xad98);
 * -@cvtbop is -@cvtchar for arithmetic binops only, so `7 + pt_cnt' widens
 * late while `i < pt_cnt' widens at the load.  Replayed against every
 * committed module with each flag forced on, they change none.
 */
#include "portab.h"
#include "chasscr.h"
#include "commons.h"
#include "coords.h"
#include "design.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "dsgscr.h"
#include "dsnpage.h"
#include "dsnpick.h"
#include "prntat.h"

VOID
dsnpick(idx)
WORD idx;
{
	WORD i;
	WORD sel;

	idx = idx - CH_ROW;
	for (i = 0; i < 6; i++)
		if (DLGet(i, DS_DISABLED))
			sel = i;
	if (sel != 5) {
		if (cybdsgn.cybpart[sel] == idx) {
			return;
		}
		if (crdleft < 0 && cybdsgn.cybpart[sel])
			costshw(sel, cybdsgn.cybpart[sel], (BYTE) -1);
		crdleft = crdleft + parts[sel].pt_cost[cybdsgn.cybpart[sel]] - parts[sel].pt_cost[idx];
		cybdsgn.cybpart[sel] = idx;
		edchg = -1;
	} else {
		if (DLGet(idx + CH_GROUP + 1, DS_ON))
			crdleft = crdleft - parts[PART_SPECIAL].pt_cost[idx];
		else
			crdleft = crdleft + parts[PART_SPECIAL].pt_cost[idx];
		cybdsgn.cybspcl[idx] = DLGet(idx + CH_GROUP + 1, DS_ON);
		edchg = -1;
		DLItem(CH_GROUP, DS_HIDDEN);
		DLItem(CH_GROUP, DC_DISABLED);
		for (i = 0; i < parts[sel].pt_cnt; i++)
			costshw(sel, i, crdleft - parts[sel].pt_cost[i] < 0
			    && !DLGet(CH_GROUP + i + 1, DS_ON));
		dlgeach(CH_ROW, CH_GROUP + parts[sel].pt_cnt, DC_HIDDEN);
	}
	crdline();
}

VOID
costshw(sel, row, over)
WORD sel;
WORD row;
BYTE over;
{
	DLItem(CH_ROW + row, over ? DS_DISABLED : DC_DISABLED);
	prntat(AT(31) + CHR * row, AT(64), over ? INK_DIMMED : INK_TEXT, "%4d",
	    parts[sel].pt_cost[row]);
}
