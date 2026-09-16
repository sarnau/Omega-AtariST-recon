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

#define TEXT_MAGIC	0x54455854L		/* 'TEXT' */

typedef struct {
	LONG th_magic;
	LONG th_reserved;
	WORD th_flags;
	WORD th_count;
} TEXTHDR;

EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN BOOLEAN group_add_to_group_memory();	/* 0x435a -- grpmem.c */
EXTERN VOID group_decr_slot_count();			/* 0x04442 */
EXTERN BOOLEAN grpappf();			/* 0x044f2 */

BOOLEAN txt_header(fhandle)
WORD fhandle;
{
	TEXTHDR hdr;
	BYTE offsets[560];
	WORD n;

	if (Fread(fhandle, &hdr, 12) != 12 || hdr.th_magic != TEXT_MAGIC) {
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
	0x0a, 0x0b, 0x0c, 0x0e, 0x1c, 0x1d, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24,
	0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2d, 0x38, 0x3a, 0x3b, 0x3c, 0x3d,
	0x3e, 0x3f, 0x40, 0x41, 0x06, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
	0x50, 0x52, 0x53, 0x54, 0x55, 0x08, 0x07, 0x56, 0x57, 0x58, 0x59, 0x5b,
	0x5c, 0x5d, 0x5e, 0x5f, 0x62, 0x63, 0x64, 0x04, 0x03, 0x65, 0x66, 0x67,
	0x02, 0x68, 0x69, 0x6a, 0x05, 0x6c, 0x74, 0x75, 0x76, 0x77, 0x01, 0x78,
	0x79, 0x7a, 0x7c, 0x7d, 0x7e, 0x80, 0x82, 0x83, 0x84, 0x85, 0x86, 0x89,
	0x8a, 0x8c, 0x8d, 0x8e, 0x90, 0x91, 0x96, 0x98, 0x99, 0x9a, 0x9c, 0x9d,
	0x9e, 0x9f, 0xa0, 0xa1, 0xa4, 0xa6, 0xa7, 0xa8
};

BYTE varword[] = {			/* 0x35d54 -- system register -> cmdtab index */
	0x00, 0x88, 0x00, 0x00, 0x87, 0x6e, 0x6f, 0x6b, 0x6d, 0x46, 0x47, 0x42,
	0x00, 0x72, 0x73, 0x70, 0x71, 0x5a, 0x51, 0x92, 0x00, 0x00, 0x94, 0x95,
	0x9b, 0x1e, 0x93, 0x00, 0xa5, 0x19, 0x1a, 0x11, 0x10, 0x14, 0x15, 0x13,
	0x12, 0x60, 0x7f, 0x0f, 0x00, 0xaa, 0x44, 0x45, 0x43, 0x7b, 0x35, 0x18,
	0x36, 0x37, 0x30, 0x2f, 0x33, 0x34, 0x32, 0x31, 0x2e, 0x16, 0x17
};

