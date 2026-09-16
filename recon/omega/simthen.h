/*
 * SIMTHEN.H - what simthen.c defines for the other modules.
 */
#ifndef SIMTHEN_H
#define SIMTHEN_H

EXTERN VOID simthen();			/* 0x19bcc -- take the THEN branch, or skip it */
EXTERN VOID facing();			/* 0x19be8 */
EXTERN VOID nfacing();			/* 0x19c4a */
EXTERN VOID alignsc();			/* 0x19cac */
EXTERN VOID alyact();			/* 0x19ce0 */
EXTERN VOID alyinac();			/* 0x19d90 */
EXTERN VOID ehqfnd();			/* 0x19e40 */
EXTERN VOID ehqnear();			/* 0x19e62 */
EXTERN VOID ehqnfnd();			/* 0x19ea2 */
EXTERN VOID ehqbeyd();			/* 0x19ec8 */
EXTERN VOID facehq();			/* 0x19f0a */
EXTERN VOID facenm();			/* 0x19f3e */
EXTERN VOID facexy();			/* 0x19f72 */
EXTERN VOID hasfuel();			/* 0x19f98 */
EXTERN VOID haskit();			/* 0x19fb4 */
EXTERN VOID nalign();			/* 0x19fd6 */
EXTERN VOID nfacehq();			/* 0x1a00a */
EXTERN VOID nfacenm();			/* 0x1a03e */
EXTERN VOID nfacexy();			/* 0x1a072 */
EXTERN VOID nofuel();			/* 0x1a098 */
EXTERN VOID nokit();			/* 0x1a0b4 */
EXTERN VOID notobst();			/* 0x1a0da */
EXTERN VOID remunav();			/* 0x1a106 */
EXTERN VOID notscan();			/* 0x1a12c */

#endif
