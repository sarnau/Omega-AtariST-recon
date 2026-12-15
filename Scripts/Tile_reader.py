#!/usr/bin/env python3

import sys
import struct
import os
import binascii
from PIL import Image, ImageDraw

import omega_disk

# The Atari ST tree by default; --platform amiga|mac or --root PATH.
rootpath = omega_disk.data_root()

# th_type (recon/omega/tile.h): the format in the low nibble, 0x80 for a one-plane body
TY_COPY = 0 # planes
TY_COPYB = 1 # planes, a byte at a time
TY_MASK = 2 # a mask plane, then the planes
TY_MASKB = 3 # the same, a byte at a time
TY_RLE = 5 # run-length rows
TY_PACKED = 7 # a packed header, then rleplot per plane
TY_COMP = 8 # composite, 4-byte records (type & TY_COMPMASK)
TY_COMPMASK = 10
TY_PALETTE = 10 # a 64-byte colour block
TY_COMP6 = 13 # composite, 6-byte records
TY_TALL = 14 # a masked body over a plain last 36 rows
TY_SPLIT = 15 # a masked top over a plain bottom
TY_KIND = 15
TY_MONO = 0x80

NUMPLAN = 4 # numplan() in low resolution
PIXSHFT = 3 # pixshft() in low resolution: a width byte is 8 pixels

class OmegaTile:
	image = None
	xOffset = 0
	yOffset = 0
	version = 0
	def __init__(self, image, xOffset, yOffset, version):
		self.image = image
		self.xOffset = xOffset
		self.yOffset = yOffset
		self.version = version

class OmegaCanvas:
	# The ST screen, a bitplane at a time: (y,x) -> [plane 0..3 bits]. A pixel
	# no tile wrote to stays out of the dictionary and comes out transparent.
	def __init__(self):
		self.pixels = {}
		self.bounds = None # (top, left, bottom, right) of every body drawn

	def addRect(self, y, x, height, width):
		if self.bounds == None:
			self.bounds = (y, x, y + height, x + width)
		else:
			top,left,bottom,right = self.bounds
			self.bounds = (min(top, y), min(left, x), max(bottom, y + height), max(right, x + width))

	def plotByte(self, y, x, plane, value, keep=0x00):
		# *dp = *dp & keep | value, as bltbcpy/bltbmsk do (a keep bit leaves the screen alone)
		for bit in range(0, 8):
			m = 0x80 >> bit
			if keep & m and not value & m:
				continue
			bits = self.pixels.setdefault((y, x + bit), [0,0,0,0])
			bits[plane] = 1 if value & m else 0

	def image(self, colorTable):
		top,left,bottom,right = self.bounds
		img = Image.new('RGBA', (right - left, bottom - top), color = (0,0,0,0))
		for (y,x),bits in self.pixels.items():
			if top <= y < bottom and left <= x < right:
				col = bits[0] | bits[1] << 1 | bits[2] << 2 | bits[3] << 3
				img.putpixel((x - left, y - top), colorTable[col])
		return img

