#include "portab.h"

EXTERN WORD scrhigh();			/* 0x2a01c */
EXTERN WORD scrwide();			/* 0x2a038 */
EXTERN VOID scalexy();			/* 0x2be24 */
EXTERN WORD max();			/* 0x30824 */
EXTERN WORD min();			/* 0x30840 */

EXTERN WORD cliptop;			/* 0x39144 */
EXTERN WORD cliplft;			/* 0x38f86 */
EXTERN WORD clipbot;			/* 0x38f1e */
EXTERN WORD cliprgt;			/* 0x392a8 */

VOID scrfull()
{
	cliptop = cliplft = 0;
	clipbot = scrhigh();
	cliprgt = scrwide();
}

VOID scrrect(y1, x1, y2, x2)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
{
	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	cliptop = max(cliptop, y1);
	cliplft = max(cliplft, x1);
	clipbot = min(clipbot, y2);
	cliprgt = min(cliprgt, x2);
	if (cliptop >= clipbot || cliplft >= cliprgt)
		cliptop = cliplft = clipbot = cliprgt = 0;
}
