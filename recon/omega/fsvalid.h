/*
 * FSVALID.H - what fsvalid.c defines for the other modules.
 */
#ifndef FSVALID_H
#define FSVALID_H

/*
 * The GEMDOS disk transfer address.  d_time carries the date in its upper
 * half, and the two are read together as one long, so they are one field.
 * The name is not part of it: fs_fname follows the struct in bss and is the
 * DTA's own last fourteen bytes, which is what lets it be named on its own.
 */
typedef struct {
	BYTE d_reserved[21];
	BYTE d_attrib;
	LONG d_time;
	LONG d_length;
} DTA;

EXTERN WORD fs_validate_filename();	/* 0x2e6c2 */
EXTERN VOID fs_add_dot();		/* 0x2e85e */
EXTERN BYTE *fs_next_filename();	/* 0x2e8a8 */
EXTERN BOOLEAN fs_match();		/* 0x2e942 */
EXTERN WORD fs_attribute();		/* 0x2ea74 */
EXTERN LONG fs_time();			/* 0x2ea84 */
EXTERN LONG fs_length();		/* 0x2ea92 */
EXTERN WORD fs_classify();		/* 0x2eaa0 */
EXTERN VOID fs_current_path();		/* 0x2eb6c */
EXTERN BYTE fs_found;			/* 0x36378 */
EXTERN BYTE fs_name[13];		/* 0x38e70 */
EXTERN DTA fs_dta;			/* 0x38e7e */
EXTERN BYTE fs_fname[14];		/* 0x38e9c */
EXTERN BYTE fs_has_ext;			/* 0x38eaa */

#endif
