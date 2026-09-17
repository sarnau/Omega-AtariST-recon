/*
 * USER.H - the user record, the 20 bytes on the user ID disk (omega.c defines usrrec).
 */
#ifndef USER_H
#define USER_H

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

#endif