class OmegaTileLibrary:

	DEBUG = False

	tileLibraries = {}
	currentColorTable = []

	def setup_colors(self, filename, tileIndex):
		colors = self.loadTileLibrary(filename, tileIndex)
		self.currentColorTable = []
		for cc in colors:
			col = [] # alpha (no transparency)
			for rgb in cc:
				col.append(rgb)
			col.append(0xFF) # nothing is transparent by default
			self.currentColorTable.append(tuple(col))
		self.currentColorTable = tuple(self.currentColorTable)

	def decompressRLE(self, data, offset, count):
		# unrle (gfxasm.s): PackBits runs until count bytes of control-plus-payload
		# have been consumed; the last run may write past count.
		buf = []
		while True:
			b = data[offset]
			offset += 1
			if b & 0x80:
				used = (256 - b) & 0xFF
				buf += [data[offset]] * (used + 1)
				offset += 1
			else:
				used = b
				buf += data[offset:offset + used + 1]
				offset += used + 1
			count -= used + 1
			if count <= 0:
				return buf,offset

	def rleplot(self, canvas, plane, rows, width, data, mp, sp, inputY, inputX):
		# rleplot.c, unclipped (left 0, wide = width). mp is the opcode stream,
		# sp the pixel stream. Transparency comes from the opcodes: a 0x00|n run
		# steps over the screen and a 0x40|n run writes only its mask's bits.
		for y in range(0, rows):
			x = inputX
			w = width
			c = data[mp]
			mp += 1
			n = c & 0x3F
			while True:
				if c & 0x80:
					if c & 0x40: # 0xC0|n: n literal bytes
						if n > w:
							for i in range(0, w):
								canvas.plotByte(inputY + y, x + 8 * i, plane, data[sp + i])
							sp += n
							break
						w -= n
						for i in range(0, n):
							canvas.plotByte(inputY + y, x + 8 * i, plane, data[sp + i])
						sp += n
					else: # 0x80|n: one byte n times
						b = data[sp]
						sp += 1
						for i in range(0, min(n, w)):
							canvas.plotByte(inputY + y, x + 8 * i, plane, b)
						if n > w:
							break
						w -= n
				else:
					if c & 0x40: # 0x40|n: n masked bytes, *dp = *dp & ~b | *sp & b
						for i in range(0, min(n, w)):
							b = data[mp + i]
							canvas.plotByte(inputY + y, x + 8 * i, plane, data[sp + i] & b, ~b & 0xFF)
						mp += n
						sp += n
						if n > w:
							break
						w -= n
					else: # 0x00|n: n transparent bytes; 0x00: end of row
						if not n:
							mp -= 1
							break
						if n > w:
							break
						w -= n
				x += 8 * n
				c = data[mp]
				mp += 1
				n = c & 0x3F
			while True: # run the opcodes out to the row's terminator
				c = data[mp]
				mp += 1
				if c & 0x80:
					if c & 0x40:
						sp += c & 0x3F
					else:
						sp += 1
				elif c & 0x40:
					mp += c & 0x3F
					sp += c & 0x3F
				elif not c:
					break
		return sp

	def renderBody(self, indent, index, canvas, data, offset, entryEnd, rows, width, inputY, inputX, version):
		# Trender (trender.c), unclipped. Returns False for a type that draws nothing.
		planes = 1 if version & TY_MONO else NUMPLAN
		kind = version & TY_KIND
		if kind == TY_TALL:
			if rows > 36:
				self.renderBody(indent, index, canvas, data, offset, entryEnd, rows - 36, width, inputY, inputX, TY_MONO | TY_MASK)
			self.renderBody(indent, index, canvas, data, offset + 2 * width * (rows - 36), entryEnd, 36, width, inputY + rows - 36, inputX, TY_MONO | TY_COPY)
			return True
		if kind == TY_SPLIT:
			if planes == 1:
				top = 42 if PIXSHFT == 3 else 24
				size = 2 * width * (rows - top)
				mono = TY_MONO
			else:
				top = 24
				size = 5 * width * (rows - top)
				mono = 0
			if rows > top:
				self.renderBody(indent, index, canvas, data, offset, entryEnd, rows - top, width, inputY, inputX, TY_MASK + mono)
			self.renderBody(indent, index, canvas, data, offset + size, entryEnd, top, width, inputY + rows - top, inputX, TY_COPY + mono)
			return True
		size = rows * width
		if kind == TY_COPY or kind == TY_COPYB: # planes: 4-bit color
			for plane in range(0, planes):
				for y in range(0, rows):
					for x in range(0, width):
						canvas.plotByte(inputY + y, inputX + 8 * x, plane, data[offset + (plane * size) + y * width + x])
		elif kind == TY_MASK or kind == TY_MASKB: # a mask plane (bit set: transparent), then the planes
			for plane in range(0, planes):
				for y in range(0, rows):
					for x in range(0, width):
						canvas.plotByte(inputY + y, inputX + 8 * x, plane, data[offset + ((plane + 1) * size) + y * width + x], data[offset + y * width + x])
		elif kind == TY_RLE: # Trle (tplane.c): each row PackBits compressed, 4-bit/pixel chunky
			n = width * planes
			overrun = 0
			for y in range(0, rows):
				row,offset = self.decompressRLE(data, offset, n)
				overrun = max(overrun, len(row) - n) # the rest of the 160-byte row buffer
				# toplane: nibble bit p goes to plane p, the high nibble is the left pixel
				pixels = [[0] * width for _ in range(0, 4)]
				for x in range(0, n >> 2):
					l = struct.unpack('>L', bytes(row[x * 4:x * 4 + 4]))[0]
					for bit in range(0, 32):
						if l & (1 << bit):
							pixels[bit & 3][x] |= 1 << (bit >> 2)
				for plane in range(0, planes):
					for x in range(0, width):
						canvas.plotByte(inputY + y, inputX + 8 * x, plane, pixels[plane][x])
			if offset > entryEnd or offset < entryEnd - 1: # the tiles are padded to an even length

				print(' ' * indent + '### Index #%d : RLE data ends at %d, the tile at %d (longest row overrun %d) ###' % (index, offset, entryEnd, overrun))
		elif kind == TY_PACKED: # a two-word header, then rleplot per plane
			imgOffset,planeSize = struct.unpack('>HH', data[offset:offset+4])
			rle = offset + 4
			sp = rle + imgOffset
			for plane in range(0, planes):
				self.rleplot(canvas, plane, rows, width, data, rle, sp, inputY, inputX)
				sp += planeSize
		else: # Tplane has no case for it
			return False
		canvas.addRect(inputY, inputX, rows, width * 8)
		return True

	def processEntry(self, indent, index, entries,entryCount,blobData, inputY, inputX, canvas):
		# Tdrawp (tdraw.c): draw tile index with its hot spot at inputY, inputX
		if index + 1 >= entryCount:
			print(' ' * indent + '### Index #%d does not exist ###' % index)
			return None
		entryStart = entries[index]
		data = blobData[entryStart:entries[index+1]]
		height,yOffset,xOffset,widthInBytes,version = struct.unpack('>hhhBB', data[:8])
		data = data[8:]
		offset = entryStart + 8 # the body, in blobData
		kind = version & TY_KIND
		inputX -= xOffset
		if kind == TY_PALETTE and not canvas: # color palette
			# setpal.c: sixteen entries of an unused byte, then red, green, blue on 0..255.
			# The ST keeps 3 bits a gun, value / 36; that level is scaled back to 0..255
			# as level * 255 // 7 so black and white stay 0 and 255.
			colors = []
			for i in range(0, 16):
				colors.append(tuple((c // 36) * 255 // 7 for c in data[i * 4 + 1:i * 4 + 4]))
			if self.DEBUG:
				print(' ' * indent + 'Index #%d : PALETTE %s' % (index, colors))
			return colors
		newCanvas = not canvas
		if newCanvas:
			canvas = OmegaCanvas()
		if kind == TY_COMP6 or (kind & TY_COMPMASK) == TY_COMP: # composite (tdrawn.c Tdraw13, Tdraw8)
			elementCount = (yOffset >> 8) & 0xFF
			inputY -= yOffset & 0xFF
			if kind == TY_COMP6:
				recordFormat = '>BBhh' # tile, pad, dy, dx
			else:
				recordFormat = '>BBh' # tile, dy, dx
			recordSize = struct.calcsize(recordFormat)
			if self.DEBUG:
				print(' ' * indent + 'Index #%d : Version:%d %d elements, x:%d,y:%d' % (index, version, elementCount, inputX, inputY))
			for element in range(0, elementCount):
				record = struct.unpack(recordFormat, data[element * recordSize:(element + 1) * recordSize])
				subIndex,yOffs,xOffs = record[0],record[-2],record[-1]
				if self.DEBUG:
					print(' ' * indent + ' Sub Index #%d : x:%d,y:%d' % (subIndex,inputX + xOffs,inputY + yOffs))
				self.processEntry(indent + 2, subIndex, entries,entryCount,blobData, inputY + yOffs,inputX + xOffs, canvas)
		else: # Tdrawn (tdrawn.c)
			inputY -= yOffset
			if self.DEBUG:
				print(' ' * indent + 'Index #%d : Version:%d %dx%d, x:%d,y:%d' % (index, version, widthInBytes * 8, height, inputX,inputY))
			if kind not in (TY_COPY, TY_COPYB, TY_MASK, TY_MASKB, TY_RLE, TY_PACKED, TY_TALL, TY_SPLIT) or not self.renderBody(indent, index, canvas, blobData, offset, entries[index+1], height, widthInBytes, inputY, inputX, version):
				print(' ' * indent + '### Unsupported Index #%2d : Version:%d (draws nothing) %dx%d, x:%+d,y:%+d len:%d %s' % (index, version, widthInBytes * 8, height, xOffset,yOffset,len(data), binascii.hexlify(data).decode('utf8')))
		if newCanvas and canvas.bounds != None:
			return OmegaTile(canvas.image(self.currentColorTable), xOffset, yOffset, version)
		else:
			return None


	def loadTileLibrary(self, filename, tileIndex=-1):
		data = open(os.path.join(rootpath,filename),'rb').read()
		offset = 0
		magic,fileSize,entryCount = struct.unpack('>4sLH', data[offset:offset+10])
		if magic != b'TLBR':
			print('Magic is not TLBR, it is %s' % magic)
			sys.exit(1)
		if fileSize != len(data):
			print('File size in the header does not match the actual file size (%d != %d)' % (fileSize, len(data)))
		if entryCount & 0x8000:
			entryCount &= 0x7FFF
			print('Huffman encoded data, TABLE.DEC is needed.')
			sys.exit(0)
		entryCount += 1
		offset += struct.calcsize('>4sLH')
		if self.DEBUG:
			print('%s has #%d entries' % (filename,entryCount-1))
		entryListSize = struct.calcsize('>%dI' % entryCount)
		entries = list(struct.unpack('>%dI' % entryCount, data[offset:offset+entryListSize]))
		offset += entryListSize
		# the entry offsets are full 32-bit values (toffset[] is LONG), relative to the end of the offset table
		entries = [entry + offset for entry in entries]
		if self.DEBUG:
			print(entries)

		if tileIndex >= 0:
			if tileIndex >= entryCount - 1:
				print('tileIndex %d > entryCount-1 %d' % (tileIndex, entryCount-1))
				return
			return self.processEntry(0, tileIndex, entries,entryCount,data , 0,0, None) # "render" at Y=0, X=0
		l = []
		for index in range(0, entryCount-1):
			try:
				img = self.processEntry(0, index, entries,entryCount,data , 0,0, None) # "render" at Y=0, X=0
			except IndexError:
				# A tile whose body runs off the end of the file: the file is
				# truncated or damaged, not in a format this does not know.
				# The Amiga CREDITS.TLB is the known case -- the LAMER
				# Exterminator virus destroyed 488 bytes of it; see
				# "Disk Images/Omega (Amiga)/AMIGA.md".
				print('### Index #%2d : body runs past the end of %s (truncated or damaged file)'
				    % (index, filename))
				img = None
			l.append(img)
		return l

	def __init__(self, tlbFiles):
		for filename in tlbFiles:
			if filename == 'CREDITS.TLB': # credits.c
				self.setup_colors(filename, 0)
			elif filename == 'SPLASH.TLB': # splash.c
				self.setup_colors(filename, 0)
			elif filename == 'OMEGA.TLB': # splash.c draws it under SPLASH.TLB's palette
				self.setup_colors('SPLASH.TLB', 0)
			else: # omega.c
				self.setup_colors('ALWAYS.TLB', 0)
			self.tileLibraries[filename] = self.loadTileLibrary(filename)

	def __getitem__(self, filename):
		return self.tileLibraries[filename]

if True:
	tileBase = 'TILES'
	tlbFiles = []
	for filename in sorted(os.listdir(rootpath)):
		if filename.endswith('.TLB'):
			tlbFiles.append(filename)
	tileLibraries = OmegaTileLibrary(tlbFiles)
	for filename in tileLibraries.tileLibraries:
		tileList = tileLibraries.tileLibraries[filename]
		print('# %s' % filename)
		try:
			os.mkdir(tileBase)
		except:
			pass
		basename = os.path.join(tileBase,os.path.splitext(filename)[0])
		try:
			os.mkdir(basename)
		except:
			pass
		for index in range(len(tileList)):
			tile = tileList[index]
			if not tile: # unused tile
				continue
			if isinstance(tile, OmegaTile):
				img = tile.image
				xOffset = tile.xOffset
				yOffset = tile.yOffset
				if isinstance(img, Image.Image):
					print('#%d [%d] %s %s' % (index, tile.version, img.size, (xOffset, yOffset)))
					# using image transform method
					#img = img.transform((16, 16), Image.AFFINE, data =[1,0,-xOffset, 0,1,-(16-yOffset)])
					img.save(os.path.join(basename, '%d.png' % index))
			else:
				print(tile)
				pass
