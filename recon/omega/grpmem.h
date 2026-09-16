/*
 * GRPMEM.H - what grpmem.c defines for the other modules.
 */
#ifndef GRPMEM_H
#define GRPMEM_H

EXTERN VOID grpclear();			/* 0x04170 */
EXTERN BOOLEAN grpresrv();		/* 0x04182 -- btxres.c's name */
EXTERN BOOLEAN group_add_to_group_memory();	/* 0x0435a */
EXTERN BOOLEAN grpskip();		/* 0x043dc */
EXTERN VOID group_decr_slot_count();	/* 0x04442 */
EXTERN VOID grpfree();			/* 0x04450 */
EXTERN VOID grpdrop();			/* 0x04468 */
EXTERN BOOLEAN grpappf();		/* 0x044f2 -- txtres.c's name */
EXTERN VOID grpload();			/* 0x04556 */
EXTERN BYTE *group_get_ptr();		/* 0x0458e -- btxres.c's name */

#endif
