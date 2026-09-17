#!/usr/bin/env python3

import sys
import struct
import binascii
import os

rootpath = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Disk Images', 'Omega (Atari ST)', 'Omega - Omega')

# row 0 is no scanner angle: it is the obstruction detector's single-square ray
# (doscan.c: range = 0, n = 3); rows 1-4 are the scanner angles (batlset.c)
angleTab = ['DETECT','30º','45º','60º','90º']
# the game's headings run clockwise from north, the odd ones are the diagonals
# (commons.h DIR_N..DIR_NW, operand.c simdrow/simdcol)
dirTab = ['N','NE','E','SE','S','SW','W','NW']
DIR_DIAG = 1
def processScantbl(filename):
	data = open(filename,'rb').read()
	for angle in range(0,5):
		for dir in range(0,8):
			offset = struct.unpack('>H',data[(angle * 8 + dir) * 2:(angle * 8 + dir + 1) * 2])[0]
			print('ANGLE %s, DIRECTION:%s' % (angleTab[angle], dirTab[dir]))
			l = []
			offset += 0x50
			while True:
				val = struct.unpack('>1b',data[offset:offset + 1])[0]
				l.append(val)
				if val == -0x80:
					break
				offset += 1
			#print(l)
			soffs = 0
			# the ray's two end squares relative to the tank; the distance is
			# the square count max(|row|,|col|) of the end squares (doscan.c's
			# found distance), so on diagonal streams one square can take two records;
			# printed as left/right when the two end squares differ
			leftY = leftX = rightY = rightX = 0
			while soffs < len(l):
				if (l[soffs] & 0xF0) == 0x80:
					soffs = l[soffs] & 0xF
					print('JUMP %d' % soffs)
					break
				leftY += l[soffs+0]
				leftX += l[soffs+1]
				rightY += l[soffs+2]
				rightX += l[soffs+3]
				leftDistance = max(abs(leftY),abs(leftX))
				rightDistance = max(abs(rightY),abs(rightX))
				if leftDistance == rightDistance:
					distance = '%d' % leftDistance
				else:
					distance = '%d/%d' % (leftDistance,rightDistance)
				print('%s Y:%d,X:%d - Y:%d,X:%d' % (distance, l[soffs+0],l[soffs+1],l[soffs+2],l[soffs+3]))
				soffs += 4
		print('-' * 30)

if False:
	for filename in os.listdir(rootpath):
		if filename.endswith("SCANTBL.DAT"):
			processScantbl(os.path.join(rootpath,filename))

FIELD_SIZE = 20

tankX = int(FIELD_SIZE/2)
tankY = int(FIELD_SIZE/2)

field = [' '] * (FIELD_SIZE * FIELD_SIZE)
def printField():
	print('   ',end='')
	for x in range(FIELD_SIZE):
		print('%d' % (x % 10), end='')
	print()
	for y in range(FIELD_SIZE):
		print('%2d ' % y, end='')
		for x in range(FIELD_SIZE):
			print(field[x + FIELD_SIZE * y],end='')
		print()

def setField(x,y,ch,force=False):
	if field[x + FIELD_SIZE * y] == ' ' or force:
		field[x + FIELD_SIZE * y] = ch
	
def SIM_clip_to_battlefield(x,y):
	if x < 0:
		x = 0
	elif x > FIELD_SIZE-1:
		x = FIELD_SIZE-1
	if y < 0:
		y = 0
	elif y > FIELD_SIZE-1:
		y = FIELD_SIZE-1
	return (x,y)


def SIM_calc_line_to_destination(startX,startY,midX,midY,endX,endY):
	dy = abs(startY - endY)
	dx = abs(startX - endX)
	if dy < dx:
		val = abs(midX - endX)
		if val != 0:
			val -= 1
			if startX < endX:
				midX = endX - val
			else:
				midX = endX + val
			dx = int((val * dy + (dx >> 1)) / dx)
			if startY < endY:
				midY = endY - dx
			else:
				midY = endY + dx
	else:
		val = abs(midY - endY)
		if val != 0:
			val -= 1
			if startY < endY:
				midY = endY - val
			else:
				midY = endY + val
			dy = int((val * dx + (dy >> 1)) / dy)
			if startX < endX:
				midX = endX - dy
			else:
				midX = endX + dy
	return (midX,midY)


def SIM_scan_follow_lightofsight(y,x,destinationY,destinationX):
	tankX = x
	tankY = y
	while True:
		(x,y) = SIM_calc_line_to_destination(tankX,tankY,x,y,destinationX,destinationY)
		if y == destinationY and x == destinationX:
			return False
		#if ((gBattlefield[x + y * 64)] & 0x80U) != 0:
		#	return True
#		if gSimBattlefieldTile2Type[gBattlefield[x + (y << 6)]] >= OBJECT_TYPE_TREE:
#			break
	return True

setField(tankX,tankY,'T')
scanDir = 0 & 7
scanningAngle = 3
scanningRange = 7
shieldUp = False
print('ANGLE %s, DIRECTION:%s' % (angleTab[scanningAngle], dirTab[scanDir]))
# the game's ray count (doscan.c): the scan range, halved with the shield up,
# doubled on a diagonal; the obstruction detector (row 0) always casts 3 rays
if scanningAngle == 0:
	rayCount = 3
else:
	rayCount = scanningRange
	if shieldUp:
		rayCount >>= 1
	if scanDir & DIR_DIAG:
		rayCount <<= 1

scantblFileData = open(os.path.join(rootpath,'SCANTBL.DAT'),'rb').read()
scantableStartOffset = struct.unpack('>H',scantblFileData[(scanningAngle * 8 + scanDir) * 2:(scanningAngle * 8 + scanDir + 1) * 2])[0]
scanTable = struct.unpack('>%db' % len(scantblFileData[0x50:]),scantblFileData[0x50:])
leftTileX = tankX
leftTileY = tankY
rightTileX = tankX
rightTileY = tankY
scantablePos = scantableStartOffset
for _ in range(rayCount):
	if (scanTable[scantablePos] & 0xf0) == 0x80:
		scantablePos = scantableStartOffset + (scanTable[scantablePos] & 0xF)
	leftTileY += scanTable[scantablePos]
	leftTileX += scanTable[scantablePos + 1]
	rightTileY += scanTable[scantablePos + 2]
	rightTileX += scanTable[scantablePos + 3]
	scantablePos = scantablePos + 4
	(leftTileX,leftTileY) = SIM_clip_to_battlefield(leftTileX,leftTileY)
	(rightTileX,rightTileY) = SIM_clip_to_battlefield(rightTileX,rightTileY)
	setField(leftTileX,leftTileY,'l')
	setField(rightTileX,rightTileY,'r')
	y = leftTileY
	x = leftTileX
	while True:
		if y < rightTileY:
			y += 1
		elif rightTileY < y:
			y -= 1
		elif x == rightTileX:
			break
		if x < rightTileX:
			x += 1
		elif rightTileX < x:
			x -= 1
		setField(x,y,'.')
	# scanning complete outside of the field
	if leftTileY == 0 and rightTileY == 0:
		break
	if leftTileX == 0 and rightTileX == 0:
		break
	if leftTileY >= FIELD_SIZE-1 and rightTileY >= FIELD_SIZE-1:
		break
	if leftTileX >= FIELD_SIZE-1 and rightTileX >= FIELD_SIZE-1:
		break
printField()
