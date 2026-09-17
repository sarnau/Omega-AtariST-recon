/*
 * EDSHOW.H - what edshow.c defines for the other modules.
 */
#ifndef EDSHOW_H
#define EDSHOW_H

EXTERN VOID edblink();			/* 0x11670 -- cursor blink on/off for the current window */
EXTERN VOID edinvsl();			/* 0x116a2 */
EXTERN VOID edcursw();			/* 0x11706 */
EXTERN VOID EdShowPnt();		/* 0x11784 -- scroll the point into view */
EXTERN VOID edwrap();			/* 0x11848 -- re-wrap the paragraph */
EXTERN VOID eddelsl();			/* 0x11a7e -- delete the selection, if any */
EXTERN VOID edfmt();			/* 0x11aba */

#endif
