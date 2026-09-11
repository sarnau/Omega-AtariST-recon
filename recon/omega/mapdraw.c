/*
 * MAPDRAW.C - repaint the whole tactical map of the battle screen, at
 * 0x21dee.
 *
 * One function, 422 bytes, one link a6 frame and no tail gap; it ends at
 * drwblip's frame at 0x21f94.  This is the screen whose banner the binary
 * spells out: "OSICOM I Orbital" at 0x3392a and "Satellite  Relay" at
 * 0x3393c -- two spaces in the second, and Alcyon pools no literals, so the
 * two prntat() calls are two literals in the source.
 *
 * It clears the panel, writes the two banner lines, then walks fldmap row by
 * row and paints all 4096 squares in their terrain colour -- terrcol indexed
 * by the low seven bits, with the "a tank stands here" bit 7 masked off.
 * mapcell() at 0x22126 is not called and not inlined: mapcell decides between
 * terrain and tank colour, this function paints terrain only, and the tanks
 * come back on their own.  That is what the tail is for.  Clearing blinktm
 * and blink makes the next mapblnk() (0x22066) fire immediately -- its first
 * test is timrd() < blinktm -- and mapblnk paints every tank's blip.
 *
 * The sweep is paced: t is set one 75 Hz tick ahead, and at the end of each
 * row the loop spins on timrd() until the tick arrives, calling idle_tick()
 * (0x15dd0, the same one kbd.c declares) so the mouse VBL and the sound keep
 * running.  64 rows, so the map wipes in a little under a second.
 *
 * The frame box: optchk(1) is the bit of the option word at 0x39278 that
 * restricts what the player may see to the 9x9 scanner window -- the visibility
 * predicate at 0x20730 is `!optchk(1) && inview(y, x)', so when the bit is
 * set fldvis is false everywhere and only a clear bit lets inview decide.
 * A clear bit means the whole map is honest, so a colour 4 outline is drawn around the
 * window the other displays follow, clipped to the map rectangle
 * (8021, 8012)..(8085, 8076) and the clip released afterwards.  vwtop()
 * (0x204b0) and vwleft() (0x20490) are the window's top row and left column,
 * each max(n - 4, -3) of the followed tank's row (0x390e2) and column
 * (0x39142); inview() at 0x203b4 is built out of the same two.
 *
 * Three callers: 0x1a00, 0x8b1a and 0x21742.
 *
 * The map origin is (8021, 8012) in fillrec()'s space, one logical unit to a
 * square, as mapcell.c records; the three-way 8021 + y + 1 stays three adds
 * because the source writes it that way.
 *
 * Flags: the baseline plus c068 -c (two chars in one byte each, at the odd
 * frame offsets -9 and -10) and c168 -@idx2d and -X.  -X is the call result
 * moved to a second data register instead of pushed and popped, for
 * 8020 + vwtop().  -@idx2d needed one more site in c168 than mapcell did --
 * see the report.
 */
#include "portab.h"

EXTERN VOID fillrec();			/* 0x29626 -- fill a rectangle */
EXTERN VOID prntat();			/* 0x15ba8 -- printf at a logical position */
EXTERN LONG timrd();			/* 0x2b094 -- 75 Hz tick count */
EXTERN VOID idle_tick();		/* 0x15dd0 -- run the idle timer once */
EXTERN WORD optchk();			/* 0x202ac -- is this option bit set */
EXTERN WORD vwtop();			/* 0x204b0 -- scanner window's top row */
EXTERN WORD vwleft();			/* 0x20490 -- scanner window's left column */
EXTERN VOID scrclip();			/* 0x2c2ba -- set the clipping rectangle */
EXTERN VOID drawbox();			/* 0x23e18 -- draw a rectangle outline */
EXTERN VOID scrfull();			/* 0x2c38e -- clip to the whole screen */

EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */
EXTERN BYTE terrcol[];			/* 0x337f6 -- terrain code to colour */
EXTERN LONG blinktm;			/* 0x36f3c -- next tick the flasher flips */
EXTERN BYTE blink;			/* 0x36f3a -- the flasher's phase */

VOID mapdraw()
{
	LONG	t;
	WORD	y;
	WORD	x;
	BYTE	c;
	BYTE	col;

	fillrec(8013, 8008, 8085, 8080, 0);
	prntat(8013, 8012, -1, "OSICOM I Orbital");
	prntat(8017, 8012, -1, "Satellite  Relay");
	t = timrd() + 1;
	for (y = 0; y < 64; y++) {
		for (x = 0; x < 64; x++) {
			c = fldmap[y][x] & 0x7f;
			col = terrcol[c];
			fillrec(8021 + y, 8012 + x, 8021 + y + 1, 8012 + x + 1, col);
		}
		while (timrd() <= t)
			idle_tick();
		t++;
	}
	if (!optchk(1)) {
		y = 8020 + vwtop();
		x = 8011 + vwleft();
		scrclip(8021, 8012, 8085, 8076);
		drawbox(y, x, y + 11, x + 11, 4);
		scrfull();
	}
	blinktm = 0L;
	blink = 0;
}
