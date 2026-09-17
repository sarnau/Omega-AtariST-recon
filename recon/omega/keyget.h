/*
 * KEYGET.H - what keyget.c defines for the other modules.
 */
#ifndef KEYGET_H
#define KEYGET_H

/*
 * keyget()'s codes above ASCII, for keys that have none.  The numeric
 * keypad's digits read as K_SPECIAL plus a compass direction, clockwise from
 * north-east (keypad 9, + 1) to north (keypad 8, + 8), and keypad 5, the
 * centre, is K_SPECIAL itself.  An arrow key gives the same code as the
 * keypad digit that points its way.
 */
#define K_SPECIAL	256
#define K_KP5		256		/* keypad 5 */
#define K_KP9		257		/* keypad 9 */
#define K_RIGHT		258		/* Right arrow, or keypad 6 */
#define K_KP3		259		/* keypad 3 */
#define K_DOWN		260		/* Down arrow, or keypad 2 */
#define K_KP1		261		/* keypad 1 */
#define K_LEFT		262		/* Left arrow, or keypad 4 */
#define K_KP7		263		/* keypad 7 */
#define K_UP		264		/* Up arrow, or keypad 8 */
#define K_KP0		265		/* keypad 0 */
#define K_DELETE	266		/* Delete (ASCII DEL) */
#define K_F1		272		/* F1..F10 are K_F(1)..K_F(10) */
#define K_F(n)		(K_F1 - 1 + (n))

EXTERN WORD keyget();			/* 0x2bcb0 -- wait for a stroke and translate it */
EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */

#endif
