#!/usr/bin/env python3

import sys
import struct
import binascii
import os
from PIL import Image, ImageDraw, ImageShow

import omega_disk

# The Atari ST tree by default; --platform amiga|mac or --root PATH.
rootpath = omega_disk.data_root()

colors = (
		(0x00,0x00,0x00),
		(0xFF,0xFF,0xFF),
		(0xAA,0x00,0x00),
		(0xFF,0x55,0x55),
		(0xFF,0xFF,0x55),
		(0x55,0xFF,0x55),
		(0x55,0x55,0xFF),
		(0x00,0x00,0xAA),
		(0x55,0x55,0x55),
		(0xAA,0xAA,0xAA),
		(0xFF,0x55,0xFF),
		(0xAA,0x88,0x00),
		(0x00,0xAA,0x00),
		(0x00,0xAA,0xAA),
		(0xAA,0x00,0xAA),
		(0x55,0xFF,0xFF),
		)
coltab = []
for cc in colors:
	col = [] # alpha (no transparency)
	for rgb in cc:
		col.append(rgb)
	col.append(0xFF) # nothing is transparent by default
	coltab.append(tuple(col))
coltab = tuple(coltab)

def decompressRLE(data):
	buf = []
	offset = 0
	while offset < len(data):
		b = data[offset]
		offset += 1
		if offset == len(data):
			break
		if b & 0x80:
			count = (256 - b)
			while count >= 0:
				buf.append(data[offset])
				count -= 1
			offset += 1
		else:
			count = b
			while count >= 0:
				buf.append(data[offset])
				offset += 1
				if offset == len(data):
					break
				count -= 1
	return bytes(buf)

