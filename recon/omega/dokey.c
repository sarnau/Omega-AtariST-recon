#include "portab.h"

EXTERN VOID scrcopy();			/* 0x29e16 -- copy the shown page to the other */
EXTERN VOID msgbox();			/* 0x23abc -- framed box of up to four lines */
EXTERN VOID kbwait();			/* 0x15792 -- swallow, wait for a stroke, swallow */
EXTERN VOID scrflip();			/* 0x29d6c */

VOID dokey(key)
WORD	key;
{
	if (key == 1) {
		scrcopy();
		msgbox("      O M E G A    1.3", "Copyright 1989 by",
			"Stuart B. Marks", "All Rights Reserved");
		kbwait();
		msgbox("Adapted for the", "Atari ST",
			"by", "MicroMagic");
		kbwait();
		scrflip();
	}
}
