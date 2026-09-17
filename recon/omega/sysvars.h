/*
 * SYSVARS.H - the TOS system variables OMEGA.PRG reads and writes directly,
 * under their Atari names.  Each is the variable itself, so NFLOPS reads
 * _nflops and CONTERM |= 1 sets its bit.  They live in low memory and are
 * reachable only in supervisor mode.
 */
#ifndef SYSVARS_H
#define SYSVARS_H

#define FLOCK		(*(WORD *) 0x43eL)	/* nonzero: the floppy VBL
						   leaves the FDC alone */
#define NVBLS		(*(WORD *) 0x454L)	/* nvbls: VBL queue slots */
#define VBLQUEUE	(*(LONG **) 0x456L)	/* _vblqueue: the slot array */
#define CONTERM		(*(BYTE *) 0x484L)	/* conterm: bit 0 key click */
#define NFLOPS		(*(WORD *) 0x4a6L)	/* _nflops: floppies TOS found */
#define HZ_200		(*(LONG *) 0x4baL)	/* _hz_200: the 200 Hz tick */

#endif
