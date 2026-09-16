#include "portab.h"
#include "kbd.h"
#include "osbind.h"
#include "sndidle.h"
#include "tosdefs.h"

VOID kbd_init()
{
}

VOID kbd_term()
{
}

WORD kbd_stat()
{
	idle_tick();
	return ((WORD) (Bconstat(CON) & 0xffL));
}
