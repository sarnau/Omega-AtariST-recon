/*
 * DESIGN.H - one choice a cybertank designer makes, seventy-six bytes.
 *
 * dsgscr.c defines parts[6]; parts[5] is "Special Items".  pt_title and pt_abbr are the long
 * and short captions the designer draws at 0xa650 and 0xa734; pt_cnt is how
 * many of pt_name and pt_cost are live, entry 0 being "None" at no cost.
 */
#ifndef DESIGN_H
#define DESIGN_H

typedef struct {
	BYTE	*pt_title;			/* 0  "Tank Class", "Special Items" */
	BYTE	*pt_abbr;			/* 4  the one-line caption */
	BYTE	pt_cnt;				/* 8  live entries in pt_name and pt_cost */
	BYTE	pt_pad9;
	BYTE	*pt_name[11];		/* 10 "None", "Cougar X", ... */
	WORD	pt_cost[11];		/* 54 what each one costs in credits */
} PART;

#endif
