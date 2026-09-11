#include "portab.h"

EXTERN VOID Tsetmap();
EXTERN VOID TLoad();
EXTERN VOID setshow();
EXTERN VOID Tdraw();
EXTERN VOID TPallette();
EXTERN VOID Tfree();

EXTERN BYTE credmap[];

VOID credits()
{
	Tsetmap(credmap);
	TLoad(0, "credits", 0);
	setshow(0);
	Tdraw(8000, 8000, 0, 1);
	TPallette(0, 0, (BYTE)-1, 0);
	Tfree(0);
}
