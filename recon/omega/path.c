/*
 * PATH.C - splitting and building filenames, at 0x2eee0.
 *
 * The second module recovered from the newer cluster, and it sits directly
 * below sndplay.c.  Everything it calls is outside it -- strcpy, strcat and
 * strchr from the string modules, appendsep from fileio -- and the only
 * internal calls are to basename() and haspath() at the end, so the module's
 * extent is fixed on both sides: 0x2ece6 below reaches into tolower and
 * belongs to another group, and sndplay begins immediately above.
 *
 * Paths carry a drive letter, so ':' ends the directory part along with the
 * two separators, and haspath() treats a leading '.' as a path of its own.
 *
 * BYTE-IDENTICAL: 638 bytes in ten functions.  Flags: -s -p -v -i -b -k -y
 * -z -h -C -q -u -B -E -F -G -H, optimize -r, as68 -j -k -q.
 *
 * Two flags came out of it, each with the same clean cluster split that gave
 * -B.  -E promotes a char to an int before comparing it with a constant:
 * OMEGA.PRG has 25 cmpi.b #imm,(An) and every one is at 0x2f3e0 or above,
 * against 69 moveb / extw / cmpw #imm and every one below.  -F compares a
 * pointer as a signed long: after a cmp.l the game region branches signed 76
 * times against once, and the library region unsigned 6 against 3.
 *
 * Unlike sndplay this module needs optimize WITHOUT -x, because the original
 * pushes a string literal with pea, which is optimize's mvi2pea and -x turns
 * that off.  It also needs as68 -j: the calls to basename() and haspath()
 * below are jsr in the original, not the bsr as68 would shorten them to.
 *
 * A third flag, -G, closed the p[-1] site: the newer cluster never folds a
 * negative constant into a d(An) displacement -- 1385 positive ones below
 * 0x2f3e0 and not a single negative, against four negative ones all above it
 * -- so loadexpr keeps the whole ADD and computes the address in a data
 * register, which is where the original puts it before moving it to a0.
 *
 * A fourth, -H, closed haspath().  Where the two arms of a && or || join,
 * the newer cluster re-establishes the flags so an enclosing one can branch
 * on the byte the Scc left: tst.b for ||, sne and tst.b for &&, and nothing
 * at all for the outermost, which has no enclosing operator to serve --
 * sccval's own inlog argument already carried that distinction.  It also
 * drops the ext.w on a bare char inside a logical operator, since the byte
 * load's flags are what the test wants.  OMEGA.PRG has 33 of the paired
 * tst.b's below 0x2f3e0 and none above.
 *
 * The seq/tstb chains in haspath() are -v's Scc rule and the two nop's in
 * basename() are as68 -k keeping a branch to the next label.
 */
#include "portab.h"

EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID strcat();			/* 0x2fcc8 */
EXTERN VOID appendsep();			/* 0x2fbcc */
EXTERN BYTE *strchr();			/* 0x2fd8a */

BYTE *basename();
WORD haspath();

VOID getdir(path, dest)
BYTE *path;
BYTE *dest;
{
	BYTE *p;

	strcpy(dest, path);
	p = basename(dest);
	if (p > dest && p[-1] != ':')
		p--;
	*p = '\0';
}

VOID getname(path, dest)
BYTE *path;
BYTE *dest;
{
	strcpy(dest, basename(path));
	*strchr(dest, '.') = '\0';
}

VOID getext(path, dest)
BYTE *path;
BYTE *dest;
{
	BYTE *p;

	p = strchr(basename(path), '.');
	if (*p)
		p++;
	strcpy(dest, p);
}

VOID getfilename(path, dest)
BYTE *path;
BYTE *dest;
{
	strcpy(dest, basename(path));
}

VOID makepath(dir, name, ext, dest)
BYTE *dir;
BYTE *name;
BYTE *ext;
BYTE *dest;
{
	strcpy(dest, dir);
	if (*dir)
		appendsep(dest);
	strcat(dest, name);
	strcat(dest, ".");
	strcat(dest, ext);
}

VOID forcedir(path, dir, force)
BYTE *path;
BYTE *dir;
BYTE force;
{
	BYTE buf[80];

	if (!force && haspath(path)) {
		return;
	}
	strcpy(buf, dir);
	appendsep(buf);
	strcat(buf, basename(path));
	strcpy(path, buf);
}

BYTE *basename(s)
BYTE *s;
{
	BYTE *p;

	p = s - 1;
	while (*++p)
		;
	while (--p >= s && *p != ':' && *p != '/' && *p != '\\')
		;
	return (p + 1);
}

WORD haspath(s)
BYTE *s;
{
	return (*s == '/' || *s == '\\' || *s == '.' || (*s && s[1] == ':'));
}

VOID pathinit()
{
}

VOID pathdone()
{
}
