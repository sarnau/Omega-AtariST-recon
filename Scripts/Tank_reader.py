#!/usr/bin/env python3

import sys
import struct
import binascii
import os
import pathlib

import omega_disk

# The Atari ST tree by default; --platform amiga|mac or --root PATH.
rootpath = omega_disk.data_root()

gTankUnits = {}
class TankUnit:
	def __repr__(self):
		str = ''
		for index in range(len(self.names)):
			str += '[%d:%s]' % (self.costs[index],self.names[index])
		return str
	def __init__(self, unit, name, names, costs):
		assert(len(names) == len(costs))
		self.unit = unit
		self.name = name
		self.names = names
		self.costs = costs
		gTankUnits[self.unit] = self

TankUnit('Tank Class', 'Name',
                 ['None','Cougar X','Sherman M7','Olympia V','Bradley M4','Mercury','Centaur','Challenger','M5 Turtle','Britannia','Bentley'],
                 [0,200,350,500,650,750,825,975,1100,1500,2000])
TankUnit('Fuel Cells', 'Quantity',
                 ['None','100 units','200 units','300 units','400 units','500 units','600 units','700 units'],
                 [0,20,60,100,140,180,250,300])
TankUnit('Drive System', 'Type',
                 ['None','Light','Standard','Heavy','Turbo','Dual-Turbo','Gyro','Flux','Fission','Fusion','Ion'],
                 [0,150,275,400,525,700,900,1200,1500,2000,2500])
TankUnit('Weapon Type', 'Type',
                 ['None','Piercing','Explosive','HEAT','Laser','Turbo Laser','Gauss Gun','Plasma Gun','Nuke'],
                 [0,175,250,475,675,750,900,1300,1800])
TankUnit('Scanner', 'Range',
                 ['None','20 Hm - 30º','20 Hm - 45º','20 Hm - 60º','35 Hm - 30º','35 Hm - 45º','35 Hm - 60º','50 Hm - 30º','50 Hm - 45º','50 Hm - 60º','50 Hm - 90º'],
                 [0,100,150,225,300,375,500,650,750,850,1000])
TankUnit('Special Items', 'Name',
                 ['Energy Miser','Comm-Link','Repair Kit','Scanner Lock','Listener','Jammer','Launcher','Shield','Accelerator'],
                 [250,325,375,450,500,750,800,1450,1975])

# cpuspd[] (operand.c:244): the CPU clock refill per drive system, the
# number of ticks a tank gets per turn (batlset.c:101, usefuel.c:75).
# Not a weight, and not used by this script.
gDriveSystemCpuSpeedTable = [0, 159, 116, 95, 116, 159, 95, 116, 159, 116, 159]
assert(len(gDriveSystemCpuSpeedTable) == len(gTankUnits['Drive System'].names))

SYSTEM_VARIABLES = {
	0x00:'',
	0x01:'SCANDIR',
	0x02:'',
	0x03:'',
	0x04:'SCANDAMAGE',
	0x05:'OBJX',
	0x06:'OBJY',
	0x07:'OBJDIST',
	0x08:'OBJTYPE',
	0x09:'ENEMYX',
	0x0a:'ENEMYY',
	0x0b:'ENEMYDIST',
	0x0c:'',
	0x0d:'OBSTACLEX',
	0x0e:'OBSTACLEY',
	0x0f:'OBSTACLEDIST',
	0x10:'OBSTACLETYPE',
	0x11:'INTDAMAGE',
	0x12:'FUELLEVEL',
	0x13:'TANKDIR',
	0x14:'',
	0x15:'',
	0x16:'TANKX',
	0x17:'TANKY',
	0x18:'TREADDAMAGE',
	0x19:'ARMORDAMAGE',
	0x1a:'TANKNUM',
	0x1b:'',
	0x1c:'WEAPDAMAGE',
	0x1d:'ALLYX',
	0x1e:'ALLYY',
	0x1f:'ALLYDIST',
	0x20:'ALLYDIR',
	0x21:'ALLYENEMYX',
	0x22:'ALLYENEMYY',
	0x23:'ALLYENEMYDIST',
	0x24:'ALLYENEMYDIR',
	0x25:'KITSLEFT',
	0x26:'REMOTESLEFT',
	0x27:'ALLYCODE',
	0x28:'',
	0x29:'XYDIST',
	0x2a:'ENEMYHQX',
	0x2b:'ENEMYHQY',
	0x2c:'ENEMYHQDIST',
	0x2d:'RANDOMNUM',
	0x2e:'COPYNUM',
	0x2f:'ALLYNUM',
	0x30:'COPYX',
	0x31:'COPYY',
	0x32:'COPYDIST',
	0x33:'COPYDIR',
	0x34:'COPYENEMYX',
	0x35:'COPYENEMYY',
	0x36:'COPYENEMYDIST',
	0x37:'COPYENEMYDIR',
	0x38:'COPYCODE',
	0x39:'ALLYHQX',
	0x3a:'ALLYHQY',
	0x3b:'' }

