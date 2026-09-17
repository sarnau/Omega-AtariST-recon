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
	elif token == 0xAE:
		# pisarg() accepts 0xAC..0xB4, but parg() has no case for 0xAE and tokens.h no SY_ name
		return '#ARG[0xae]'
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

def tokenName(token):
	if token < len(tokenStr):
		return tokenStr[token]
	return specialCode(token)

# The argument pattern after 0xEE, walked by pmatch() (pargs.c) at a variable width
def parsePattern(pattern):
	offset = 0
	while offset < len(pattern):
		token = pattern[offset]
		if token == 0xAB:	# SY_OPTIONAL: the next word may be absent
			print('[%s]' % (tokenName(pattern[offset + 1])))
			offset += 2
		elif token == 0xFA:	# SY_OPTSKIP: if the word is absent, the following one is skipped too
			if offset + 2 < len(pattern):
				print('[%s %s]' % (tokenName(pattern[offset + 1]), tokenName(pattern[offset + 2])))
				offset += 3
			else:
				print('[%s]' % (tokenName(pattern[offset + 1])))
				offset += 2
		elif token == 0xEC:	# SY_XYPAIR: two values
			print('#XY_PAIR')
			offset += 1
		elif token == 0xED:	# SY_END: matches without taking a token
			print('#END')
			offset += 1
		else:
			print('%s' % (tokenName(token)))
			offset += 1

def parse(syntaxBlock):
	offset = 0
	while offset < len(syntaxBlock):
		token = syntaxBlock[offset]
		if token == 0xEE:
			pcodeToken = syntaxBlock[offset + 1]
			offset += 2
			print('=> PCODE TOKEN:%#04x' % (pcodeToken))
			parsePattern(syntaxBlock[offset:])
			return
		# psynfnd() (pstep.c) walks two-byte pairs: something to match, and the entry to continue with
		if offset + 1 < len(syntaxBlock):
			nextEntry = '%#04x' % (syntaxBlock[offset + 1])
		else:
			nextEntry = '?'
		if token == 0xEC:
			print('#XY_PAIR -> %s' % (nextEntry))
		elif token == 0xED:
			print('#SKIP -> %s' % (nextEntry))
		elif token < len(tokenStr) or (token >= 0xAC and token <= 0xB4):
			print('%s -> %s' % (tokenName(token), nextEntry))
		else:	# not a word and not an argument: psynfnd() never matches it
			print('#NOMATCH[%#04x] -> %s' % (token, nextEntry))
		offset += 2

def processFile(filename):
	dataTableSize = 0x3B8
	offsetTableSize = 0x19C
	data = open(filename,'rb').read()
	assert(len(data) == dataTableSize+offsetTableSize)
	dataTable = data[0:dataTableSize]
	offsetsTable = list(struct.unpack('>%dH' % int(offsetTableSize/2),data[dataTableSize:]))
	# entry i runs from offsetsTable[i] to offsetsTable[i+1]; the last offset only ends the last entry
	for index in range(0, len(offsetsTable)-1):
		entryData = dataTable[offsetsTable[index]:offsetsTable[index+1]]
		print()
		#print('=== %#04x' % (index))
		print('# %#04x (%d : %s)' % (index, len(entryData), binascii.hexlify(entryData).decode('utf-8')))
		parse(entryData)

rootpath = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Disk Images', 'Omega (Atari ST)', 'Omega - Omega')
for filename in os.listdir(rootpath):
	if filename.endswith("SYNTAX.DAT"):
		processFile(os.path.join(rootpath,filename))
