/*
 * BTXRES.H - what btxres.c defines for the other modules.
 */
#ifndef BTXRES_H
#define BTXRES_H

/*
 * The text group the screens load their BTX file into (btx_load): the
 * authorization screen ERRORS.BTX, the main screen MESSAGES.BTX.
 */
#define BTX_TEXT	8

/*
 * ERRORS.BTX.  Where a message comes in a verify and an authorize form,
 * the authorize one follows: ER_NOAI + save and so on.
 */
#define ER_DUPLABEL	0	/* "Duplicate Label Found: %s" */
#define ER_MAXLABELS	1	/* "Maximum Number of Labels Exceeded." */
#define ER_UNKNOWN	2	/* "Unknown Command: %s in: %s" */
#define ER_MAXVARS	3	/* "User Variables Exceeded." */
#define ER_NOCOMPUTE	4	/* "%s does not compute in the line: %s" */
#define ER_TOOLARGE	5	/* "Memory overflow.  Program too large." */
#define ER_BADLINE	6	/* "The following line does not compute: %s" */
#define ER_NOVALUE	7	/* "A value is missing ..." */
#define ER_BADVALUE	8	/* "Illegal value used ..." */
#define ER_RANGE	9	/* "Value used is out of range ..." */
#define ER_UNDEFINED	10	/* "The label %s is referenced but not ..." */
#define ER_BADLABEL	11	/* "... line is an illegal label: %s" */
#define ER_LONGLABEL	12	/* "The following label is too long: %s" */
#define ER_NOCAPSULE	13	/* "... capsule was not found: %s." */
#define ER_NESTED	14	/* "... cannot include another." */
#define ER_NOAI		15	/* "... before it can be verified." */
#define ER_NOCHASSIS	17	/* "You are missing one or more items ..." */
#define ER_DONE		18	/* "VERIFICATION COMPLETED" */
#define ER_BUDGET	20	/* "The cost of your tank's chassis ..." */
#define ER_MALFUNC	21	/* "Malfunction in %s" */
#define ER_CANCEL	22	/* "Press any key to cancel verification!" */

/*
 * MESSAGES.BTX: the login banner, a greeting, and runs the main screen
 * picks from at random.
 */
#define MS_BANNER	0	/* three lines */
#define MS_HELLO	3	/* "Hello" */
#define MS_REMEMBER	4	/* "Here is something to remember:" */
#define MS_GREETING	5
#define MS_NGREETING	3
#define MS_NEWS		8	/* news items */
#define MS_NNEWS	22
#define MS_MEMO		30	/* OSI memos */
#define MS_NMEMO	11
#define MS_MOTTO	41	/* quotations */
#define MS_NMOTTO	46

EXTERN VOID stub1();			/* 0x2dc5c */
EXTERN VOID stub2();			/* 0x2dc64 */
EXTERN VOID btx_load();			/* 0x2dc6c */
EXTERN VOID btx_release();		/* 0x2dcd0 */
EXTERN WORD btx_size();			/* 0x2dce4 */

#endif
