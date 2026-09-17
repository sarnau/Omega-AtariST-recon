/*
 * BASEPAGE.H - the GEMDOS basepage.
 *
 * Alcyon ships a basepage.h with its CP/M-68K clib declaring "struct b_page":
 * ltpa, htpa, lcode, codelen, ldata, datalen, lbss, bsslen, freelen, then a
 * 20 byte reserved area, two FCBs, and buff[128] holding the command tail.
 * crunts1.s uses exactly that layout: $18 is lbss, $1c is bsslen, $80 is buff.
 *
 * TOS repurposes the reserved area, and the field COMMAND.PRG needs - the
 * environment pointer at offset 44 - sits inside it.  So this is the CP/M
 * structure with the Atari tail filled in, under the names Atari documents.
 * No basepage header ships with the ST kit itself; its startup files use raw
 * offsets with comments.
 *
 * Typed with the BYTE and LONG of portab.h, as the CP/M original is.
 */

struct b_page
{
	BYTE	*p_lowtpa;		/* 0x00  low TPA address	*/
	BYTE	*p_hitpa;		/* 0x04  high TPA address	*/
	BYTE	*p_tbase;		/* 0x08  text segment start	*/
	LONG	 p_tlen;		/* 0x0c  text segment length	*/
	BYTE	*p_dbase;		/* 0x10  data segment start	*/
	LONG	 p_dlen;		/* 0x14  data segment length	*/
	BYTE	*p_bbase;		/* 0x18  bss start, lbss	*/
	LONG	 p_blen;		/* 0x1c  bss length, bsslen	*/
	BYTE	*p_dta;			/* 0x20  disk transfer address	*/
	BYTE	*p_parent;		/* 0x24  parent basepage	*/
	LONG	 p_resrvd;		/* 0x28  reserved		*/
	BYTE	*p_env;			/* 0x2c  environment string	*/
	BYTE	 p_undef[80];		/* 0x30  undefined		*/
	BYTE	 p_cmdlin[128];		/* 0x80  command tail, buff	*/
};
