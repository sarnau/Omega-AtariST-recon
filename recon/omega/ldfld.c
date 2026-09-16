#include "portab.h"
#include "commons.h"
#include "fileact.h"
#include "fldclr.h"
#include "ldfld.h"
#include "mapset.h"
#include "rdfld.h"

BYTE ldfld(disk, filename)
BYTE disk;
BYTE *filename;
{
	if (disk == 1)
		fileproc(disk, filename, 0, rdfld);
	else if (!fileact(disk, filename, 0, rdfld, (BYTE) -1))
		return (FALSE);
	fldclr();
	currow = curcol = 1;
	mapset(0, 0);
	return ((BYTE) -1);
}
