/*
 * CYBERR.C - the illegal-cybertank box, at 0x2d05c.
 *
 * The copy protection's own failure dialog: save the screen, draw a four-line
 * message box on the back buffer -- the second line is empty, so a null
 * pointer goes in its place -- wait out the descending tone, and put the
 * screen back.  The label count accessor after it belongs to the parser and
 * only shares the object.
 *
 * Ghidra calls these error_illegal_cybertank and
 * get_number_of_defined_labels.
 *
 * Flags: as txtres.c plus -W.  The draw-target argument is move.b #-1 with an
 * ext.w after it; dlgtone.c above returns the same constant without one, so
 * the two cannot be one object.
 */
#include "portab.h"

EXTERN VOID blt_save_screen();
EXTERN VOID blt_set_draw_target();
EXTERN VOID dialog_draw_message_box();
EXTERN VOID Dlg_play_descending_tone_and_wait();
EXTERN VOID blt_restore_screen();

EXTERN WORD nlabels;

VOID error_illegal_cybertank()
{
	blt_save_screen();
	blt_set_draw_target((BYTE) -1);
	dialog_draw_message_box("Security Breach", 0L, "Illegal Cybertank", "Access Code");
	Dlg_play_descending_tone_and_wait();
	blt_restore_screen();
}

WORD numlab()
{
	return (nlabels);
}
