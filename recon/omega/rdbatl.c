#include "portab.h"

EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN VOID optinit();			/* 0x2026a -- reset the display options */
EXTERN BOOLEAN rdstat();		/* 0x1fffc -- read the 48-byte status record */
EXTERN VOID seltank();			/* 0x211ca -- make this tank the followed one */

/*
 * The cybertank record, 170 bytes.  INVGet (0x2cdde) reads register n as
 * tr_reg[n], so the register file is the byte array at offset 70; tr_pc and
 * the eight tr_seg entries are the pointers into tr_mem that the save file
 * holds as offsets.
 */
struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per choice */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_pad[2];		/* 68 */
	BYTE	tr_reg[98];		/* 70 -- INVGet's register file */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

EXTERN LONG mempool;			/* 0x390b2 -- the 15376-byte Malloc pool */
EXTERN struct tnkrec *tnkptr[];		/* 0x39230 -- each tank's block */
EXTERN struct tnkrec *tnkend[];		/* 0x39234 -- and the byte past it */
EXTERN BYTE numtank;			/* 0x38f90 -- entries in the roster */
EXTERN BYTE simcpu[272];		/* 0x38f90 -- the simulation image */
EXTERN BYTE fldmap[][64];		/* 0x39f0e -- the 64x64 battlefield */
EXTERN WORD batltot;			/* 0x39140 -- battles in the run */
EXTERN WORD batlcur;			/* 0x39134 -- the battle now under way */
EXTERN BYTE savclr;			/* 0x36f34 -- the clearance the file was cut at */

BYTE rdbatl(fh)
WORD fh;
{
	WORD size;
	WORD i;
	BYTE t;
	BYTE tail[4];

	tnkptr[0] = (struct tnkrec *) (mempool + 1024);
	optinit();
	if (Fread(fh, simcpu, sizeof(simcpu)) != sizeof(simcpu))
		return (FALSE);
	if (Fread(fh, fldmap, 4096) != 4096)
		return (FALSE);
	if (!rdstat(fh))
		return (FALSE);
	t = 0;
	while (t < numtank) {
		if (Fread(fh, &size, 2) != 2)
			return (FALSE);
		tnkend[t] = (struct tnkrec *) ((BYTE *) tnkptr[t] + size);
		tnkend[t] = (struct tnkrec *) (((LONG) tnkend[t] + 1) & -2);
		if (Fread(fh, tnkptr[t], sizeof(struct tnkrec))
			!= sizeof(struct tnkrec))
			return (FALSE);
		tnkptr[t]->tr_pc = tnkptr[t]->tr_mem + tnkptr[t]->tr_pc;
		i = 0;
		while (i < 8) {
			tnkptr[t]->tr_seg[i] = tnkptr[t]->tr_mem + tnkptr[t]->tr_seg[i];
			i++;
		}
		t++;
	}
	if (Fread(fh, tail, 4) != 4)
		return (FALSE);
	seltank(tail[0], 0);
	batltot = tail[1];
	batlcur = tail[2];
	savclr = tail[3];
	return ((BYTE) -1);
}
