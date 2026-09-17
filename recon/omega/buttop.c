/*
 * BUTTOP.C - the two butword predicates at 0x1cab6 and 0x1cad4.
 *
 * butword (0x36f22) is the tank-program instruction the AI editor's button
 * panel is assembling.  Its low two bits are not part of the instruction:
 * they say which field the next button press fills.  The four OR-in sites
 * shift their button value by 12 (0x1cf1e), 9 (0x1cf38), 5 (0x1cf52) and
 * 2 (0x1cf6a) bits, and 0x1cefc strips the counter again -- butword =
 * (butword >> 2) << 2 -- before handing the word on at 0x1ccda.
 *
 * buttop (0x1cab6) is the near-twin and the logical complement of butsub
 * (0x1d738): same global, same conditional-expression shape, arms the other
 * way round.  butsub answers "is a word part-built"; buttop answers "is the
 * panel still at the top level", i.e. is butword still empty.  Its one
 * caller, 0x11e90, reads it that way: it does nothing unless a word IS
 * being built, in which case it clears the panel (0x1caa2) and reports.
 * It loads with move.w where butsub tests in place with tst.w because it is
 * written as a truth test, `butword ?', and not as `butword == 0'; dropping
 * -v from the group baseline collapses the load back to tst.w, which is
 * the wrong function.  The trailing nop is the conditional expression's
 * signature and the move.b #-1 / ext.w pair is -W widening the (BYTE) -1,
 * exactly as in butsub.
 *
 * butfld (0x1cad4) returns that two-bit field counter.  All four of its
 * callers (0x1cb70, 0x1cc34, 0x1cdc8, 0x1cfae) do the same thing with it:
 * store it into 0x36f28, the panel-state word that the reset at 0x1caa2
 * clears beside butword and that the switch at 0x1ce1a dispatches on.
 * They all push butword as an argument and the body ignores it and reads
 * the global instead -- the parameter is dead, but it costs no code, so
 * whether it was written is not decidable from the bytes; the four call
 * sites are the reason it is written here.
 *
 * Flags: the group baseline plus -W (for buttop's (BYTE) -1).
 */
#include "portab.h"
#include "butinit.h"
#include "buttons.h"
#include "buttop.h"

BOOLEAN buttop()
{
	return (butword ? FALSE : (BYTE) -1);
}

UWORD butfld(word)
UWORD word;
{
	return (butword & BW_FIELD);
}
