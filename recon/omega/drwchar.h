/*
 * DRWCHAR.H - what drwchar.c defines for the other modules.
 */
#ifndef DRWCHAR_H
#define DRWCHAR_H

/*
 * A glyph on the screen, in pixels: 16 wide (the font byte stretched) in
 * medium and high resolution, 8 in low (iscolor); 16 rows high in high
 * resolution (ismono), 8 otherwise.  drwchar() returns the width.
 */
#define GLYPH_W		16
#define GLYPH_W_LOW	8
#define GLYPH_H		8
#define GLYPH_H_MONO	16

EXTERN WORD drwchar();			/* 0x29172 -- plot a glyph, return its advance */

#endif
