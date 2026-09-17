/*
 * TXTRES.C - reading a TEXT resource into group memory, at 0x2de0c.
 *
 * The first module below the copy protection.  A TEXT file opens with a
 * twelve-byte header carrying the magic and a count, followed by that many
 * longs; both are read straight into the group's memory, and only then is the
 * body appended.  Every failure is the same answer, so the reservation the
 * caller made has to be given back on the way out -- which is what the second
 * function is for.
 *
 * Ghidra calls these fileio_read_text_resource_header and
 * fileio_read_text_resource.  Both would truncate to the same eight characters
 * Alcyon keeps, so the identifiers here are shorter.
 *
 * Flags: as fsdrive.c.
 */
#include "portab.h"
#include "grpmem.h"
#include "osbind.h"
#include "text.h"
#include "tokens.h"
#include "txtres.h"

#define TEXT_MAGIC	0x54455854L		/* 'TEXT' */

BOOLEAN txt_header(fhandle)
WORD fhandle;
{
	TEXTHDR hdr;
	BYTE offsets[560];
	WORD n;

	if (Fread(fhandle, &hdr,
	    sizeof(hdr)) != sizeof(hdr) || hdr.th_magic != TEXT_MAGIC) {
		return (FALSE);
	}
	if (!group_add_to_group_memory(&hdr, 12)) {
		return (FALSE);
	}
	n = hdr.th_count << 2;
	if (Fread(fhandle, offsets, n) != n) {
		return (FALSE);
	}
	if (!group_add_to_group_memory(offsets, n)) {
		return (FALSE);
	}
	return ((BYTE) -1);
}

BOOLEAN txt_resource(fhandle)
WORD fhandle;
{
	if (!txt_header(fhandle)) {
		group_decr_slot_count();
		return (FALSE);
	}
	return (grpappf(fhandle));
}

/*
 * cmdtab: the command-word table, 0x35a3c.  171 keywords in ascending
 * order for pcmdsrc.c's binary search, closed by a null.
 */
BYTE *cmdtab[] = {			/* 0x35a3c */
	"\t", "+", "-", "<", "<=", "<>", "=", ">", ">=", "A", "ACTIVE", "ALIGN",
	"ALIGNED", "ALIGNMENT", "ALLY", "ALLYCODE", "ALLYDIR", "ALLYDIST",
	"ALLYENEMYDIR", "ALLYENEMYDIST", "ALLYENEMYX", "ALLYENEMYY", "ALLYHQX",
	"ALLYHQY", "ALLYNUM", "ALLYX", "ALLYY", "ANGLE", "ARE", "ARMOR",
	"ARMORDAMAGE", "AT", "AVAILABLE", "BACKWARD", "BEEP", "BEING", "BEYOND",
	"BRANCH", "BREAK", "CLEAR", "CLOSEST", "CODE", "COMMLINK", "CONDITIONAL",
	"COORDINATES", "COPY", "COPYCODE", "COPYDIR", "COPYDIST", "COPYENEMYDIR",
	"COPYENEMYDIST", "COPYENEMYX", "COPYENEMYY", "COPYNUM", "COPYX", "COPYY",
	"DATA", "DEFENSE", "DESTRUCT", "DETECT", "DIRECTION", "DISTANCE", "DO",
	"DOWN", "EMPTY", "ENEMY", "ENEMYDIST", "ENEMYHQDIST", "ENEMYHQX",
	"ENEMYHQY", "ENEMYX", "ENEMYY", "ENTER", "FACE", "FACING", "FIRE", "FOR",
	"FORWARD", "FOUND", "FROM", "FUEL", "FUELLEVEL", "FUNCTIONAL", "GET",
	"GOSUB", "GOTO", "HQ", "IF", "INACTIVE", "INCLUDE", "INTDAMAGE",
	"INTERNAL", "IS", "JAM", "KEY", "KIT", "KITSLEFT", "LABEL", "LAST",
	"LAUNCH", "LEFT", "LOCK", "LOCKED", "LOWER", "MOVE", "MOVEMENT", "NOT",
	"OBJDIST", "OBJECT", "OBJTYPE", "OBJX", "OBJY", "OBSTACLEDIST",
	"OBSTACLETYPE", "OBSTACLEX", "OBSTACLEY", "OBSTRUCTED", "OBSTRUCTION",
	"OFF", "ON", "PRESSED", "RAISE", "RANDOM", "RANDOMNUM", "RANGE",
	"REMAINING", "REMOTE", "REMOTESLEFT", "REPAIR", "RESULT", "RESUME",
	"RETURN", "RIGHT", "ROTATE", "SCAN", "SCANDAMAGE", "SCANDIR", "SCANNED",
	"SCANNER", "SEARCH", "SELF", "SHIELD", "SIGNAL", "SPECIAL", "SWITCH",
	"TANK", "TANKDIR", "TANKNUM", "TANKX", "TANKY", "TEAM", "THE", "THEN",
	"TO", "TRANSMIT", "TREADDAMAGE", "TREADS", "TURN", "UNAVAILABLE",
	"UNLOCK", "UNLOCKED", "UP", "USER", "VAR", "WAS", "WEAPDAMAGE", "WEAPON",
	"WITH", "WITHIN", "XY", "XYDIST",
	0L
};

