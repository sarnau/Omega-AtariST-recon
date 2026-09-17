#include "portab.h"
#include "credits.h"
#include "kbwait.h"
#include "opening.h"
#include "splash.h"
#include "timrd.h"

VOID opening()
{
	LONG	quitat;

	quitat = timrd() + 720;
	credits();
	if (!kbchk())
		splash(quitat);
	abtwait();
}
