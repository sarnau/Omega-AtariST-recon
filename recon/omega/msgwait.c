#include "portab.h"

EXTERN VOID scrcopy();			/* 0x29e16 -- copy the shown page to the other */
EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN VOID msgbox();			/* 0x23abc -- framed box of up to four lines */
EXTERN VOID kbwait();			/* 0x15792 -- swallow, wait for a stroke, swallow */
EXTERN VOID scrflip();			/* 0x29d6c */

VOID msgwait(line1, line2, line3, line4)
BYTE	*line1;
BYTE	*line2;
BYTE	*line3;
BYTE	*line4;
{
	scrcopy();
	setshow((BYTE) -1);
	msgbox(line1, line2, line3, line4);
	kbwait();
	scrflip();
}
