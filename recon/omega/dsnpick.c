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
 * Items", which parts[5] is: spitem == parts + 5 * 76) a row is a checkbox:
 * crdleft moves by spitem.pt_cost[idx], cybspcl[idx] takes the box's state,
 * and every row's price is redrawn, red when crdleft cannot pay for it
 * and the box is off.  Either way crdline (0xaa9c) redraws the credit line.
 *
 * FLAGS: c068 -s; c168 -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O
 * -R -I -@idxreg -@idxchar -@memarra -@right -Q -@idxnest -@bopidx -@leftmd
 * -M -W -@idx2dm -@rightnr -@cvtbop -@vextop; as68 -j -k -q -r -m -g;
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

typedef struct {
	LONG	pt_title;			/* 0  "Tank Class", "Special Items" */
	LONG	pt_abbr;			/* 4  the one-line caption */
	BYTE	pt_cnt;				/* 8  live entries in pt_name and pt_cost */
	BYTE	pt_pad9;
	LONG	pt_name[11];		/* 10 "None", "Cougar X", ... */
	WORD	pt_cost[11];		/* 54 what each one costs in credits */
} PART;

EXTERN VOID crdline();			/* 0xaa9c -- the design's credit line */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID dlgeach();			/* 0xd906 */
EXTERN BOOLEAN DLGet();			/* 0xd95e */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN PART parts[];			/* 0x31340 -- the five required choices */
EXTERN PART spitem;				/* 0x314bc -- "Special Items" */
EXTERN WORD crdleft;				/* 0x3677e -- credits left for the design */
EXTERN BYTE cybpart[];			/* 0x38f6f -- the design's five choices */
EXTERN BYTE cybspcl[];			/* 0x38f74 -- its nine special-item flags */
EXTERN BYTE edchg;				/* 0x390ba -- the design is modified */

VOID costshw();

VOID
dsnpick(idx)
WORD idx;
{
	WORD i;
	WORD sel;

	idx = idx - 8;
	for (i = 0; i < 6; i++)
		if (DLGet(i, 16))
			sel = i;
	if (sel != 5) {
		if (cybpart[sel] == idx) {
			return;
		}
		if (crdleft < 0 && cybpart[sel])
			costshw(sel, cybpart[sel], (BYTE) -1);
		crdleft = crdleft + parts[sel].pt_cost[cybpart[sel]] - parts[sel].pt_cost[idx];
		cybpart[sel] = idx;
		edchg = -1;
	} else {
		if (DLGet(idx + 7 + 1, 18))
			crdleft = crdleft - spitem.pt_cost[idx];
		else
			crdleft = crdleft + spitem.pt_cost[idx];
		cybspcl[idx] = DLGet(idx + 7 + 1, 18);
		edchg = -1;
		DLItem(7, 17);
		DLItem(7, 24);
		for (i = 0; i < parts[sel].pt_cnt; i++)
			costshw(sel, i, crdleft - parts[sel].pt_cost[i] < 0 && !DLGet(7 + i + 1, 18));
		dlgeach(8, 7 + parts[sel].pt_cnt, 25);
	}
	crdline();
}

VOID
costshw(sel, row, over)
WORD sel;
WORD row;
BYTE over;
{
	DLItem(8 + row, over ? 16 : 24);
	prntat(8031 + 4 * row, 8064, over ? 25 : 16, "%4d", parts[sel].pt_cost[row]);
}
