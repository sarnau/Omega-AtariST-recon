/*
 * FSDRIVE.C - making a path current, at 0x2ec42.
 *
 * A leading drive letter is set first and then stepped over, so that what is
 * left is a path on that drive; Dsetdrv answers with the map of drives that
 * exist, and a letter past the end of it is refused.  A string that was
 * nothing but a drive letter succeeds with no directory change at all.
 *
 * Flags: as fsvalid.c but without -W.  The (BYTE) -1 at 0x2ecdc is a bare
 * move.b, where every one of fs_match's is a move.b and an ext.w, so the two
 * cannot be the same object however adjacent they look.
 */
#include "portab.h"

EXTERN LONG trap();			/* 0x00044 -- crunts1.s: GEMDOS, trap #1 */
EXTERN WORD toupper();			/* 0x2f494 */
EXTERN BYTE *strchr();			/* 0x2fd8a */
EXTERN VOID strcpy();			/* 0x2fd3e */

/*
 * Which separator this TOS answers with.  Set the first time one is seen and
 * used for every one written afterwards.
 */
BYTE fs_sep = '\\';

BOOLEAN fs_set_path(path)
BYTE *path;
{
	BYTE drive;

	if (*path && path[1] == ':') {
		drive = toupper(*path) - 'A';
		if ((trap(0x0e, toupper(*path) - 'A') & 0xFF) <= drive) {
			return (FALSE);
		}
		path += 2;
	}
	if (*path) {
		return (trap(0x3b, path) >= 0);
	} else {
		return ((BYTE) -1);
	}
}

/*
 * Turn in into a whole path in out: drive letter, colon, and an absolute path
 * with the leading "." and ".." steps taken out of it.  A relative name is
 * measured from the drive's own current directory, which Dgetpath supplies;
 * a name that was already absolute is copied across untouched.
 */
VOID fs_full_path(in, out)
BYTE *in;
BYTE *out;
{
	if (*in && in[1] == ':') {
		*out++ = toupper(*in);
		in += 2;
	} else {
		*out++ = (trap(0x19) & 0xFF) + 'A';
	}
	*out++ = ':';
	if (*strchr(in, '/')) {
		fs_sep = '/';
	}
	if (*in != '/' && *in != '\\') {
		*out = fs_sep;
		trap(0x47, out + 1, out[-2] - 'A' + 1);
		if (*strchr(out, '/')) {
			fs_sep = *out = '/';
		}
		while (*out) {
			out++;
		}
		if (out[-1] == fs_sep) {
			out--;
			*out = 0;
		}
		while (*in == '.') {
			if (in[1] == '.' && (in[2] == '/' || in[2] == '\\')) {
				while (*out != '/' && *out != '\\' && out[-1] != ':') {
					out--;
				}
				*out = 0;
				in += 3;
			} else if (in[1] == '/' || in[1] == '\\') {
				in += 2;
			} else {
				break;
			}
		}
		*out++ = fs_sep;
	}
	strcpy(out, in);
}
