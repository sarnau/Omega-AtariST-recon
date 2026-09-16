/*
 * SYNTAX.H - the parser's syntax table entry.
 */
#ifndef SYNTAX_H
#define SYNTAX_H

#include "opcodes.h"

/*
 * NEW_SYN.DAT, NS_SIZE bytes: an offset per opcode and one past the last,
 * then the statements' text from NS_TEXT.
 */
#define NS_SIZE		1024		/* the file */
#define NS_TEXT		218		/* (NOPCODE + 1) * 2 */

struct syndat {
	WORD	ofs[NOPCODE + 1];	/* where each statement's text starts */
	BYTE	txt[1];			/* NS_TEXT, the token text itself */
};

#endif
