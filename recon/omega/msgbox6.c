#include "portab.h"

EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID pnltitl();			/* 0x2389e */
EXTERN VOID Tmouse();			/* 0x17970 */

VOID msgbox6(s1, s2, s3, s4, s5, s6)
BYTE *s1;
BYTE *s2;
BYTE *s3;
BYTE *s4;
BYTE *s5;
BYTE *s6;
{
	Tdraw(11990, 12000, 0, 40);
	if (s1)
		pnltitl(11976, 11952, 96, s1);
	if (s2)
		pnltitl(11981, 11952, 96, s2);
	if (s3)
		pnltitl(11986, 11952, 96, s3);
	if (s4)
		pnltitl(11991, 11952, 96, s4);
	if (s5)
		pnltitl(11996, 11952, 96, s5);
	if (s6)
		pnltitl(12001, 11952, 96, s6);
	Tmouse(0, 4);
}
