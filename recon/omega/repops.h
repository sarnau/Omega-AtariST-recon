/*
 * REPOPS.H - what repops.c defines for the other modules.
 */
#ifndef REPOPS_H
#define REPOPS_H

EXTERN VOID reparmr();			/* 0x1b118 */
EXTERN VOID repintl();			/* 0x1b12c */
EXTERN VOID repscan();			/* 0x1b140 */
EXTERN VOID reptred();			/* 0x1b154 */
EXTERN VOID repweap();			/* 0x1b168 */
EXTERN VOID opret();			/* 0x1b17c -- RESUME inside a DO body */

#endif
