#include "portab.h"

EXTERN LONG trap13();			/* 0x00054 -- crunts1.s: BIOS, trap #13 */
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
	return ((WORD) (trap13(1, 2) & 0xffL));
}
