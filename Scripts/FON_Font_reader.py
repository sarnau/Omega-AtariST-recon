#!/usr/bin/env python3

import binascii
import os
from PIL import Image, ImageDraw

ch_count = 128 # number of characters in the font file
ch_width = 8 # width of a single character in the font file in pixel
ch_height = 16 # height of a single character in the font file in pixel
ch_perLine = 16 # number of characters per line

# drwchar.c: the colour screen (320x200) draws the 8 odd rows 1,3,...,15 of a glyph,
# the mono screen (640x400) draws all 16 rows, each pixel doubled horizontally (dblbits).
def processFile(filename, outname, firstRow, rowStep, xScale):
	data = open(filename,'rb').read()
	ch_dheight = int(ch_height / rowStep) # destination height
	ch_dwidth = ch_width * xScale # destination width
	img = Image.new('RGB', (ch_dwidth * ch_perLine, int(ch_count * ch_dheight / ch_perLine)), color = 'white')
	draw = ImageDraw.Draw(img)
	for character in range(0,ch_count):
		cd = data[character * ch_height:(character + 1) * ch_height]
		#print('%02x %s' % (character, binascii.hexlify(cd).decode('utf8')))
		# move the characters to the right place
		if character < 0x60:
			cindex = character + 0x20
		else:
			cindex = character - 0x60
		chy = int(cindex / ch_perLine) * ch_dheight
		chx = (cindex % ch_perLine) * ch_dwidth
		cy = 0
		for ci in range(firstRow, ch_height, rowStep):
			for cx in range(0,ch_dwidth):
				if cd[ci] & (1 << (7 - int(cx / xScale))): # bit 7 is the leftmost pixel
					color = (0,0,0)
				else:
					color = (255,255,255)
				draw.point([(cx + chx, cy + chy)], color)
			cy = cy + 1
	img.save(outname)

rootpath = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Disk Images', 'Omega (Atari ST)', 'Omega - Omega')
processFile(os.path.join(rootpath,'OMEGA.FON'), 'OMEGA.png', 1, 2, 1) # colour: odd rows
processFile(os.path.join(rootpath,'OMEGA.FON'), 'OMEGA_mono.png', 0, 1, 2) # mono: all rows, doubled
