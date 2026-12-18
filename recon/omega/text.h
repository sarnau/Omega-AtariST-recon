/*
 * TEXT.H - a text resource's header.
 */
#ifndef TEXT_H
#define TEXT_H

typedef struct {
	LONG th_magic;
	LONG th_reserved;	/* not reserved: the resource's length */
	WORD th_flags;
	WORD th_count;
} TEXTHDR;

#endif
