#include "portab.h"
#include "dokey.h"
#include "kbwait.h"
#include "menu.h"
#include "msgbox.h"
#include "scrcopy.h"
#include "scrflip.h"

VOID dokey(key)
WORD	key;
{
	if (key == DSK_ABOUT) {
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
