#!/usr/bin/env python3

import sys
import struct
import binascii
import os

def processFile(filename):
	data = open(filename,'rb').read()
	offset = 0
	# text.h: LONG th_magic; LONG th_reserved; WORD th_flags; WORD th_count
	magic,textEnd,flags,entryCount = struct.unpack('>4sLHH', data[offset:offset+12])
	if magic != b'TEXT':
		print('Magic is not TEXT, it is %s' % magic)
		sys.exit(1)
	# btxtext.c: th_reserved is where the last string ends
	if textEnd > len(data):
		print('The end of the last string in the header is beyond the end of the file (%d > %d)' % (textEnd, len(data)))
	offset += struct.calcsize('>4sLHH')
	print('%d entries' % (entryCount))
	entryListSize = struct.calcsize('>%dI' % entryCount)
	entries = list(struct.unpack('>%dI' % entryCount, data[offset:offset+entryListSize]))
	offset += entryListSize
	
	for index in range(0, entryCount):
		entryStart = entries[index]
		if index + 1 < entryCount:
			entryData = data[entryStart:entries[index+1]]
		else:
			entryData = data[entryStart:textEnd]
		prefix = '#%d: [' % (index)
		# txtclip (txtrule.c) breaks the line at a backslash
		text = entryData.decode('utf8').replace('\\', '\n' + ' ' * len(prefix))
		print('%s%s]' % (prefix, text))
	print()

rootpath = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Disk Images', 'Omega (Atari ST)', 'Omega - Omega')
for filename in os.listdir(rootpath):
	if filename.endswith(".BTX"):
		print(filename)
		print('=' * len(filename))
		processFile(os.path.join(rootpath,filename))
