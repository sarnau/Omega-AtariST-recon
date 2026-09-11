/*
 * DRWSHOW.C - present the finished frame, at 0x2044a.
 */
#include "portab.h"

EXTERN BYTE scrback();			/* 0x29f0c */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID setshow();			/* 0x29eca */

VOID drwshow()
{
	if (!scrback()) {
		scrflip();
		setshow((BYTE) -1);
	}
}
