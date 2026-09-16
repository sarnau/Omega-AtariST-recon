/*
 * DRWSHOW.C - present the finished frame, at 0x2044a.
 */
#include "portab.h"
#include "drwshow.h"
#include "scrback.h"
#include "scrdiss.h"
#include "scrflip.h"

VOID drwshow()
{
	if (!scrback()) {
		scrflip();
		setshow((BYTE) -1);
	}
}
