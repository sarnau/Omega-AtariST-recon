/*
 * Two answers that never change, at 0x1d92e and 0x1d93a, twelve bytes each.
 *
 * curpane() reports which of a screen's list panes the keyboard is on, and
 * always answers -1, "none".  Its five call sites are all keystroke arms:
 * dlgkey (0x25b5c) switches on it with a case 0 and a case 2, listkey
 * (0x26dd2) rejects anything above 2 and then indexes teamsel's {2,1,0}
 * pane table with it, the two identical list handlers at 0xe1b2 and 0x150c8
 * let Return select only while it is zero, and the handler at 0x8346 takes
 * seven rows when it is zero and five otherwise.
 *
 * tnkinfo() is the dialog item-8 callback that teamsel.c, simset.c and
 * prnask.c pass to dlgadd beside dlgnul; it answers 0, "nothing drawn".
 * The name is theirs, read out of those three files.
 */
#include "portab.h"
#include "curpane.h"

WORD curpane()
{
	return (-1);
}

WORD tnkinfo()
{
	return (0);
}
