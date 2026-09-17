#!/usr/bin/env python3

import sys
import struct
import binascii
import os

tokenStr = [ '\t', '+', '-', '<', '<=', '<>', '=', '>', '>=', 'A', 'ACTIVE', 'ALIGN', 'ALIGNED', 'ALIGNMENT', 'ALLY', 'ALLYCODE', 'ALLYDIR', 'ALLYDIST', 'ALLYENEMYDIR', 'ALLYENEMYDIST', 'ALLYENEMYX', 'ALLYENEMYY', 'ALLYHQX', 'ALLYHQY', 'ALLYNUM', 'ALLYX', 'ALLYY', 'ANGLE', 'ARE', 'ARMOR', 'ARMORDAMAGE', 'AT', 'AVAILABLE', 'BACKWARD', 'BEEP', 'BEING', 'BEYOND', 'BRANCH', 'BREAK', 'CLEAR', 'CLOSEST', 'CODE', 'COMMLINK', 'CONDITIONAL', 'COORDINATES', 'COPY', 'COPYCODE', 'COPYDIR', 'COPYDIST', 'COPYENEMYDIR', 'COPYENEMYDIST', 'COPYENEMYX', 'COPYENEMYY', 'COPYNUM', 'COPYX', 'COPYY', 'DATA', 'DEFENSE', 'DESTRUCT', 'DETECT', 'DIRECTION', 'DISTANCE', 'DO', 'DOWN', 'EMPTY', 'ENEMY', 'ENEMYDIST', 'ENEMYHQDIST', 'ENEMYHQX', 'ENEMYHQY', 'ENEMYX', 'ENEMYY', 'ENTER', 'FACE', 'FACING', 'FIRE', 'FOR', 'FORWARD', 'FOUND', 'FROM', 'FUEL', 'FUELLEVEL', 'FUNCTIONAL', 'GET', 'GOSUB', 'GOTO', 'HQ', 'IF', 'INACTIVE', 'INCLUDE', 'INTDAMAGE', 'INTERNAL', 'IS', 'JAM', 'KEY', 'KIT', 'KITSLEFT', 'LABEL', 'LAST', 'LAUNCH', 'LEFT', 'LOCK', 'LOCKED', 'LOWER', 'MOVE', 'MOVEMENT', 'NOT', 'OBJDIST', 'OBJECT', 'OBJTYPE', 'OBJX', 'OBJY', 'OBSTACLEDIST', 'OBSTACLETYPE', 'OBSTACLEX', 'OBSTACLEY', 'OBSTRUCTED', 'OBSTRUCTION', 'OFF', 'ON', 'PRESSED', 'RAISE', 'RANDOM', 'RANDOMNUM', 'RANGE', 'REMAINING', 'REMOTE', 'REMOTESLEFT', 'REPAIR', 'RESULT', 'RESUME', 'RETURN', 'RIGHT', 'ROTATE', 'SCAN', 'SCANDAMAGE', 'SCANDIR', 'SCANNED', 'SCANNER', 'SEARCH', 'SELF', 'SHIELD', 'SIGNAL', 'SPECIAL', 'SWITCH', 'TANK', 'TANKDIR', 'TANKNUM', 'TANKX', 'TANKY', 'TEAM', 'THE', 'THEN', 'TO', 'TRANSMIT', 'TREADDAMAGE', 'TREADS', 'TURN', 'UNAVAILABLE', 'UNLOCK', 'UNLOCKED', 'UP', 'USER', 'VAR', 'WAS', 'WEAPDAMAGE', 'WEAPON', 'WITH', 'WITHIN', 'XY', 'XYDIST' ]

def parse(data):
	optional = False
	str = ''
	for token in data:
		if token < len(tokenStr):
			if optional:
				str += '[%s]' % (tokenStr[token])
			else:
				str += '%s' % tokenStr[token]
			optional = False
		elif token == 0xAB: # skip
			optional = True
		elif token == 0xAC:
			str += '#CONST8'
		elif token == 0xAD:
			str += '#CONST64'
		elif token == 0xAF:
			str += '#LABEL'
		elif token == 0xB0:
			str += '#VAR_NUM'
		elif token == 0xB1:
			str += '#ASSIGNABLE'
		elif token == 0xB2:
			str += '#VAR'
		elif token == 0xB3:
			str += '#COND'
		elif token == 0xB4:
			str += '#KEY'
		elif token == 0xB5:
			str += '#THEN_LABEL'
		else:
			str += '#TOKEN[%#02x]' % (token)
		if token != 0xAB:
			optional = False
		if not optional:
			str += ' '
	return str.strip()
			
			
def processFile(filename):
	offsetTableSize = 0xDA
	data = open(filename,'rb').read()
	if len(data) != 1024:	# rdnsyn.c reads exactly 1024 bytes
		print('Warning: %s is %d bytes, the game expects 1024' % (filename, len(data)))
	dataTable = data[offsetTableSize:]
	offsetsTable = list(struct.unpack('>%dH' % int(offsetTableSize/2),data[:offsetTableSize]))
	for index in range(0, len(offsetsTable)-1):
		entryStart = offsetsTable[index]
		if index + 1 < len(offsetsTable):
			entryData = dataTable[entryStart:offsetsTable[index+1]]
		else:
			entryData = dataTable[entryStart:]
		print('%#04x : %s' % (index, parse(entryData)))
		

rootpath = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Disk Images', 'Omega (Atari ST)', 'Omega - Omega')
for filename in os.listdir(rootpath):
	if filename.endswith("NEW_SYN.DAT"):
		processFile(os.path.join(rootpath,filename))