TOKEN_STRINGS = {
	0x00:'\t',
	0x01:'+',
	0x02:'-',
	0x03:'<',
	0x04:'<=',
	0x05:'<>',
	0x06:'=',
	0x07:'>',
	0x08:'>=',
	0x09:'A',
	0x0a:'ACTIVE',
	0x0b:'ALIGN',
	0x0c:'ALIGNED',
	0x0d:'ALIGNMENT',
	0x0e:'ALLY',
	0x0f:'ALLYCODE',
	0x10:'ALLYDIR',
	0x11:'ALLYDIST',
	0x12:'ALLYENEMYDIR',
	0x13:'ALLYENEMYDIST',
	0x14:'ALLYENEMYX',
	0x15:'ALLYENEMYY',
	0x16:'ALLYHQX',
	0x17:'ALLYHQY',
	0x18:'ALLYNUM',
	0x19:'ALLYX',
	0x1a:'ALLYY',
	0x1b:'ANGLE',
	0x1c:'ARE',
	0x1d:'ARMOR',
	0x1e:'ARMORDAMAGE',
	0x1f:'AT',
	0x20:'AVAILABLE',
	0x21:'BACKWARD',
	0x22:'BEEP',
	0x23:'BEING',
	0x24:'BEYOND',
	0x25:'BRANCH',
	0x26:'BREAK',
	0x27:'CLEAR',
	0x28:'CLOSEST',
	0x29:'CODE',
	0x2a:'COMMLINK',
	0x2b:'CONDITIONAL',
	0x2c:'COORDINATES',
	0x2d:'COPY',
	0x2e:'COPYCODE',
	0x2f:'COPYDIR',
	0x30:'COPYDIST',
	0x31:'COPYENEMYDIR',
	0x32:'COPYENEMYDIST',
	0x33:'COPYENEMYX',
	0x34:'COPYENEMYY',
	0x35:'COPYNUM',
	0x36:'COPYX',
	0x37:'COPYY',
	0x38:'DATA',
	0x39:'DEFENSE',
	0x3a:'DESTRUCT',
	0x3b:'DETECT',
	0x3c:'DIRECTION',
	0x3d:'DISTANCE',
	0x3e:'DO',
	0x3f:'DOWN',
	0x40:'EMPTY',
	0x41:'ENEMY',
	0x42:'ENEMYDIST',
	0x43:'ENEMYHQDIST',
	0x44:'ENEMYHQX',
	0x45:'ENEMYHQY',
	0x46:'ENEMYX',
	0x47:'ENEMYY',
	0x48:'ENTER',
	0x49:'FACE',
	0x4a:'FACING',
	0x4b:'FIRE',
	0x4c:'FOR',
	0x4d:'FORWARD',
	0x4e:'FOUND',
	0x4f:'FROM',
	0x50:'FUEL',
	0x51:'FUELLEVEL',
	0x52:'FUNCTIONAL',
	0x53:'GET',
	0x54:'GOSUB',
	0x55:'GOTO',
	0x56:'HQ',
	0x57:'IF',
	0x58:'INACTIVE',
	0x59:'INCLUDE',
	0x5a:'INTDAMAGE',
	0x5b:'INTERNAL',
	0x5c:'IS',
	0x5d:'JAM',
	0x5e:'KEY',
	0x5f:'KIT',
	0x60:'KITSLEFT',
	0x61:'LABEL',
	0x62:'LAST',
	0x63:'LAUNCH',
	0x64:'LEFT',
	0x65:'LOCK',
	0x66:'LOCKED',
	0x67:'LOWER',
	0x68:'MOVE',
	0x69:'MOVEMENT',
	0x6a:'NOT',
	0x6b:'OBJDIST',
	0x6c:'OBJECT',
	0x6d:'OBJTYPE',
	0x6e:'OBJX',
	0x6f:'OBJY',
	0x70:'OBSTACLEDIST',
	0x71:'OBSTACLETYPE',
	0x72:'OBSTACLEX',
	0x73:'OBSTACLEY',
	0x74:'OBSTRUCTED',
	0x75:'OBSTRUCTION',
	0x76:'OFF',
	0x77:'ON',
	0x78:'PRESSED',
	0x79:'RAISE',
	0x7a:'RANDOM',
	0x7b:'RANDOMNUM',
	0x7c:'RANGE',
	0x7d:'REMAINING',
	0x7e:'REMOTE',
	0x7f:'REMOTESLEFT',
	0x80:'REPAIR',
	0x81:'RESULT',
	0x82:'RESUME',
	0x83:'RETURN',
	0x84:'RIGHT',
	0x85:'ROTATE',
	0x86:'SCAN',
	0x87:'SCANDAMAGE',
	0x88:'SCANDIR',
	0x89:'SCANNED',
	0x8a:'SCANNER',
	0x8b:'SEARCH',
	0x8c:'SELF',
	0x8d:'SHIELD',
	0x8e:'SIGNAL',
	0x8f:'SPECIAL',
	0x90:'SWITCH',
	0x91:'TANK',
	0x92:'TANKDIR',
	0x93:'TANKNUM',
	0x94:'TANKX',
	0x95:'TANKY',
	0x96:'TEAM',
	0x97:'THE',
	0x98:'THEN',
	0x99:'TO',
	0x9a:'TRANSMIT',
	0x9b:'TREADDAMAGE',
	0x9c:'TREADS',
	0x9d:'TURN',
	0x9e:'UNAVAILABLE',
	0x9f:'UNLOCK',
	0xa0:'UNLOCKED',
	0xa1:'UP',
	0xa2:'USER',
	0xa3:'VAR',
	0xa4:'WAS',
	0xa5:'WEAPDAMAGE',
	0xa6:'WEAPON',
	0xa7:'WITH',
	0xa8:'WITHIN',
	0xa9:'XY',
	0xaa:'XYDIST',

	0xab:'{OPTIONAL}',
	0xac:'{CONST8}',
	0xad:'{CONST64}',
	0xae:'{$ae}',
	0xaf:'{LABEL}',
	0xb0:'{VARNUM}',
	0xb1:'{ASSIGNABLE}',
	0xb2:'{VAR}',
	0xb3:'{CONDITION}',
	0xb4:'{KEY}',
	 }

