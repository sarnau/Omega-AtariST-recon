/*
 * FILESEL.H - what filesel.c defines for the other modules.
 */
#ifndef FILESEL_H
#define FILESEL_H

#define IO_BOX		0	/* IOBOX.TLB: the selector's box */
#define IO_SAVEBOX	1	/* the same with the Save As field */

/*
 * The file selector's items, counted from 0.
 */
#define FL_KEYS		1	/* fslist, its keys */
#define FL_PANE		2	/* tnkpane()'s items start here */
#define FL_FILES	5	/* its file list, FL_PANE + FP_FILES */
#define FL_ACTION	6	/* Save, Open or Delete */
#define FL_CANCEL	7	/* Cancel */
#define FL_DRIVEW	8	/* the drive pop-up's least width here */
#define FL_NAMEH	4	/* the name field */
#define FL_NAMEW	58

EXTERN BOOLEAN filesel();		/* 0x15132 */
EXTERN BOOLEAN selopen();		/* 0x15428 -- the Open file selector */
EXTERN VOID delfile();			/* 0x1544a -- pick a file of this type, Fdelete it */
EXTERN BOOLEAN selsave();		/* 0x154ae -- the Save file selector */

#endif