BYTE gcmdlst[] = {			/* 0x35cec -- the command words, as cmdtab indexes */
	W_ACTIVE, W_ALIGN, W_ALIGNED, W_ALLY, W_ARE, W_ARMOR, W_AT,
	W_AVAILABLE, W_BACKWARD, W_BEEP, W_BEING, W_BEYOND, W_BRANCH, W_BREAK,
	W_CLEAR, W_CLOSEST, W_CODE, W_COMMLINK, W_COPY, W_DATA, W_DESTRUCT,
	W_DETECT, W_DIRECTION, W_DISTANCE, W_DO, W_DOWN, W_EMPTY, W_ENEMY,
	W_EQ, W_FACE, W_FACING, W_FIRE, W_FOR, W_FORWARD, W_FOUND, W_FROM,
	W_FUEL, W_FUNCTIONAL, W_GET, W_GOSUB, W_GOTO, W_GE, W_GT, W_HQ, W_IF,
	W_INACTIVE, W_INCLUDE, W_INTERNAL, W_IS, W_JAM, W_KEY, W_KIT, W_LAST,
	W_LAUNCH, W_LEFT, W_LE, W_LT, W_LOCK, W_LOCKED, W_LOWER, W_MINUS,
	W_MOVE, W_MOVEMENT, W_NOT, W_NE, W_OBJECT, W_OBSTRUCTED,
	W_OBSTRUCTION, W_OFF, W_ON, W_PLUS, W_PRESSED, W_RAISE, W_RANDOM,
	W_RANGE, W_REMAINING, W_REMOTE, W_REPAIR, W_RESUME, W_RETURN, W_RIGHT,
	W_ROTATE, W_SCAN, W_SCANNED, W_SCANNER, W_SELF, W_SHIELD, W_SIGNAL,
	W_SWITCH, W_TANK, W_TEAM, W_THEN, W_TO, W_TRANSMIT, W_TREADS, W_TURN,
	W_UNAVAILABLE, W_UNLOCK, W_UNLOCKED, W_UP, W_WAS, W_WEAPON, W_WITH,
	W_WITHIN
};

BYTE varword[] = {			/* 0x35d54 -- system register -> cmdtab index */
	0, W_SCANDIR, 0, 0, W_SCANDAMAGE, W_OBJX, W_OBJY, W_OBJDIST,
	W_OBJTYPE, W_ENEMYX, W_ENEMYY, W_ENEMYDIST, 0, W_OBSTACLEX,
	W_OBSTACLEY, W_OBSTACLEDIST, W_OBSTACLETYPE, W_INTDAMAGE, W_FUELLEVEL,
	W_TANKDIR, 0, 0, W_TANKX, W_TANKY, W_TREADDAMAGE, W_ARMORDAMAGE,
	W_TANKNUM, 0, W_WEAPDAMAGE, W_ALLYX, W_ALLYY, W_ALLYDIST, W_ALLYDIR,
	W_ALLYENEMYX, W_ALLYENEMYY, W_ALLYENEMYDIST, W_ALLYENEMYDIR,
	W_KITSLEFT, W_REMOTESLEFT, W_ALLYCODE, 0, W_XYDIST, W_ENEMYHQX,
	W_ENEMYHQY, W_ENEMYHQDIST, W_RANDOMNUM, W_COPYNUM, W_ALLYNUM, W_COPYX,
	W_COPYY, W_COPYDIST, W_COPYDIR, W_COPYENEMYX, W_COPYENEMYY,
	W_COPYENEMYDIST, W_COPYENEMYDIR, W_COPYCODE, W_ALLYHQX, W_ALLYHQY
};

