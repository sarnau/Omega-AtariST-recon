/*
 * SETBATL.H - what setbatl.c defines for the other modules.
 */
#ifndef SETBATL_H
#define SETBATL_H

/*
 * setbatl()'s items, counted from 0.
 */
#define SB_CANCEL	2
#define SB_OK		3
#define SB_SCROLL	4	/* the battle count's scroll bar */
#define SB_BARLEN	56	/* its length */
#define SB_NBATTLE	100	/* its range: 0..99 battles */
#define SB_PAGE		5	/* its page */

EXTERN WORD nbatkey();			/* 0x05b20 */
EXTERN VOID setbatl();			/* 0x05bba */
EXTERN VOID drwlamp();			/* 0x05d80 */
EXTERN VOID scnblip();			/* 0x05e1a */
EXTERN VOID drwgaug();			/* 0x05f24 */

#endif
