/*
 * OSBIND.H - GEMDOS, BIOS and XBIOS bindings for OMEGA.PRG.
 *
 * The Atari Developer's Kit OSBIND.H (Rob Zdybel, 1985), with two changes
 * the program itself forces:
 *
 *  - Origin's library implements Pterm, Fopen, Fcreate, Fread, Fwrite,
 *    Fclose, Fdelete, Fseek and Frename as real functions (gemdos.c),
 *    declared at the end, and Random (xbios 17) as cprot.c's function.
 *    The kit's macros of those names are left out; those files call
 *    gemdos() and xbios() directly.  Their argument lists
 *    are the wrappers', not GEMDOS's: Fseek is (handle, offset, mode).
 *  - Supexec (xbios 38) and Vsync (xbios 37) are not in this kit's header.
 *    They are added under the names later TOS headers give them.
 *
 * The three trap wrappers are crunts1.s's.  COMMAND.PRG's symbol table
 * calls them _trap, _trap13 and _trap14; crunts1.s carries both names.
 */
#ifndef OSBIND_H
#define OSBIND_H

EXTERN LONG bios();			/* 0x00054 -- crunts1.s: trap #13 */
#ifndef XBIOS_WORD			/* screxit.c declares a WORD xbios() */
EXTERN LONG xbios();			/* 0x00064 -- crunts1.s: trap #14 */
#endif
EXTERN LONG gemdos();			/* 0x00044 -- crunts1.s: trap #1 */

/*	BIOS	(trap13)	*/
#define	Bconstat(a)	bios(1,a)
#define	Bconin(a)	bios(2,a)
#define	Bconout(a,b)	bios(3,a,b)
#define	Rwabs(a,b,c,d,e)	bios(4,a,b,c,d,e)
#define	Setexc(a,b)	bios(5,a,b)
#define	Bcostat(a)	bios(8,a)
#define	Mediach(a)	bios(9,a)
#define	Drvmap()	bios(10)
#define	Getshift()	bios(11)

/*	XBIOS	(trap14)	*/
#define	Initmous(a,b,c)	xbios(0,a,b,c)
#define	Physbase()	xbios(2)
#define	Logbase()	xbios(3)
#define	Getrez()	(int)xbios(4)
#define	Setscreen(a,b,c)	xbios(5,a,b,c)
#define	Setpallete(a)	xbios(6,a)
#define	Setcolor(a,b)	xbios(7,a,b)
#define	Floprd(a,b,c,d,e,f,g)	xbios(8,a,b,c,d,e,f,g)
#define	Flopwr(a,b,c,d,e,f,g)	xbios(9,a,b,c,d,e,f,g)
#define	Flopfmt(a,b,c,d,e,f,g,h,i)	xbios(10,a,b,c,d,e,f,g,h,i)
#define	Midiws(a,b)	xbios(12,a,b)
#define	Mfpint(a,b)	xbios(13,a,b)
#define	Iorec(a)	xbios(14,a)
#define	Rsconf(a,b,c,d,e,f)	xbios(15,a,b,c,d,e,f)
#define	Keytbl(a,b,c)	xbios(16,a,b,c)
#define	Protobt(a,b,c,d)	xbios(18,a,b,c,d)
#define	Flopver(a,b,c,d,e,f,g)	xbios(19,a,b,c,d,e,f,g)
#define	Prtblk()	xbios(20)	/* WARNING: This Bind Incomplete */
#define	Cursconf(a,b)	xbios(21,a,b)
#define	Settime(a)	xbios(22,a)
#define	Gettime()	xbios(23)
#define	Bioskeys()	xbios(24)
#define	Ikbdws(a,b)	xbios(25,a,b)
#define	Jdisint(a)	xbios(26,a)
#define	Jenabint(a)	xbios(27,a)
#define	Giaccess(a,b)	xbios(28,a,b)
#define	Offgibit(a)	xbios(29,a)
#define	Ongibit(a)	xbios(30,a)
#define	Xbtimer(a,b,c,d)	xbios(31,a,b,c,d)
#define	Dosound(a)	xbios(32,a)
#define	Setprt(a)	xbios(33,a)
#define	Kbdvbase()	xbios(34)
#define	Kbrate(a,b)	xbios(35,a,b)
#define	Vsync()		xbios(37)	/* not in the kit's header */
#define	Supexec(a)	xbios(38,a)	/* not in the kit's header */

