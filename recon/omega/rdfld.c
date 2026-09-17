/*
 * RDFLD.C - the .FLD read callback, at 0x21d3e.
 *
 * rdsim()'s twin one field over: a single Fread of the whole 4096-byte
 * battlefield grid, true only on a full-length read.  fileact() is handed
 * this with mode 0 from three places -- the battlefield loader at 0x17de
 * (which pairs it with the "FLD" extension at 0x30d0c and the "Invalid
 * Battlefield!" complaint right behind it) and both arms of 0x21d66.
 */
#include "portab.h"
#include "commons.h"
#include "osbind.h"
#include "rdfld.h"

BOOLEAN rdfld(fh)
WORD fh;
{
	return (Fread(fh, fldmap, sizeof(fldmap)) == sizeof(fldmap));
}
