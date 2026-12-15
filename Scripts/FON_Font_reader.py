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
# The Amiga ships half a font: its 1024-byte OMEGA.FON is exactly the odd bytes
# of the ST's, the same 128 glyphs at 8 rows instead of 16, so there is only one
# form to draw and ldfont.c would refuse the file on the ST.
def processFile(filename, outname, firstRow, rowStep, xScale, ch_height=ch_height):
	data = open(filename,'rb').read()
	ch_dheight = int(ch_height / rowStep) # destination height
	ch_dwidth = ch_width * xScale # destination width
	img = Image.new('RGB', (ch_dwidth * ch_perLine, int(ch_count * ch_dheight / ch_perLine)), color = 'white')
	draw = ImageDraw.Draw(img)
	for character in range(0,ch_count):
		cd = data[character * ch_height:(character + 1) * ch_height]
		if len(cd) < ch_height:
			raise SystemExit('%s: %d bytes, too short for %d glyphs of %d rows'
			    % (filename, len(data), ch_count, ch_height))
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

import omega_disk

# The Atari ST tree by default; --platform amiga|mac or --root PATH.
rootpath = omega_disk.data_root()
fontfile = os.path.join(rootpath,'OMEGA.FON')
if not os.path.exists(fontfile):
	# The Macintosh keeps its font in the application's resources, not in a
	# file of its own, so there is nothing here to read.
	raise SystemExit('no OMEGA.FON in %s' % rootpath)
rows = len(open(fontfile,'rb').read()) // ch_count
if rows == ch_height: # the ST's 16-row glyphs, drawn both ways
	processFile(fontfile, 'OMEGA.png', 1, 2, 1) # colour: odd rows
	processFile(fontfile, 'OMEGA_mono.png', 0, 1, 2) # mono: all rows, doubled
elif rows == ch_height // 2: # the Amiga's 8-row glyphs
	print('8 rows a glyph: the odd rows of the ST font, drawn once')
	processFile(fontfile, 'OMEGA.png', 0, 1, 1, rows)
else:
	raise SystemExit('%s: %d bytes is not %d glyphs of 8 or 16 rows'
	    % (fontfile, rows * ch_count, ch_count))
