/*
 * MSINPUT.H - what msinput.c defines for the other modules.
 */
#ifndef MSINPUT_H
#define MSINPUT_H

EXTERN WORD getmous();			/* 0x1c96c -- take a click */
EXTERN BYTE msclick();			/* 0x1c98e -- mouse position; TRUE when the click ends */
EXTERN VOID mspos();			/* 0x1c9a6 */
EXTERN BOOLEAN mouchk();		/* 0x1c9be -- a click is waiting */
EXTERN WORD kbstat();			/* 0x1c9cc -- a key is waiting */
EXTERN WORD kbget();			/* 0x1c9da -- take a key */
EXTERN WORD joychk();			/* 0x1c9e8 -- joystick, a stub */

#endif
