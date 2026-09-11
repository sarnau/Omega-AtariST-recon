#include "portab.h"

EXTERN BYTE scrback();			/* 0x29f0c */
EXTERN VOID scrcopy();			/* 0x29e16 */
EXTERN VOID setshow();			/* 0x29eca */

VOID drwbeg()
{
	if (scrback()) {
		scrcopy();
		setshow(0);
	}
}
