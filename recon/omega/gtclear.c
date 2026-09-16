/*
 * GTCLEAR.C - the clearance-name lookup, at 0x2cad0.
 *
 * A char subscript into a table of string pointers.  It is the first module
 * to index with a char rather than an int, which is what turned up the dead
 * ext.l: canon retypes the scaled subscript to the pointer type it is added
 * to, and the undo in codegen.c and smatch.c only recognised an int operand.
 * The addressing mode uses the word either way, so the extend was never there
 * in the original -- 63 sites in OMEGA.PRG have the ext.w/asl/lea shape and
 * not one of them extends the product.
 */
#include "portab.h"

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN BYTE *clrtab[];			/* 0x357a2 */

BYTE *gtclear()
{
	return (clrtab[usrrec.ur_clr]);
}
