#!/usr/bin/env python3

import sys
import struct
import binascii
import os

rootpath = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Disk Images', 'Omega (Atari ST)', 'Omega - Omega')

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

# ButCatWord (butcatwd.c): digits, words, and the operand the panel has read
def catWord(token):
	if token > 0xB6 or token == 0xB5:
		return ''
	elif token > 0xAB:
		return {0xAC:'#CONST8', 0xAD:'#CONST64', 0xAF:'#LABEL', 0xB0:'#VAR_NUM', 0xB1:'#ASSIGNABLE', 0xB2:'#VAR', 0xB3:'#COND', 0xB4:'#KEY'}.get(token, '#ARG[%#02x]' % (token))
	elif token < 10:
		return '%d' % token
	elif token < len(tokenStr):
		return tokenStr[token]
	return '#TOKEN[%#02x]' % (token)

# ButGetWd (butgetwd.c): the label of the button at data[offset]
def getWord(data, offset):
	if data[offset] == 0xFB:	# phrase: a word, then one or two more (0xFB word 0xFB a b)
		offset += 1
		s = tokenStr[data[offset]] + ' '
		if data[offset + 1] == 0xFB:
			offset += 2
			s += catWord(data[offset]) + ' '
		offset += 1
		return s + catWord(data[offset])
	elif data[offset] == 0xFE or (offset > 0 and data[offset - 1] == 0xFE) or data[offset] > 0xAB:
		return ''	# e.g. 0xFD, a blank button
	return catWord(data[offset])

# the button labels up to 0xFE, then the title (ButMaxLen, butskip.c, ButTitle)
def parseCmd(data):
	s = ''
	offset = 0
	while offset < len(data) and data[offset] != 0xFE:
		label = getWord(data, offset)
		s += '"%s" ' % label if ' ' in label or label == '' else '%s ' % label
		offset += label.count(' ') * 2 + 1	# butskip: two bytes per operand
	if offset < len(data):
		s += '#TITLE '
		offset += 1
		optional = False
		for token in data[offset:]:
			if token == 0xAB:
				optional = True
				continue
			if optional:
				s += '[%s] ' % catWord(token)
			else:
				s += '%s ' % catWord(token)
			optional = False
	return s

def parseEntry(data):
	v0 = data[0]
	v1 = data[1]
	if v0 == 0xfc:
		return 'CMD: {%s}' % (cmd[v1])
	elif v0 == 0x3c:
		# butnext.c: the run starts at byte 1; synkind.c: XY at byte 3 means an x,y entry
		mode = 'x,y' if data[3] == 169 else 'value'
		return 'VAR: %s entry, %s' % (mode, parseCmd(data[1:]))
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
		# butlevl.c: the deepest level in use (BW_LEVEL1..BW_LEVEL4)
		indent = 0
		if (menuLevel & 0x001c) != 0:
			indent = 4
		elif (menuLevel & 0x01e0) != 0:
			indent = 3
		elif (menuLevel & 0x0e00) != 0:
			indent = 2
		elif (menuLevel & 0xf000) != 0:
			indent = 1
		levelStr = '%d.%d.%d.%d' % ((menuLevel >> 12) & 0xF, (menuLevel >> 9) & 0x7, (menuLevel >> 5) & 0xf, (menuLevel >> 2) & 7)
		if menuLevel > 0x84a0 and menuLevel < 0x84ba:
			# BW_ADDLO..BW_ADDHI: the button value is added, the low bits are part of it
			action = '%-9s' % ('BW_ADD+%d' % (menuLevel & 3))
		else:
			# butmode, the field counter (buttons.h)
			action = ['none', 'BM_NUMBER', 'BM_DIR', 'BM_VAR'][menuLevel & 3]
			action = '%-9s' % action
		print('%s%s : %s : %s' % ('-' * indent, levelStr, action, parseEntry(entryData)))
		

for filename in os.listdir(rootpath):
	if filename.endswith("BUTTONS.DAT"):
		processFile(os.path.join(rootpath,filename))