def processEntry(indent, basename, index, entries,entryCount,blobData, inputY, inputX, img):
	entryStart = entries[index]
	if index + 1 < entryCount:
		data = blobData[entryStart:entries[index+1]]
	else:
		data = blobData[entryStart:]
	height,yOffset,xOffset,widthInBytes,version = struct.unpack('>hhhBB', data[:8])
	inputX -= xOffset
	data = data[8:]
	if version & 0x80: # tile.h TY_MONO: one plane, drawn in ink and paper
		# The Macintosh draws the battlefield in one plane at 24x24; the ST
		# and Amiga use four planes at 16x16.  tile.h's TY_COPY and TY_COPYB
		# are the only kinds the shipped terrain libraries use.
		inputY -= yOffset
		if (version & 0x0f) not in (0, 1):
			print(' ' * indent + '### Index #%2d : mono kind %d is not supported' % (index, version & 0x0f))
			return None
		if not img:
			img = Image.new('RGBA', (widthInBytes * 8, height), color = 'white')
			inputY = 0
			inputX = 0
		draw = ImageDraw.Draw(img)
		for y in range(0, height):
			for x in range(0, widthInBytes * 8):
				bit = data[y * widthInBytes + (x >> 3)] & (1 << (7 - (x & 7)))
				# one plane is ink on paper, not an index into the ST palette
				draw.point([(x + inputX, y + inputY)], (0,0,0) if bit else (255,255,255))
		return img
	if version == 0 or version == 1: # 4 planes: 4-bit color
		inputY -= yOffset
		#print(' ' * indent + 'Index #%d : Version:%d %dx%d, x:%d,y:%d' % (index, version, widthInBytes * 8, height, inputX,inputY))
		planeOffset = widthInBytes * height
		bitsPerPixel = 4
		if not img:
			img = Image.new('RGBA', (widthInBytes * 8, height), color = 'white')
			inputY = 0
			inputX = 0
		draw = ImageDraw.Draw(img)
		for y in range(0, height):
			for x in range(0, widthInBytes * 8):
				xo = x >> 3
				xm = 1 << (7 - (x & 7))
				col = 0
				for plane in range(0, bitsPerPixel):
					if data[y * widthInBytes + (x >> 3) + plane * planeOffset] & xm:
						col |= 1 << plane
				draw.point([(x + inputX, y + inputY)], coltab[col])
		return img
	elif version == 2 or version == 3: # 5 planes: 1-bit mask, 4-bit color
		inputY -= yOffset
		#print(' ' * indent + 'Index #%d : Version:%d %dx%d x:%d,y:%d' % (index, version, widthInBytes * 8, height, inputX,inputY))
		planeOffset = widthInBytes * height
		bitsPerPixel = 5
		if not img:
			img = Image.new('RGBA', (widthInBytes * 8, height), color = 'white')
			inputY = 0
			inputX = 0
		draw = ImageDraw.Draw(img)
		for y in range(0, height):
			for x in range(0, widthInBytes * 8):
				xo = x >> 3
				xm = 1 << (7 - (x & 7))
				col = 0
				for plane in range(0, bitsPerPixel):
					if data[y * widthInBytes + (x >> 3) + plane * planeOffset] & xm:
						col |= 1 << plane
				c = coltab[col >> 1]
				if col & 1:
					c = (c[0],c[1],c[2],0x00)
				draw.point([(x + inputX, y + inputY)], (c))
		return img
	elif version == 5: # RLE compressed 4-bit/pixel image, no planes
		inputY -= yOffset
		#print(' ' * indent + 'Index #%d : Version:%d %dx%d, x:%d,y:%d' % (index, version, widthInBytes * 8, height, inputX,inputY))
		data = decompressRLE(data)
		if len(data) != height * int(widthInBytes * 8 / 2):
			#print(' ' * indent + '### WRONG LENGTH %d != %d ###' % (len(data), height * int(widthInBytes * 8 / 2)))
			sys.exit(0)
		if not img:
			img = Image.new('RGBA', (widthInBytes * 8, height), color = 'white')
			inputY = 0
			inputX = 0
		draw = ImageDraw.Draw(img)
		for y in range(0, height):
			for x in range(0, widthInBytes * 8):
				col = data[y * int(widthInBytes * 8 / 2) + (x >> 1)]
				if (x & 1) == 0:
					col >>= 4
				col &= 0xF
				draw.point([(x + inputX, y + inputY)], coltab[col])
		return img
	elif version == 7: # skip-header: 4 planes: 4-bit color
		inputY -= yOffset
		#print(' ' * indent + 'Index #%d : Version:%d %dx%d, x:%d,y:%d' % (index, version, widthInBytes * 8, height, inputX,inputY))
		imgOffset,planeSize = struct.unpack('>hh', data[:4])
		planeCount = int((len(data) - 4 - imgOffset) / planeSize)
		if not img:
			img = Image.new('RGBA', (widthInBytes * 8, height), color = 'white')
			inputY = 0
			inputX = 0
		draw = ImageDraw.Draw(img)
		lines = []
		for plane in range(0,planeCount):
			compressedData = data[4:4+imgOffset]
			planeData = data[4 + imgOffset + plane * planeSize:]
			poffset = 0
			offset = 0
			lineCount = 0
			newLine = True
			while offset < len(compressedData):
				if newLine:
					newLine = False
					output = []
					outputMask = []
				b = compressedData[offset]
				offset += 1
				if b == 0x00: # line end marker
					newLine = True
					str = ''
					for a in output:
						str += ('0' * 8 + bin(a)[2:])[-8:]
					while len(str) < widthInBytes * 8:
						str += '0'
					while lineCount >= len(lines):
						lines.append(['','','',''])
					lines[lineCount][plane] = str
					lineCount += 1
					continue
				clow6 = b & 0x3F
				codeType = b >> 6
				if codeType == 0: # 0x00…0x3F
					for _ in range(0,b):
						output.append(0x00)
						outputMask.append(0x00)
				elif codeType == 1: # 0x40…0x7F
					for i in range(0,clow6):
						output.append(planeData[i+poffset])
						if i+offset < len(compressedData):
							outputMask.append(compressedData[i+offset])
					poffset += clow6
					offset += clow6
				elif codeType == 2: # 0x80…0xBF
					for i in range(0,clow6):
						output.append(planeData[poffset])
						outputMask.append(0xFF)
					poffset += 1
				elif codeType == 3: # 0xC0…0xFF
					for i in range(0,clow6):
						if i+offset < len(planeData):
							output.append(planeData[i+poffset])
						else:
							output.append(0x00)
						outputMask.append(0xFF)
					poffset += clow6
		for y in range(0,len(lines)):
			for x in range(0,len(lines[y][0])):
				col = 0
				for plane in range(0,planeCount):
					if lines[y][plane][x] == '1':
						col |= 1 << plane
				alpha = 0
				if col != 0:
					alpha = 255
				c = coltab[col]
				draw.point([(x + inputX, y + inputY)], (c[0],c[1],c[2],alpha))
		return img
	elif version == 9: # multi-element
		elementCount = yOffset >> 8
		yOffset &= 0xFF
		inputY -= yOffset
		#print(' ' * indent + 'Index #%d : Version:%d %dx%d x:%d,y:%d' % (index, version, widthInBytes * 8, height, inputX, inputY))
		for element in range(0, elementCount):
			subIndex,yOffs,xOffs = struct.unpack('>BBH', data[element * 4:element * 4+4])
			#print(' ' * indent + ' Sub Index #%d : x:%d,y:%d' % (subIndex,inputX + xOffs,inputY + yOffs))
			processEntry(indent + 2, basename, subIndex, entries,entryCount,blobData, inputY + yOffs,inputX + xOffs, img) # "render" at Y=0, X=0
		return img

	elif version == 10: # color palette
		col = {}
		for index in range(0, len(data), 4):
			col[data[index]] = (data[index+1],data[index+2],data[index+3])
		#print(' ' * indent + 'Index #%d : PALETTE %s' % (index, col))
	else:
		#print(' ' * indent + '### Unknown Index #%2d : Version:%d %dx%d, x:%+d,y:%+d len:%d %s' % (index, version, widthInBytes * 8, height, xOffset,yOffset,len(data), binascii.hexlify(data).decode('utf8')))
		pass

