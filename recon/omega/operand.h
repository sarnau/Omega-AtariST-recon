/*
 * OPERAND.H - what operand.c defines for the other modules.
 */
#ifndef OPERAND_H
#define OPERAND_H

#include "commons.h"
#include "tnkrec.h"

EXTERN WORD opval();			/* 0x18392 -- one p-code operand */
EXTERN VOID opset();			/* 0x18404 -- store one, clamped 0..100 */
EXTERN WORD oplab();			/* 0x1844a -- one p-code label operand */
EXTERN WORD oprel();			/* 0x18504 -- apply one relational operator */
EXTERN BYTE mvcost[];			/* 0x32cf2 -- cycles the body costs a move */
EXTERN BYTE cpuadj[];			/* 0x32cfe -- what the CPU part takes off */
EXTERN BYTE clsred[];			/* 0x32d0a -- damage shift by chassis class */
EXTERN BYTE amphib[];			/* 0x32d14 -- may this body cross water */
EXTERN BYTE distreg[];			/* 0x32d20 */
EXTERN WORD (*optab[])();		/* 0x32d2a -- the opcode handlers, NOPCODE */
EXTERN WORD cpuspd[];			/* 0x32eda -- what each CPU part is worth */
EXTERN BYTE hitreg[];			/* 0x32ef0 -- the five registers a hit damages */
EXTERN WORD simdcol[];			/* 0x32ef6 -- column step per compass point */
EXTERN WORD simdrow[];			/* 0x32f06 -- row step per compass point */
EXTERN BYTE shldsft[];			/* 0x32f16 -- shield shift by weapon */
EXTERN BYTE terrtyp[];			/* 0x32f1e -- terrain code to class */
EXTERN BYTE hitdmg[][8];		/* 0x32f7e -- damage by row and weapon */
EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the running tank's block */
EXTERN BYTE killist[NTANK + 1];	/* 0x36eee -- the dead, in order of death */
EXTERN BYTE *simpc;			/* 0x36efe -- the tank's program counter */
EXTERN WORD simcur;			/* 0x36f02 -- the tank being run, by number */
EXTERN WORD tkclock[NTANK];	/* 0x36f04 -- each tank's interpreter clock */

#endif
