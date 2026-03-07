#!/usr/bin/env python3

import sys
import struct
import binascii
import os

tokenStr = [ '\t', '+', '-', '<', '<=', '<>', '=', '>', '>=', 'A', 'ACTIVE', 'ALIGN', 'ALIGNED', 'ALIGNMENT', 'ALLY', 'ALLYCODE', 'ALLYDIR', 'ALLYDIST', 'ALLYENEMYDIR', 'ALLYENEMYDIST', 'ALLYENEMYX', 'ALLYENEMYY', 'ALLYHQX', 'ALLYHQY', 'ALLYNUM', 'ALLYX', 'ALLYY', 'ANGLE', 'ARE', 'ARMOR', 'ARMORDAMAGE', 'AT', 'AVAILABLE', 'BACKWARD', 'BEEP', 'BEING', 'BEYOND', 'BRANCH', 'BREAK', 'CLEAR', 'CLOSEST', 'CODE', 'COMMLINK', 'CONDITIONAL', 'COORDINATES', 'COPY', 'COPYCODE', 'COPYDIR', 'COPYDIST', 'COPYENEMYDIR', 'COPYENEMYDIST', 'COPYENEMYX', 'COPYENEMYY', 'COPYNUM', 'COPYX', 'COPYY', 'DATA', 'DEFENSE', 'DESTRUCT', 'DETECT', 'DIRECTION', 'DISTANCE', 'DO', 'DOWN', 'EMPTY', 'ENEMY', 'ENEMYDIST', 'ENEMYHQDIST', 'ENEMYHQX', 'ENEMYHQY', 'ENEMYX', 'ENEMYY', 'ENTER', 'FACE', 'FACING', 'FIRE', 'FOR', 'FORWARD', 'FOUND', 'FROM', 'FUEL', 'FUELLEVEL', 'FUNCTIONAL', 'GET', 'GOSUB', 'GOTO', 'HQ', 'IF', 'INACTIVE', 'INCLUDE', 'INTDAMAGE', 'INTERNAL', 'IS', 'JAM', 'KEY', 'KIT', 'KITSLEFT', 'LABEL', 'LAST', 'LAUNCH', 'LEFT', 'LOCK', 'LOCKED', 'LOWER', 'MOVE', 'MOVEMENT', 'NOT', 'OBJDIST', 'OBJECT', 'OBJTYPE', 'OBJX', 'OBJY', 'OBSTACLEDIST', 'OBSTACLETYPE', 'OBSTACLEX', 'OBSTACLEY', 'OBSTRUCTED', 'OBSTRUCTION', 'OFF', 'ON', 'PRESSED', 'RAISE', 'RANDOM', 'RANDOMNUM', 'RANGE', 'REMAINING', 'REMOTE', 'REMOTESLEFT', 'REPAIR', 'RESULT', 'RESUME', 'RETURN', 'RIGHT', 'ROTATE', 'SCAN', 'SCANDAMAGE', 'SCANDIR', 'SCANNED', 'SCANNER', 'SEARCH', 'SELF', 'SHIELD', 'SIGNAL', 'SPECIAL', 'SWITCH', 'TANK', 'TANKDIR', 'TANKNUM', 'TANKX', 'TANKY', 'TEAM', 'THE', 'THEN', 'TO', 'TRANSMIT', 'TREADDAMAGE', 'TREADS', 'TURN', 'UNAVAILABLE', 'UNLOCK', 'UNLOCKED', 'UP', 'USER', 'VAR', 'WAS', 'WEAPDAMAGE', 'WEAPON', 'WITH', 'WITHIN', 'XY', 'XYDIST' ]

def specialCode(token):
	if token == 0xAC:
		return '#CONST(8:DIRECTION)'
	elif token == 0xAD:
		return '#CONST(64:BATTLEFIELD)'
	elif token == 0xAF:
		return '#LABEL'
	elif token == 0xB0:
		return '#VAR_NUM'
	elif token == 0xB1:
		return '#ASSIGNABLE'
	elif token == 0xB2:
		return '#VAR'
	elif token == 0xB3:
		return '#COND'
	elif token == 0xB4:
		return '#KEY'
	elif token == 0xB5:
		return '#THEN_LABEL'
	else:
		return '#TOKEN[%#02x]' % (token)

def parse(syntaxBlock):
	offset = 0
	while offset < len(syntaxBlock):
		token = syntaxBlock[offset]
		if offset + 1 == len(syntaxBlock):
			token = syntaxBlock[offset]
			offset += 1
			if token < len(tokenStr):
				tstr = tokenStr[token]
			else:
				tstr = specialCode(token)
			print('%s' % (tstr))
			return
		if token == 0xEC:
			print('#XY_PAIR -> %#04x' % (syntaxBlock[offset + 1]))
			offset += 2
		elif token == 0xED:
			print('#SKIP -> %#04x' % (syntaxBlock[offset + 1]))
			offset += 2
		elif token == 0xAB:
			print('#OPTIONAL -> %s' % (tokenStr[syntaxBlock[offset + 1]]))
			offset += 2
		elif token == 0xFA:
			print('#REQUIRED %s' % (tokenStr[syntaxBlock[offset + 1]]))
			offset += 2
		elif token == 0xEE:
			pcodeToken = syntaxBlock[offset + 1]
			offset += 2
			print('=> PCODE TOKEN:%#04x' % (pcodeToken))
		else:
			if token < len(tokenStr):
				print('%s -> %#04x' % (tokenStr[token], syntaxBlock[offset + 1]))
			else:
				print('%s -> %#04x' % (specialCode(token), syntaxBlock[offset + 1]))
			offset += 2

def processFile(filename):
	dataTableSize = 0x3B8
	offsetTableSize = 0x19C
	data = open(filename,'rb').read()
	assert(len(data) == dataTableSize+offsetTableSize)
	dataTable = data[0:dataTableSize]
	offsetsTable = list(struct.unpack('>%dH' % int(offsetTableSize/2),data[dataTableSize:]))
	for index in range(0, len(offsetsTable)):
		entryStart = offsetsTable[index]
		if index + 1 < len(offsetsTable):
			entryData = dataTable[entryStart:offsetsTable[index+1]]
		else:
			entryData = dataTable[entryStart:]
		print()
		#print('=== %#04x' % (index))
		print('# %#04x (%d : %s)' % (index, len(entryData), binascii.hexlify(entryData).decode('utf-8')))
		parse(entryData)

rootpath = "../Disk Images/Omega (Atari ST)/Omega - Omega/"
for filename in os.listdir(rootpath):
	if filename.endswith("SYNTAX.DAT"):
		processFile(os.path.join(rootpath,filename))
