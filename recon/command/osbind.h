/*
 * OSBIND.H - OS bindings, in the style of the Atari Developer's Kit header.
 *
 * The kit's own osbind.h reaches the OS through gemdos(), bios() and xbios(),
 * declared as returning long.  COMMAND.PRG instead calls _trap, _trap13 and
 * _trap14, which are the same three trap wrappers under different names -- see
 * crunts1.s -- so Origin evidently used a renamed variant of this header.
 * Reconstructed here with only the bindings COMMAND.PRG actually uses.
 *
 * The long return type is not cosmetic: _Load tests the result of Mshrink and
 * Pexec with tst.l, and declaring these int produces tst.w instead.
 */

extern long trap();			/* GEMDOS, trap #1  */
extern long trap13();			/* BIOS,   trap #13 */
extern long trap14();			/* XBIOS,  trap #14 */

/*	GEMDOS	(trap1)	*/
#define	Cconout(a)	trap(0x2,a)
#define	Mshrink(a,b,c)	trap(0x4a,a,b,c)	/* NOTE:Null parameter added */
#define	Pexec(a,b,c,d)	trap(0x4b,a,b,c,d)
#define	Pterm(a)	trap(0x4c,a)

/*	XBIOS	(trap14)	*/
#define	Supexec(a)	trap14(38,a)
