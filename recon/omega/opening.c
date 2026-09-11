#include "portab.h"

EXTERN LONG timrd();
EXTERN VOID credits();
EXTERN BOOLEAN kbchk();
EXTERN VOID splash();
EXTERN VOID abtwait();

VOID opening()
{
	LONG	quitat;

	quitat = timrd() + 720;
	credits();
	if (!kbchk())
		splash(quitat);
	abtwait();
}