class PcodeDisassembler:
	symbolTable = None # Symbol table in the *.SYM file format of Omega
	opcodeDescription = []

	def __init__(self,symbols=None):
		self.symbolTable = symbols
		offsetTableSize = 0xDA
		data = open(os.path.join(rootpath, 'NEW_SYN.DAT'),'rb').read()
		dataTable = data[offsetTableSize:]
		offsetsTable = list(struct.unpack('>%dH' % int(offsetTableSize/2),data[:offsetTableSize]))
		self.opcodeDescription = []
		for index in range(0, len(offsetsTable)-1):
			entryStart = offsetsTable[index]
			if index + 1 < len(offsetsTable):
				entryData = dataTable[entryStart:offsetsTable[index+1]]
			else:
				entryData = dataTable[entryStart:]
			self.opcodeDescription.append(entryData)

	def getVariableName(self,varOffset):
		if self.symbolTable and varOffset < self.symbolTable[0]:
			symOffset = 2 + (self.symbolTable[1] + 1) * 2
			return struct.unpack('14s', self.symbolTable[symOffset + varOffset * 14:symOffset + (varOffset + 1) * 14])[0].decode('utf8').replace('\x00','')
		else:
			return 'UserVar%d' % (varOffset)

	def findLabel(self,labelOffset):
		symbolStringsOffset = 2 + (self.symbolTable[1] + 1) * 2
		labelOffsetTable = struct.unpack('>%dh' % (self.symbolTable[1]+1), self.symbolTable[2:symbolStringsOffset])
		for index in range(self.symbolTable[1]+1):
			if labelOffsetTable[index] == labelOffset:
				symbolStringsOffset += self.symbolTable[0] * 14 # skip variables
				return struct.unpack('14s', self.symbolTable[symbolStringsOffset + index * 14:symbolStringsOffset + (index + 1) * 14])[0].decode('utf8').replace('\x00','')
		return None

	def Disassemble(self,pcode,pcodeOffset,showLabel=False,showOptional=True,showOptionalWithBrackets=False,printOutput=True):
		outputStr = ''
		if showLabel and printOutput:
			if self.symbolTable:
				label = self.findLabel(pcodeOffset)
				if label:
					outputStr += '%s: ' % label
			else:
				outputStr += 'L%04x: ' % pcodeOffset
		if printOutput:
			outputStr += TOKEN_STRINGS[0]
		opcode = pcode[pcodeOffset]
		pcodeOffset += 1
		if opcode >= len(self.opcodeDescription):
			# unknown opcode: the statement length is unknown, so the listing cannot continue
			outputStr += '#ILLEGAL OPCODE:%02x' % opcode
			return (None,outputStr)
		opcodeInfo = self.opcodeDescription[opcode]
		str = ''
		optional = False
		for token in opcodeInfo:
			if token <= 0xAA: # last valid entry in the table
				if optional:
					optional = False
					if showOptional:
						if showOptionalWithBrackets:
							str += '[%s]' % (TOKEN_STRINGS[token])
						else:
							str += '%s' % (TOKEN_STRINGS[token])
					else:
						continue
				else:
					str += '%s' % TOKEN_STRINGS[token]
			if token == 0x98: # THEN
				# shwcode.c: bit 7 of the label's high byte set = DO (subroutine), else BRANCH TO
				if pcode[pcodeOffset] & 0x80:
					str += ' DO '
				else:
					str += ' BRANCH TO '
				token = 0xAF # LABEL follows
			if token == 0xAB: # Optional token follows
				optional = True
				continue
			elif token == 0xAC or token == 0xAD or token == 0xB0 or token == 0xB1 or token == 0xB2: # CONST8, CONST64, VARNUM, ASSIGNABLE, VAR
				var = pcode[pcodeOffset]
				pcodeOffset += 1
				if var & 0x80: # Bit 7: variable or value (values can only be in the range of 0…100)
					var &= 0x7F
					if var >= 0x30:
						str += SYSTEM_VARIABLES.get(var - 0x30, 'REG#%d' % var)
					else:
						str += self.getVariableName(var)
				else:
					str += '%d' % var
			elif token == 0xAF: # LABEL
				label = (pcode[pcodeOffset] << 8) | pcode[pcodeOffset+1]
				pcodeOffset += 2
				label &= 0x3FFF
				foundSymbol = False
				if self.symbolTable:
					symbol = self.findLabel(label)
					if symbol:
						str += symbol
						foundSymbol = True
				if not foundSymbol:
					str += 'L%04x' % label
					#str += 'LABL-%d' % (label & 0x3FFF) # This is how Omega disassembles a label without a symbol table
			elif token == 0xB3: # CONDITION
				condToToken = [6,5,3,7,8,4]
				str += TOKEN_STRINGS[condToToken[pcode[pcodeOffset]]]
				pcodeOffset += 1
			elif token == 0xB4: # KEY
				key = pcode[pcodeOffset] & 0x7F # ifkey.c/shwcode.c mask the key with 127
				if key < 32 or key > 126:
					str += '#%02x' % key
				else:
					str += '%c' % key
				pcodeOffset += 1
			str += ' '
		if printOutput:
			outputStr += '%s' % str.rstrip()
		return (pcodeOffset,outputStr)

	def testDisassembler(self):
		for opcode in range(0x6c):
			pcode = [opcode,1,2,3,4,5,6] # the longest opcode has 7 bytes (0x42, 0x43)
			print('%02x' % opcode, end='')
			(size,outputStr) = self.Disassemble(pcode,0,showLabel=False)
			print(outputStr)
		

