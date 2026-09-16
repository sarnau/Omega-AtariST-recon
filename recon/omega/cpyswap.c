/*
 * CPYSWAP.C - the buffered block copy/exchange, at 0x2cee4.
 *
 * Copies src to dest, or exchanges the two when swap is set, in chunks that
 * fit the 512-byte frame buffer.  The buffer is why the exchange needs no
 * second allocation: a chunk of dest is parked in it before src overwrites
 * dest, then written back over src.
 */
#include "portab.h"

EXTERN VOID memmove_src2dest();			/* 0x30894 */

VOID cpyswap(src, dest, len, swap)
BYTE *src;
BYTE *dest;
WORD len;
BYTE swap;
{
	WORD copylen;
	BYTE buf[512];

	while (len)
	{
		if (len < 512)
			copylen = len;
		else
			copylen = 512;
		if (swap)
			memmove_src2dest(dest, buf, copylen);
		memmove_src2dest(src, dest, copylen);
		if (swap)
			memmove_src2dest(buf, src, copylen);
		len -= copylen;
		src += copylen;
		dest += copylen;
	}
}
