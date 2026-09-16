/*
 * SIMSET.H - what simset.c defines for the other modules.
 */
#ifndef SIMSET_H
#define SIMSET_H

#include "roster.h"

EXTERN WORD simset();			/* 0x24baa */
EXTERN LIST lists[3];			/* 0x348ea -- the three list panels */
EXTERN BYTE panes[];			/* 0x34914 -- {2, 1, 0}: pane -> list */
EXTERN WORD curteam;			/* 0x36fb4 -- the team being edited */
EXTERN WORD curfld;			/* 0x36fb6 -- 9..11 */
EXTERN WORD othtop;			/* 0x36fb8 -- first entry the Other Tanks panel shows */
EXTERN WORD dstteam;			/* 0x36fba -- where the action button moves a tank to */

#endif
