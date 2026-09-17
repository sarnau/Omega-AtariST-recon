/*
 * SPLANIM.H - what splanim.c defines for the other modules.
 */
#ifndef SPLANIM_H
#define SPLANIM_H

/*
 * SPLASH.TLB's tiles (group TG_SCREEN): the backdrop, then the animated
 * pieces drawn over it, each a run of frames from its base.
 */
#define SPL_BACKDROP	1	/* the whole scene */
#define SPL_OPERATOR	2	/* the figure at the console, 8 frames */
#define SPL_BEAM	10	/* the beam from ceiling to console, 4 */
#define SPL_CEILING	14	/* the ceiling's red and green lamps, 5 */
#define SPL_BLUELAMP	19	/* a blue lamp: bright, dim, off */
#define SPL_STRIP	22	/* a green and magenta strip, 4 */
#define SPL_CYANLAMP	26	/* a cyan lamp, lit; + 1 dark */
#define SPL_CROSSES	28	/* one to five magenta crosses */
#define SPL_BLANK	33	/* an empty strip, the crosses' "none" */
#define SPL_YELLOW	33	/* no to four yellow lamps */
#define SPL_REDBAR	38	/* a red glow, longest first, 7 */
#define SPL_LEVEL	45	/* a thin level line, 5 */
#define SPL_GREENBAR	50	/* a green bar with a moving mark, 5 */
#define SPL_BUTTON	55	/* the red button, largest first, 3 */
#define SPL_DOTS	58	/* a red dotted strip, 5 */
#define SPL_CONSOLE	63	/* the console's lamps, 5 */
#define SPL_WHITE	68	/* a white line, 4 */
#define SPL_RAINBOW	72	/* a rainbow strip, 7 */
#define SPL_WHITEEND	79	/* the white line's long frame */

/*
 * OMEGA.TLB's tiles, which the title sequence loads as group TG_ALWAYS:
 * a wire-frame tank seen from OM_NVIEW angles as it turns, and the logo.
 * splchar(n) shows view n, or the logo for a negative n: OM_SHOWLOGO with
 * the tone, page flip and pause of a view, OM_DRAWLOGO drawn and no more.
 */
#define OM_TANK		0	/* the tank's tiles: view n is OM_TANK + n */
#define OM_NVIEW	8
#define OM_LOGO		8	/* the OMEGA logo */
#define OM_FRONT	0	/* views: head on */
#define OM_PROFILE	2	/* side on, nose to the left */
#define OM_HOLD		12	/* frames a view is held */
#define OM_LOGOHOLD	100	/* frames the logo is held */
#define OM_SHOWLOGO	-1
#define OM_DRAWLOGO	-2

EXTERN VOID splanim();			/* 0x284a6 */

#endif
