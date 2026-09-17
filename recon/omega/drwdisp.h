/*
 * DRWDISP.H - what drwdisp.c defines for the other modules.
 */
#ifndef DRWDISP_H
#define DRWDISP_H

EXTERN VOID drwdisp();			/* 0x2167c -- repaint the current display */
EXTERN BYTE simsim[];			/* 0x338fe */
EXTERN BYTE simin[];			/* 0x3390a */
EXTERN BYTE simprog[];			/* 0x3390e */
EXTERN BYTE simeval[];			/* 0x33918 */

#endif
