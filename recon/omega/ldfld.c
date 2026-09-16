#include "portab.h"

EXTERN VOID fileproc();			/* 0x2cc86 */
EXTERN BOOLEAN fileact();			/* 0x2caec */
EXTERN BYTE rdfld();			/* 0x21d3e */
EXTERN VOID fldclr();			/* 0x2041a */
EXTERN VOID mapset();			/* 0x21d16 */

EXTERN BYTE curcol;			/* 0x39142 */
EXTERN BYTE currow;			/* 0x390e2 */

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