def processFile(filename):
	basename = os.path.splitext(filename)[0]
	data = open(filename,'rb').read()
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
	#print('%s has #%d entries' % (filename,entryCount-1))
	entryListSize = struct.calcsize('>%dI' % entryCount)
	entries = list(struct.unpack('>%dI' % entryCount, data[offset:offset+entryListSize]))
	offset += entryListSize
	# the entry offsets are relative to the end of the header and the upper word is ignored
	entries = [(entry & 0xFFFF) + offset for entry in entries]
	
	tlbImages = []
	for index in range(0, entryCount-1):
		#screenImage = Image.new('RGBA', (320, 200), color = 'black')
		img = processEntry(0, basename, index, entries,entryCount,data , 0,0, 0)# screenImage) # "render" at Y=0, X=0
		tlbImages.append(img)
	return tlbImages


terrainTiles = processFile(os.path.join(rootpath,'TERRAIN.TLB'))
# A square is 16x16 on the ST and the Amiga and 24x24 on the Macintosh, so
# take the size from the art rather than assuming it.
drawn = [t for t in terrainTiles if t is not None]
if not drawn:
	raise SystemExit('no terrain tile in %s could be drawn' % rootpath)
tileWidth, tileHeight = drawn[0].size

mapBase = 'MAPS'
try:
	os.mkdir(mapBase)
except:
	pass

MAP_SIZE = 64 * 64	# sizeof(fldmap)
FM_CODE = 0x7f		# the terrain code; bit 7 (FM_TANK) marks a tank on the square

def loadMap(filename,basename):
	print(filename)
	# the game reads 4096 bytes and rejects the field unless it got all of them (rdfld.c)
	themap = open(os.path.join(rootpath,filename),'rb').read(MAP_SIZE)
	if len(themap) != MAP_SIZE:
		print('%s: invalid battlefield, read %d bytes instead of %d, skipped' % (filename,len(themap),MAP_SIZE))
		return
	img = Image.new('RGB', (64 * tileWidth, 64 * tileHeight), color = 'white')
	for y in range(0,64):
		for x in range(0,64):
			tile = terrainTiles[themap[x + y * 64] & FM_CODE]
			if tile is None: # a tile the library does not carry or could not draw
				continue
			img.paste(tile, (x * tileWidth,y * tileHeight))
	img.save(os.path.join(mapBase,'%s.png' % (basename)))

# the shipped .FL fields sit in the root, the saved .FLD fields in USER/
# (the Macintosh keeps its user files in a sibling directory, so walk those too)
# A map is named by its path under the tree it came from; a tree beside the
# data one (the Macintosh's OMEGA_USER) adds its own name, so the two cannot
# collide.
mapFiles = []
for searchRoot in omega_disk.search_roots():
	prefix = '' if searchRoot == rootpath else os.path.basename(searchRoot) + os.sep
	for dirpath, dirnames, filenames in os.walk(searchRoot):
		dirnames.sort()
		for filename in filenames:
			if os.path.splitext(filename)[1].upper() in ('.FL','.FLD'):
				full = os.path.join(dirpath,filename)
				mapFiles.append((prefix + os.path.relpath(full,searchRoot), full))
usedNames = set()
for (name,filename) in sorted(mapFiles):
	(basename,ext) = os.path.splitext(name)
	basename = basename.replace(os.sep,'_')
	if basename in usedNames:
		basename += '_' + ext[1:]
	usedNames.add(basename)
	loadMap(filename,basename)
