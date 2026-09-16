/*
 * FSVALID.C - checking that a filename names something TOS can open, at
 * 0x2e6c2.
 *
 * Splits the base name off whatever path is in front of it, folds it into the
 * 8.3 form TOS wants -- eight characters, then a dot and three more, anything
 * past either limit dropped -- and leaves that in fs_name for the caller.  A
 * name with no extension is searched for as "name.*" instead, which is why the
 * pattern is built in a local copy rather than in place.
 *
 * Then it asks TOS: Fsetdta on the module's own buffer and Fsfirst.  A name
 * that simply is not there is not an invalid name, so E_FILENOTFOUND reads as
 * success along with an actual hit; any other error is the answer.
 *
 * Flags: the newer-cluster set, as drvavail.c, plus -O.  The loop over the
 * base name is written `while (TRUE)', and this revision does not fold a
 * constant condition away.
 */
#include "portab.h"

#define E_FILENOTFOUND	(-18)

EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID strcat();			/* 0x2fcc8 */
EXTERN BYTE *strchr();			/* 0x2fd8a */
EXTERN WORD toupper();			/* 0x2f494 */
EXTERN LONG trap();			/* 0x00044 -- crunts1.s: GEMDOS, trap #1 */
EXTERN WORD strlen();			/* 0x2fd64 */
EXTERN VOID memmove_src2dest();			/* 0x30894 */
EXTERN BYTE fs_sep;			/* 0x36386 */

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

#define FA_LABEL	0x08
#define FA_SUBDIR	0x10

BYTE fs_found = FALSE;

/*
 * This file's own bss (c068 -G), in the image's order: 0x38e70..0x38eac.
 */
BYTE fs_name[13];		/* 0x38e70 */
DTA fs_dta;			/* 0x38e7e */
BYTE fs_fname[14];		/* 0x38e9c */
BYTE fs_has_ext;		/* 0x38eaa */

WORD fs_validate_filename(name, attr)
BYTE *name;
WORD attr;
{
	BYTE *q;
	BYTE *p;
	BYTE *ext;
	BYTE pattern[80];
	WORD rc;

	p = name - 1;
	while (*++p)
		;
	while (--p >= name && *p != ':' && *p != '/' && *p != '\\')
		;
	p++;

	q = fs_name;
	while (TRUE) {
		if (!*p) {
			fs_has_ext = FALSE;
			strcpy(pattern, name);
			strcat(pattern, ".*");
			*q++ = '.';
			*q++ = '*';
			name = pattern;
			break;
		}
		if (*p == '.') {
			fs_has_ext = (BYTE) -1;
			ext = q;
			while (*p && q < ext + 4)
				*q++ = *p++;
			break;
		}
		if (q < fs_name + 8)
			*q++ = *p;
		p++;
	}
	*q = 0;

	trap(0x1a, &fs_dta);
	rc = trap(0x4e, name, attr);
	fs_found = (rc >= 0) ? 1 : -1;
	if (fs_found > 0 || rc == E_FILENOTFOUND)
		return (0);
	return (rc);
}

/*
 * A plain file whose name has no extension is reported without one, and the
 * caller wants the dot there.  strchr lands on the terminator when there is
 * no dot, which is where the new one goes.
 */
VOID fs_add_dot()
{
	BYTE *p;

	if (fs_dta.d_attrib & (FA_LABEL | FA_SUBDIR)) {
		return;
	}
	p = strchr(fs_fname, '.');
	if (*p) {
		return;
	}
	*p++ = '.';
	*p = 0;
}

/*
 * Hand back the next name that matches, or NULL when there is none left.
 * fs_found carries the state between calls: negative means the search never
 * started, positive that Fsfirst's own hit is still sitting in the DTA
 * unconsumed, and zero that the next one has to be fetched.
 */
BYTE *fs_next_filename()
{
	WORD rc;

	if (fs_found < 0) {
		return (NULLPTR);
	}
	do {
		if (!fs_found) {
			trap(0x1a, &fs_dta);
			if (rc = trap(0x4f)) {
				fs_found = -1;
				return (NULLPTR);
			}
		}
		fs_found = 0;
		if (fs_has_ext) {
			fs_add_dot();
		}
	} while (!fs_match(fs_fname, fs_name));
	if (!fs_has_ext) {
		fs_add_dot();
	}
	return (fs_fname);
}

/*
 * Match one name against one pattern.  `?' stands for a character that has to
 * be there and `*' for the rest, with the three spellings of a trailing `*'
 * that TOS produces -- "*", "*." and "*.*" -- all taken as matching whatever
 * is left.  Anything else compares as itself or as its upper case, which is
 * what makes the match insensitive without folding the name first.
 */
BOOLEAN fs_match(name, pat)
BYTE *name;
BYTE *pat;
{
	BYTE *s;

	while (*pat) {
		if (*pat == '*') {
			if (!pat[1]) {
				return ((BYTE) -1);
			}
			if (pat[1] == '.' && !pat[2]) {
				return ((BYTE) -1);
			}
			if (pat[1] == '.' && pat[2] == '*' && !pat[3]) {
				return ((BYTE) -1);
			}
			for (s = name; *s; s++) {
				if (fs_match(s, pat + 1)) {
					return ((BYTE) -1);
				}
			}
			return (FALSE);
		} else if (*pat == '?') {
			if (!*name) {
				return (FALSE);
			}
		} else if (*pat != *name && toupper(*pat) != *name) {
			return (FALSE);
		}
		pat++;
		name++;
	}
	return (*name == 0);
}

/*
 * What the DTA says about the entry the last call handed back.
 */
WORD fs_attribute()
{
	return (fs_dta.d_attrib);
}

LONG fs_time()
{
	return (fs_dta.d_time);
}

LONG fs_length()
{
	return (fs_dta.d_length);
}

/*
 * Classify a filename: 0 if it could not name anything, 1 for a plain name and
 * 2 for one holding a wildcard.  A separator restarts the count, so a path
 * ending in one has no name at the end of it and comes back 0; a dot does not
 * count towards it either, so "." and ".." are names of length zero as well.
 */
WORD fs_classify(s)
BYTE *s;
{
	WORD nchars;
	WORD kind;

	nchars = 0;
	kind = 1;
	for (; *s; s++) {
		if (*s <= ' ' || *s > '~' || *s == ',') {
			return (0);
		}
		if (*s == '*' || *s == '?') {
			kind = 2;
		}
		if (*s == ':' || *s == '/' || *s == '\\') {
			nchars = 0;
		} else if (*s != '.') {
			nchars++;
		}
	}
	return (nchars ? kind : 0);
}

/*
 * Build the current directory into buf as a whole path -- drive letter, colon,
 * separator, then whatever Dgetpath returns.  TOS answers with either
 * separator, so the first one seen is remembered in fs_sep and used from then
 * on; and when Dgetpath's own answer already starts with one, the one that was
 * written by hand is shifted out from under it.
 */
VOID fs_current_path(buf)
BYTE *buf;
{
	buf[0] = (trap(0x19) & 0xFF) + 'A';
	buf[1] = ':';
	buf[2] = fs_sep;
	trap(0x47, buf + 3, buf[0] - 'A' + 1);
	if (*strchr(buf, '/')) {
		fs_sep = buf[2] = '/';
	}
	if (buf[3] == '/' || buf[3] == '\\') {
		memmove_src2dest(buf + 3, buf + 2, strlen(buf + 3) + 1);
	}
}
