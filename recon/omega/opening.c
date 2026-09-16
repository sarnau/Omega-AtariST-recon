#include "portab.h"

EXTERN LONG timrd();			/* 0x2b094 */
EXTERN VOID credits();			/* 0x2843e */
EXTERN BOOLEAN kbchk();			/* 0x15732 */
EXTERN VOID splash();			/* 0x28a38 */
EXTERN VOID abtwait();			/* 0x1575a */

VOID opening()
{
	LONG	quitat;

	quitat = timrd() + 720;
	credits();
	if (!kbchk())
		splash(quitat);
	abtwait();
}
