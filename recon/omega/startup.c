/*
 * STARTUP.C - the command-line splitter, at 0x2f614.
 *
 * The last module before gemdos.c.  It terminates the command line, folds it
 * to lower case through strlower, then walks it into argv, honouring double
 * quotes and a backslash escape inside them, and calls main.
 *
 * It carries the argument slot -- the call to strlower writes into (sp) rather
 * than pushing, and only argc's two bytes are cleaned off after main -- so it
 * belongs to the older cluster and takes the plain flags, not ctype's.  The
 * condition codes are saved across the cmdline++ in the quote loop because the
 * comparison is made before the postfix increment is applied.
 *
 * argc is declared before argv: locals are allocated downward in declaration
 * order, and argc sits at -2 with argv[32] below it at -130.
 *
 * The third local is inferred, not observed.  The frame is 136 bytes and the
 * reserve rule is a flat four, so the locals come to 132 where argc and argv
 * account for 130; parse.c's conrs pins the rule down, a lone BYTE pstr[130]
 * with a 134-byte frame and no padding anywhere.  Two more bytes have to be
 * declared after argv to sit below it, and nothing in the code ever touches
 * them.  It is the one thing here the instructions do not show.
 */
#include "portab.h"

EXTERN VOID strlower();			/* 0x2f4ba */
EXTERN WORD main();			/* 0x2c536 */

/*
 * alloc()'s bump pointer in gemdos.c, 0x36380.  Its four bytes sit between
 * path.c's "." and this file's "C", so it is defined here, in front of the
 * string pool; gemdos.c, linked after this file, cannot own it.
 */
BYTE *_allocTop = 0L;

/*
 * crunts1.s calls this as __main, the name COMMAND.PRG's symbol table gives
 * its startup; in C that is _main.
 */
VOID _main(cmdline, len)
BYTE *cmdline;
WORD len;
{
	WORD argc;
	BYTE *argv[32];
	WORD unused;

	cmdline[len] = 0;
	strlower(cmdline);
	argv[0] = "C";
	argc = 1;
	while (argc < 32 && *cmdline) {
		while (*cmdline == ' ' || *cmdline == '\t')
			cmdline++;
		if (*cmdline == 0)
			break;
		if (*cmdline == '"') {
			cmdline++;
			argv[argc] = cmdline;
			while (*cmdline && *cmdline != '"')
				if (*cmdline++ == '\\' && *cmdline)
					cmdline++;
		} else {
			argv[argc] = cmdline;
			while (*cmdline && *cmdline != ' ' && *cmdline != '\t')
				cmdline++;
		}
		if (*cmdline) {
			*cmdline = 0;
			cmdline++;
		}
		argc++;
	}
	main(argc, argv);
}
