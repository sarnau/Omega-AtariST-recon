#include "portab.h"

EXTERN VOID fileproc();
EXTERN BOOLEAN fileact();
EXTERN BYTE rdfld();
EXTERN VOID fldclr();
EXTERN VOID mapset();

EXTERN BYTE curcol;
EXTERN BYTE currow;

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
