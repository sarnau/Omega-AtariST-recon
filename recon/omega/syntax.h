/*
 * SYNTAX.H - the parser's syntax table entry.
 */
#ifndef SYNTAX_H
#define SYNTAX_H

struct syndat {
	WORD	ofs[109];		/* where each rule starts */
	BYTE	txt[1];			/* 218, the token text itself */
};

#endif
