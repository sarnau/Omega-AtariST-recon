/*
 * DIALOG.H - one dialog item, thirty-two bytes.
 *
 * dlgbtn.c defines the item array, dlgitems[24], and dlgbase (0x390d6,
 * commons.s) points at it.  dlglist.c's dlgadd fills items from its
 * argument list; dlgproc.c's dlgtype[] holds the item procedures that
 * di_proc points at.  A slider (slider.h) and a pop-up menu (mnuproc.c)
 * are views of the same thirty-two bytes.
 */
#ifndef DIALOG_H
#define DIALOG_H

struct dlgitem {
	WORD	(*di_proc)();		/* +0 the item's procedure, one of dlgtype[] */
	WORD	(*di_call)();		/* +4 called when the item's value changes */
	WORD	*di_var;		/* +8 the variable the item shows; a pop-up
					   menu keeps its MENU * here */
	BYTE	*di_text;		/* +12 */
	WORD	di_y;			/* +16 */
	WORD	di_x;			/* +18 */
	WORD	di_20;			/* +20 */
	WORD	di_h;			/* +22 rows * 4; a pop-up's least width */
	WORD	di_w;			/* +24 a pop-up's selected entry */
	WORD	di_img;			/* +26 */
	BYTE	di_flag;		/* +28 bit 0 or 1 disables the item */
	BYTE	di_29;			/* +29 */
	BYTE	di_30;			/* +30 */
	BYTE	di_color;		/* +31 */
};

#endif
