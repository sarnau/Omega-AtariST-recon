#!/usr/bin/env python3

import sys
import struct
import binascii
import os

rootpath = "../Disk Images/Omega (Atari ST)/Omega - Omega/"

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
		if not optional:
			str += ' '
	return str.strip()

cmd = {}
def processNewSyn(filename):
	offsetTableSize = 0xDA
	data = open(filename,'rb').read()
	dataTable = data[offsetTableSize:]
	offsetsTable = list(struct.unpack('>%dH' % int(offsetTableSize/2),data[:offsetTableSize]))
	for index in range(0, len(offsetsTable)-1):
		entryStart = offsetsTable[index]
		if index + 1 < len(offsetsTable):
			entryData = dataTable[entryStart:offsetsTable[index+1]]
		else:
			entryData = dataTable[entryStart:]
		cmd[index] = parse(entryData)
		
processNewSyn(os.path.join(rootpath,'NEW_SYN.DAT'))

def parseCmd(data):
	s = ''
	optional = False
	for token in data:
		if token < 10:
			s += '%d ' % token
		elif token < len(tokenStr):
			if optional:
				s += '[%s] ' % tokenStr[token]
			else:
				s += '%s ' % tokenStr[token]
			optional = False
		elif token == 0xAB:
			optional = True
		elif token == 0xFE:
			s += '#TITLE '
		else:
			s += '#%02x ' % token
	return s

def parseEntry(data):
	v0 = data[0]
	v1 = data[1]
	if v0 == 0xfc:
		return 'CMD: {%s}' % (cmd[v1])
	elif v0 == 0x3c:
		return 'VAR: %#04x: %s' % (v1, parseCmd(data[2:]))
	elif v0 == 0x46:
		return 'CMC: {%s}' % (cmd[v1])
	else:
		return 'BUT: %dx%d %s' % (v0, v1, parseCmd(data[2:]))

def processFile(filename):
	offsetTableSize = 0x388
	data = open(filename,'rb').read()
	dataTable = data[offsetTableSize:]
	offsetsTable = list(struct.unpack('>%dL' % int(offsetTableSize/4),data[:offsetTableSize]))
	
	for index in range(0, len(offsetsTable)-1):
		offset = offsetsTable[index]
		entryStart = offset & 0xFFFF
		if index + 1 < len(offsetsTable):
			entryData = dataTable[entryStart:offsetsTable[index+1] & 0xFFFF]
		else:
			entryData = dataTable[entryStart:]
		if len(entryData) == 0:
			break
		menuLevel = offset >> 16
		indent = 0
		if ((menuLevel >> 12) & 0xF) != 0:
			indent += 1
			if ((menuLevel >> 9) & 0x7) != 0:
				indent += 1
				if ((menuLevel >> 5) & 0xf) != 0:
					indent += 1
		levelStr = '%d.%d.%d.%d' % ((menuLevel >> 12) & 0xF, (menuLevel >> 9) & 0x7, (menuLevel >> 5) & 0xf, (menuLevel >> 2) & 6)
		action = 'none'
		if (menuLevel & 3) == 1:
			action = '1-7V'
		elif (menuLevel & 3) == 2:
			action = '1-9V'
		elif (menuLevel & 3) == 3:
			action = 'VAR '
		print('%s%s : %s : %s' % ('-' * indent, levelStr, action, parseEntry(entryData)))
		

for filename in os.listdir(rootpath):
	if filename.endswith("BUTTONS.DAT"):
		processFile(os.path.join(rootpath,filename))
