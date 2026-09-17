/*
 * OPTIONS.H - the simulation option bits.
 */
#ifndef OPTIONS_H
#define OPTIONS_H

/*
 * optword's bits, tested with optchk() and set with optset().  The battle
 * screens use the first three, the battlefield editor the next three;
 * optinit() sets OPT_B5 and OPT_B6, which nothing reads.
 */
#define OPT_NOGRAPH	0x01	/* the map as figures, not graphics */
#define OPT_SATVIEW	0x02	/* the satellite view */
#define OPT_TERRED	0x04	/* the battlefield editor is running */
#define OPT_BLOCKS	0x08	/* it edits blocks, not tiles */
#define OPT_PLOP	0x10	/* its plop mode */
#define OPT_B5		0x20
#define OPT_B6		0x40
#define OPT_NUMBERS	0x80	/* tanks shown as numbers, not icons */

#endif
