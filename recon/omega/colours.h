/*
 * COLOURS.H - ALWAYS.TLB's palette, which every screen keeps.
 *
 * fillrec() takes a colour as a plane mask, so the index is the colour;
 * CLR_XOR makes it exclusive-or the planes instead of setting them.
 */
#ifndef COLOURS_H
#define COLOURS_H

#define CLR_BLACK	0
#define CLR_WHITE	1
#define CLR_RED		2	/* dark red */
#define CLR_LTRED	3
#define CLR_YELLOW	4
#define CLR_LTGREEN	5
#define CLR_BLUE	6
#define CLR_DKBLUE	7
#define CLR_DKGREY	8
#define CLR_GREY	9
#define CLR_MAGENTA	10
#define CLR_GOLD	11
#define CLR_GREEN	12
#define CLR_TEAL	13	/* the buttons' face */
#define CLR_PURPLE	14
#define CLR_CYAN	15
#define CLR_XOR		0x80
#define CLR_INVERT	(CLR_XOR | CLR_WHITE)	/* the XOR highlight */

#endif
