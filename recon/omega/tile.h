/*
 * TILE.H - the tile library's file header.
 */
#ifndef TILE_H
#define TILE_H

typedef struct {
	LONG tl_magic;			/* 'TLBR' */
	LONG tl_size;			/* the file's length */
	WORD tl_count;			/* tiles; negative for a Huffman library */
} TLBHDR;

typedef struct {
	WORD	th_rows;			/* height, in pixels */
	WORD	th_y;			/* hot spot, y */
	WORD	th_x;			/* hot spot, x */
	BYTE	th_width;			/* width, before pixshft() */
	BYTE	th_type;
} TILEHDR;

#endif
