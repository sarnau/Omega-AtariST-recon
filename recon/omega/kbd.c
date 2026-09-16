#include "portab.h"
#include "osbind.h"

EXTERN VOID idle_tick();			/* 0x15dd0 */

VOID kbd_init()
{
}

VOID kbd_term()
{
}

WORD kbd_stat()
{
	idle_tick();
	return ((WORD) (Bconstat(2) & 0xffL));
}
