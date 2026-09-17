/*
 * SCRSAVE.H - what scrsave.c defines for the other modules.
 */
#ifndef SCRSAVE_H
#define SCRSAVE_H

EXTERN VOID savrect();			/* 0x2c492 */
EXTERN VOID resrect();			/* 0x2c4c2 */
EXTERN WORD stuba();			/* 0x2c4f2 */
EXTERN VOID stubn();			/* 0x2c4fe */
EXTERN WORD stubb();			/* 0x2c506 */
EXTERN WORD stubc();			/* 0x2c512 -- return (0); */
EXTERN WORD stubcl();			/* 0x2c51e */

#endif
