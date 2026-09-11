#include "portab.h"

EXTERN VOID fileproc();
EXTERN BOOLEAN fileact();
EXTERN BYTE rdfld();
EXTERN VOID fldclr();
EXTERN VOID setpos();

EXTERN BYTE viewx;
EXTERN BYTE viewy;

BYTE ldfld(disk, filename)
BYTE disk;
BYTE *filename;
{
	if (disk == 1)
		fileproc(disk, filename, 0, rdfld);
	else if (!fileact(disk, filename, 0, rdfld, (BYTE) -1))
		return (FALSE);
	fldclr();
	viewy = viewx = 1;
	setpos(0, 0);
	return ((BYTE) -1);
}
