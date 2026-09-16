/*
 * SPLANIM.C - one frame of the animated splash screen, at 0x284a6.
 */

#include "portab.h"

EXTERN VOID Tdraw();			/* 0x17208 */

BYTE wavea[10] = { 0x15, 0x15, 0x15, 0x15, 0x14, 0x13, 0x14, 0x15, 0x15, 0x15 };
BYTE waveb[10] = { 0x20, 0x1f, 0x1e, 0x1d, 0x1c, 0x21, 0x1c, 0x1d, 0x1e, 0x1f };
BYTE wavec[4]  = { 0x37, 0x38, 0x39, 0x38 };
BYTE waved[8]  = { 0x3e, 0x3a, 0x3b, 0x3c, 0x3d, 0x3c, 0x3b, 0x3a };
BYTE wavee[8]  = { 0x44, 0x45, 0x46, 0x47, 0x46, 0x45, 0x44, 0x4f };

WORD phasea = 0;
WORD phaseb = 0;
WORD phasec = 0;
WORD phased = 0;

VOID
splanim(step)
BYTE step;
{
	WORD i;

	for (i = 8028; i < 8080; i += 4)
		Tdraw(i, 12000, 1, 10 + (phased & 3));
	Tdraw(8080, 8040, 1, 2 + (phased >> 1));
	Tdraw(8017, 8056, 1, 14 + (phasea >> 1));
	Tdraw(8008, 8032, 1, *(wavea + 3 + phasec));
	Tdraw(8010, 8032, 1, *(wavea + 2 + phasec));
	Tdraw(8012, 8032, 1, *(wavea + 1 + phasec));
	Tdraw(8014, 8032, 1, wavea[phasec]);
	Tdraw(8025, 8048, 1, 22 + (phased >> 2));
	Tdraw(8010, 8080, 1, 26);
	Tdraw(8012, 8080, 1, 26 + (phasea < 2 || phasea > 8 ? 1 : 0));
	Tdraw(8014, 8080, 1, 26 + (phasea < 3 || phasea > 7 ? 1 : 0));
	Tdraw(8016, 8080, 1, 26 + (phasea < 4 || phasea > 6 ? 1 : 0));
	Tdraw(8018, 8080, 1, 26 + (phasea == 5 ? 0 : 1));
	Tdraw(8018, 8096, 1, waveb[phasea]);
	Tdraw(8001, 8056, 1, 33 + (phasea >> 1));
	Tdraw(8020, 8124, 1, phasea < 6 ? 44 - phasea : 34 + phasea);
	Tdraw(8011, 8052, 1, 45 + (phasea >> 1));
	Tdraw(8088, 8092, 1, 50 + (phasea >= 5 ? phasea - 5 : phasea));
	Tdraw(8088, 8080, 1, wavec[phased >> 2]);
	Tdraw(8011, 8116, 1, waved[phased >> 1]);
	Tdraw(8087, 8032, 1, phaseb < 5 ? 63 + phaseb : 71 - phaseb);
	Tdraw(8092, 8032, 1, phaseb < 4 ? 66 - phaseb : 60 + phaseb);
	Tdraw(8006, 8096, 1, wavee[phaseb]);
	Tdraw(8087, 8124, 1, 72 + phasec);
	if (step) {
		if (++phasec >= 7)
			phasec = 0;
		if (++phaseb >= 8)
			phaseb = 0;
		if (++phasea >= 10)
			phasea = 0;
		if (++phased >= 16)
			phased = 0;
	}
}
