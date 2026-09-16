/*
 * SLIDER.H - a scroll bar, a view of a 32-byte dialog item.
 *
 * Only the fields the slider modules touch are named; the rest is padding
 * of the right width.  sldhit.c and slddrag.c divide a pointer difference
 * by the 32 bytes to get the bar's item number.
 */
#ifndef SLIDER_H
#define SLIDER_H

typedef struct {
	WORD	sl_pad0;
	WORD	sl_pad2;
	WORD	(*sl_func)();		/* run when the value changes, may be NULL */
	WORD	*sl_val;			/* the value the bar shows */
	WORD	sl_pad12;
	WORD	sl_pad14;
	WORD	sl_y;				/* logical corner: y */
	WORD	sl_x;				/* logical corner: x */
	WORD	sl_pad20;
	WORD	sl_len;				/* how far the trough runs */
	WORD	sl_max;				/* one past the largest legal value */
	WORD	sl_pad26;
	BYTE	sl_flags;			/* 0x40: the bar runs across, not down */
	BYTE	sl_pad29;
	WORD	sl_pad30;
} SLIDE;

#endif