/*	GEMDOS	(trap1)		*/
#define	Pterm0()	gemdos(0x0)
#define	Cconin()	gemdos(0x1)
#define	Cconout(a)	gemdos(0x2,a)
#define	Cauxin()	gemdos(0x3)
#define	Cauxout(a)	gemdos(0x4,a)
#define	Cprnout(a)	gemdos(0x5,a)
#define	Crawio(a)	gemdos(0x6,a)
#define	Crawcin()	gemdos(0x7)
#define	Cnecin()	gemdos(0x8)
#define	Cconws(a)	gemdos(0x9,a)
#define	Cconrs(a)	gemdos(0x0a,a)
#define	Cconis()	(int)gemdos(0x0b)
#define	Dsetdrv(a)	gemdos(0x0e,a)
#define	Cconos()	gemdos(0x10)
#define	Cprnos()	gemdos(0x11)
#define	Cauxis()	gemdos(0x12)
#define	Cauxos()	gemdos(0x13)
#define	Dgetdrv()	(int)gemdos(0x19)
#define	Fsetdta(a)	gemdos(0x1a,a)
#define	Super(a)	gemdos(0x20,a)		/* NOTE:This name may change */
#define	Tgetdate()	(int)gemdos(0x2a)
#define	Tsetdate(a)	gemdos(0x2b,a)
#define	Tgettime()	(int)gemdos(0x2c)
#define	Tsettime(a)	gemdos(0x2d,a)
#define	Fgetdta()	gemdos(0x2f)
#define	Sversion()	(int)gemdos(0x30)
#define	Ptermres(a,b)	gemdos(0x31,a,b)
#define	Dfree(a,b)	gemdos(0x36,a,b)
#define	Dcreate(a)	gemdos(0x39,a)
#define	Ddelete(a)	gemdos(0x3a,a)
#define	Dsetpath(a)	gemdos(0x3b,a)
#define	Fattrib(a,b,c)	gemdos(0x43,a,b,c)
#define	Fdup(a)		gemdos(0x45,a)
#define	Fforce(a,b)	gemdos(0x46,a,b)
#define	Dgetpath(a,b)	gemdos(0x47,a,b)
#define	Malloc(a)	gemdos(0x48,a)
#define	Mfree(a)	gemdos(0x49,a)
#define	Mshrink(a,b,c)	gemdos(0x4a,a,b,c)	/* NOTE:Null parameter added */
#define	Pexec(a,b,c,d)	gemdos(0x4b,a,b,c,d)
#define	Fsfirst(a,b)	(int)gemdos(0x4e,a,b)
#define	Fsnext()	(int)gemdos(0x4f)
#define	Fdatime(a,b,c)	gemdos(0x57,a,b,c)

/*
 * The trap numbers the code passes to gemdos() and xbios() by hand:
 * gemdos.c implements the file calls below as functions, and a few other
 * modules skip the kit's macros (see their comments).
 */
#define G_DGETDRV	0x19
#define G_FCREATE	0x3c
#define G_FOPEN		0x3d
#define G_FCLOSE	0x3e
#define G_FREAD		0x3f
#define G_FWRITE	0x40
#define G_FDELETE	0x41
#define G_FSEEK		0x42
#define G_PTERM		0x4c
#define G_FRENAME	0x56
#define X_RANDOM	17
#define X_CURSCONF	21

/*
 * Fseek()'s modes.
 */
#define SEEK_SET	0
#define SEEK_CUR	1
#define SEEK_END	2

/*	Origin's GEMDOS file calls, real functions	*/
EXTERN VOID Pterm();			/* 0x2f72c -- gemdos.c */
EXTERN WORD Fopen();			/* 0x2f744 -- gemdos.c */
EXTERN WORD Fcreate();			/* 0x2f786 -- gemdos.c */
EXTERN WORD Fread();			/* 0x2f7c6 -- gemdos.c */
EXTERN WORD Fwrite();			/* 0x2f7e8 -- gemdos.c */
EXTERN WORD Fclose();			/* 0x2f80a -- gemdos.c */
EXTERN WORD Fdelete();			/* 0x2f822 -- gemdos.c */
EXTERN WORD Frename();			/* 0x2f860 -- gemdos.c */
EXTERN LONG Fseek();			/* 0x2f8ca -- gemdos.c */
EXTERN LONG Fsize();			/* 0x2faee -- fileio.c */

#endif
