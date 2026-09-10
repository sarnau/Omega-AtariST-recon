#include "portab.h"

EXTERN LONG _bios();
EXTERN VOID idle_tick();

VOID kbd_init()
{
}

VOID kbd_term()
{
}

WORD kbd_stat()
{
	idle_tick();
	return ((WORD) (_bios(1, 2) & 0xffL));
}
