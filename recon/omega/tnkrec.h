/*
 * TNKREC.H - a cybertank's record in the battle's work buffer.
 *
 * rdbatl.c and ldtnk.c lay one of these out per tank in the 15376-byte
 * mempool; tnkptr[t] (0x39230) points at tank t's and tnkend[t] (0x39234)
 * past the program that follows it.  The record is 170 bytes -- rdbatl.c
 * and rstbatl.c read and write it whole with sizeof -- and the tank's
 * program is loaded straight behind it, so tr_mem, its last member, is the
 * start of the program's code and data area and runs on past the record.
 *
 * tr_pc and the eight tr_seg entries point into tr_mem while a battle runs,
 * but a saved battle holds them as offsets from tr_mem; rdbatl.c adds tr_mem
 * back after reading and rstbatl.c subtracts it before writing.  They are
 * LONGs so both forms fit; simexec.c casts tr_pc to fetch through it.
 *
 * Offsets are the ones the image uses.  No code refers to the two pad runs;
 * they only travel with the record when rdbatl.c and rstbatl.c read and write
 * it whole.
 */
#ifndef TNKREC_H
#define TNKREC_H

struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 -- not referenced */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per chassis
					   choice: the .TN header's bytes 2..6 */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item: the
					   .TN header's bytes 7..15 */
	BYTE	tr_pad23[9];		/* 23 -- not referenced */
	LONG	tr_pc;			/* 32 -- the program counter */
	LONG	tr_seg[8];		/* 36 -- the DO/GOSUB return stack */
	BYTE	tr_wait;		/* 68 -- cycles still owed for the last opcode:
					   the opcodes load it (move.b #n,68(a0)) and
					   the battle loop counts it down (0x1c51e) */
	BYTE	tr_depth;		/* 69 -- how deep the return stack is: bumped
					   at 0x19b28, dropped at 0x1b192 */
	BYTE	tr_reg[98];		/* 70 -- the register file, the OCPL variables:
					   INVGet (0x2cdde) reads register n as
					   tr_reg[n] */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

#endif
