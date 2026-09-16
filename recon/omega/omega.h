/*
 * OMEGA.H - what omega.c defines for the other modules.
 */
#ifndef OMEGA_H
#define OMEGA_H

#include "user.h"

EXTERN WORD main();			/* 0x2c536 */
EXTERN BYTE *clrtab[];			/* 0x357a2 */
EXTERN USRREC usrrec;			/* 0x357ce */
EXTERN BYTE alwmap[];			/* 0x357e2 */
EXTERN BYTE tmapa[];			/* 0x357f2 */
EXTERN BYTE tmapb[];			/* 0x35802 */
EXTERN BYTE credmap[];			/* 0x35812 */
EXTERN BYTE splmap[];			/* 0x35822 */
EXTERN BYTE drvnum;			/* 0x35832 */

#endif