class Tank():
	def __init__(self,filename):
		self.valid = False
		self.tnkName = pathlib.Path(filename).name.split('.')[0]
		data = list(open(filename,'rb').read())
		data[0] = 0
		data[1] = 0
		fileSize = (data[17] << 8) | data[16]
		if len(data) < fileSize: # ldtnk.c reads only fileSize bytes, anything behind it is ignored
			print('Tank file too short (%d < %d)' % (len(data), fileSize))
			return
		data = data[:fileSize]
		if (sum(data) & 0xFF) != 0: # checksum is stored in data[18]
			print('Bad checksum')
			return
		version = data[19]
		if version != 1: # wrong version
			print('Wrong version of tank file (%d != %d)' % (version, 1))
			return
		self.tnkData = bytes(data)
		try: # try loading a symbol table
			self.tnkSymbolTable = open(pathlib.Path(filename).with_suffix('.SYM'),'rb').read()
		except:
			self.tnkSymbolTable = None
		self.tankClass = self.tnkData[2]
		self.fuelCells = self.tnkData[3]
		self.driveSystem = self.tnkData[4]
		self.weapon = self.tnkData[5]
		self.scanner = self.tnkData[6]
		self.EnergyMiser = self.tnkData[7] != 0
		self.CommLink = self.tnkData[8] != 0
		self.RepairKit = self.tnkData[9] != 0
		self.ScannerLock = self.tnkData[10] != 0
		self.Listener = self.tnkData[11] != 0
		self.Jammer = self.tnkData[12] != 0
		self.Launcher = self.tnkData[13] != 0
		self.Shield = self.tnkData[14] != 0
		self.Accelerator = self.tnkData[15] != 0
		self.pcode = self.tnkData[0x80:]
		self.valid = True

	def debug_print(self,disassemble=True):
		if not self.valid:
			print('- Tank Name: %s (not loaded, see error above)' % self.tnkName)
			return
		offset = 0
		offset += struct.calcsize('<h5B')
		print('- Tank Name: %s' % self.tnkName)
		print('- Tank Class: %s' % gTankUnits['Tank Class'].names[self.tankClass])
		print('- Fuel Cells: %s' % gTankUnits['Fuel Cells'].names[self.fuelCells])
		print('- Drive System: %s' % gTankUnits['Drive System'].names[self.driveSystem])
		print('- Weapon Type: %s' % gTankUnits['Weapon Type'].names[self.weapon])
		print('- Scanner: %s' % gTankUnits['Scanner'].names[self.scanner])
		specialItems = struct.unpack('9B', self.tnkData[offset:offset+9])
		offset += struct.calcsize('9B')
		si = []
		for index in range(9):
			if specialItems[index]:
				si.append('%s' % (gTankUnits['Special Items'].names[index]))
		if len(si) == 0:
			si.append('<None>')
		print('- Special Items: %s' % ', '.join(si))

		# calculate the cost for the tank
		costs = 0
		for index in range(len(specialItems)):
			if specialItems[index]:
				costs += gTankUnits['Special Items'].costs[index]
		costs += gTankUnits['Tank Class'].costs[self.tankClass]
		costs += gTankUnits['Fuel Cells'].costs[self.fuelCells]
		costs += gTankUnits['Drive System'].costs[self.driveSystem]
		costs += gTankUnits['Weapon Type'].costs[self.weapon]
		costs += gTankUnits['Scanner'].costs[self.scanner]
		print('- Costs: %d' % costs)
		# crdok.c: clearance >= 10 gives 15000 credits, below that clearance * 1000
		requiredClearance = None
		for clearance in range(1, 11):
			budget = 15000 if clearance >= 10 else clearance * 1000
			if costs <= budget:
				requiredClearance = clearance
				break
		if requiredClearance is None:
			print('- Tank Clearance: none, the costs exceed the maximum budget of 15000')
		else:
			print('- Tank Clearance: %d with a maximum budget of %d' % (requiredClearance,budget))
		# crdok.c also refuses a design with any of the five chassis parts unset
		for index,unit in enumerate(['Tank Class','Fuel Cells','Drive System','Weapon Type','Scanner']):
			if self.tnkData[2 + index] == 0:
				print('- WARNING: %s is not set, the game refuses this design' % unit)

		OSI_UUID = list('OSI-*****-*****-***')
		if len(self.tnkName) == 0:
			OSI_UUID[4] = '0'
		else:
			OSI_UUID[4] = self.tnkName[0]
		# The game fills this with the program source length (dsnprnt.c:66-68, edempty()),
		# which a .TN/.TNK file does not store, so it stays '****'.
		sourcecodeSize = None # size of the source code with comments, etc in bytes
		if sourcecodeSize:
			for index in range(4):
				OSI_UUID[5 + index] = '%X' % ((sourcecodeSize >> (3 - index) * 4) & 0xf)
		OSI_UUID[10] = '%X' % self.tankClass
		OSI_UUID[11] = '%X' % self.fuelCells
		OSI_UUID[12] = '%X' % self.driveSystem
		OSI_UUID[13] = '%X' % self.weapon
		OSI_UUID[14] = '%X' % self.scanner
		OSI_UUID[9] = '-'
		OSI_UUID[16] = '%X' % specialItems[0]
		specialItemBitmask = 0
		for index in range(8):
			if specialItems[index+1]:
				specialItemBitmask |= 1 << index
		OSI_UUID[17] = '%X' % ((specialItemBitmask >> 4) & 0xf)
		OSI_UUID[18] = '%X' % (specialItemBitmask & 0xf)
		print('- PROJECT CODE: %s' % ''.join(OSI_UUID))

		if disassemble:
			print()
			pcode = self.tnkData[0x80:]
			disass = PcodeDisassembler(symbols=self.tnkSymbolTable)
			offset = 0
			while offset < len(pcode):
				try:
					(offset,outputStr) = disass.Disassemble(pcode,offset,showLabel=True)
				except IndexError:
					print('#TRUNCATED STATEMENT at L%04x' % offset)
					break
				print(outputStr)
				if offset is None:
					break

if True:
	# the Macintosh keeps its user tanks in a sibling directory, not
	# beneath the data one, so every search root is walked
	for searchRoot in omega_disk.search_roots():
		for dirpath, dirnames, filenames in os.walk(searchRoot):
			dirnames.sort()
			for filename in sorted(filenames):
				if filename.upper().endswith(".TN") or filename.upper().endswith(".TNK"):
					tank = Tank(os.path.join(dirpath, filename))
					tank.debug_print(disassemble=True)
					print('#' * 50)
