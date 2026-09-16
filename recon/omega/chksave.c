/*
 * CHKSAVE.C - the "save changes?" guard, at 0x2c910..0x2c996 (134 bytes).
 *
 * Called by authscr.c and menucmd.c before anything that would lose the
 * design or capsule in memory.  If one is loaded (prtkind) and modified
 * (edchg), savechg() asks: Cancel answers FALSE, Yes saves it through
 * newsim() or capsave() by prtkind, No falls through.
 *
 * NAMES.  chksave is menucmd.c's coinage, kept.  savechg is savechg.c's (a
 * WORD there; the ext.w after the call is the (BYTE) cast), capsave
 * dsnprnt.c's, newsim newsim.c's, getname path.c's.
 *
 * FLAGS: c068 -s -Z (the case-0 compare is cmp #0, not tst); c168 the group
 * baseline; as68 -j -k -q -r -m -c (the case bodies keep word branches).
 */
#include "portab.h"

EXTERN VOID getname();			/* 0x2ef2e */
EXTERN WORD savechg();			/* 0x154d0 */
EXTERN VOID newsim();			/* 0x2c8c2 */
EXTERN VOID capsave();			/* 0x9a02 */

EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN WORD prtkind;			/* 0x38f8e */
EXTERN BYTE edchg;			/* 0x390ba */

BOOLEAN chksave()
{
	BYTE name[80];

	getname(simname, name);
	if (prtkind && edchg) {
		switch ((BYTE) savechg(name)) {
		case 0:
			return (FALSE);
		case 1:
			switch (prtkind) {
			case 1:
				newsim();
				break;
			case 2:
				capsave();
				break;
			}
			break;
		}
	}
	return ((BYTE) -1);
}
