#!/usr/bin/env python3

import sys
import os
import random
import pygame
import binascii
from Omega_Tile_Library import * # the tile library
from Omega_Tank_Reader import * # the tank library

if False:
	print(pygame.font.get_fonts())
	sys.exit(0)

if pygame.get_sdl_version()[0] < 2:
	raise SystemExit('Omega requires pygame 2 and SDL2. _sdl2 is experimental and will change.')
from pygame._sdl2 import Window, Texture, Image, Renderer, messagebox

pygame.init()

#answer = messagebox('I will open two windows!','Hello!',buttons=('Continue', 'Quit'),return_button=0,escape_button=1)
#if answer == 1:
#	sys.exit(0)

tileLibraries = OmegaTileLibrary( ('TANKS.TLB','TERRAIN.TLB', 'CREDITS.TLB'))

if False:
	creditsWindow = Window('Credits', size=(320,200))
	creditsRenderer = Renderer(creditsWindow)
	credits = tileLibraries['CREDITS.TLB'][1]
	texture = Texture.from_surface(creditsRenderer, pygame.image.fromstring(credits.image.tobytes(), credits.image.size, credits.image.mode))
	texture.draw()
	creditsRenderer.present()

BATTLEFIELD_WIDTH = 64
BATTLEFIELD_HEIGHT = 64
SIZE = 16

battleFieldWindow = Window('Battlefield', size=(BATTLEFIELD_WIDTH * SIZE, BATTLEFIELD_HEIGHT * SIZE))
battleFieldWindow.position = (100,100)
battleFieldRenderer = Renderer(battleFieldWindow)

# generate textures for all our tiles
def convertTileLibrary(libName):
	tiles = []
	for tile in tileLibraries[libName]:
		tileImage = pygame.transform.scale(pygame.image.fromstring(tile.image.tobytes(), tile.image.size, tile.image.mode), (SIZE, SIZE))
		tile.texture = Texture.from_surface(battleFieldRenderer, tileImage)
		tiles.append(tile)
	return tiles
terrainTiles = convertTileLibrary('TERRAIN.TLB')
tanksTiles = convertTileLibrary('TANKS.TLB')

from enum import Enum

class BattlefieldTile(int, Enum):
	STREET_EMPTY = 0
	STREET_GREEN_1 = 1
	STREET_GREEN_2 = 2
	STREET_GREEN_3 = 3
	STREET_GREEN_4 = 4
	STREET_GREEN_5 = 5
	STREET_GREEN_6 = 6
	STREET_GREEN_7 = 7
	STREET_GREEN_8 = 8
	STREET_GREEN_9 = 9
	STREET_GREEN_10 = 10
	STREET_GREEN_11 = 11
	STREET_GREEN_12 = 12
	STREET_GREEN_13 = 13
	STREET_GREEN_14 = 14
	STREET_GREEN_15 = 15
	STREET_GREEN_16 = 16
	STREET_GREEN_17 = 17
	STREET_GREEN_18 = 18
	STREET_GREEN_19 = 19
	STREET_GREEN_20 = 20
	STREET_GREEN_21 = 21
	STREET_GREEN_22 = 22
	STREET_GREEN_23 = 23
	STREET_GREEN_24 = 24
	STREET_GREEN_25 = 25
	STREET_GREEN_26 = 26
	STREET_GREEN_27 = 27
	STREET_GREEN_28 = 28
	STREET_GREEN_29 = 29
	STREET_GREEN_30 = 30
	STREET_GREEN_31 = 31
	STREET_GREEN_32 = 32
	STREET_GREEN_33 = 33
	STREET_GREEN_34 = 34
	STREET_GREEN_35 = 35
	STREET_GREEN_36 = 36
	STREET_GREEN_37 = 37
	STREET_GREEN_38 = 38
	STREET_GREEN_39 = 39
	STREET_GREEN_40 = 40
	STREET_GREEN_41 = 41
	STREET_GREEN_42 = 42
	STREET_GREEN_43 = 43
	WATER_1 = 44
	WATER_2 = 45
	WATER_3 = 46
	WATER_4 = 47
	WATER_5 = 48
	WATER_6 = 49
	WATER_7 = 50
	WATER_8 = 51
	WATER_ALL_BLUE = 52
	GREEN_FIELD = 53
	GREEN_1_TREE = 54
	STREET_GREEN_55 = 55
	STREET_GREEN_56 = 56
	STREET_GREEN_57 = 57
	STREET_GREEN_58 = 58
	STREET_GREEN_59 = 59
	STREET_GREEN_60 = 60
	HOUSE_A_1 = 61
	HOUSE_A_2 = 62
	HOUSE_A_3 = 63
	HOUSE_A_4 = 64
	HOUSE_B_1 = 65
	HOUSE_B_2 = 66
	HOUSE_B_3 = 67
	HOUSE_B_4 = 68
	GREEN_3_LINE = 69
	POOL_LEFT = 70
	POOL_RIGHT = 71
	HOUSE_C_1 = 72
	HOUSE_C_2 = 73
	HOUSE_C_3 = 74
	HOUSE_C_4 = 75
	GREEN_2_TREES = 76
	GREEN_ROCKS_1 = 77
	BROWN = 78
	CRATER = 79
	BROWN_STUMP = 80
	HOUSE_EXPLOSION_1 = 81
	WALL = 82
	PYRAMID_HQ = 83
	PYRAMID_HQ_EXPLOSION = 84
	HOUSE_D_1 = 85
	HOUSE_D_2 = 86
	HOUSE_D_3 = 87
	SIGN = 88
	GREEN_ROCKS_2 = 89
	WATER_BRIDGE_1 = 90
	WATER_BRIDGE_2 = 91
	COLUMNS = 92
	GREEN_3_TREES = 93
	HOUSE_D_4 = 94
	BLANK = 95
	MAX = 96
	
	
class Battlefield:
	battleField = None
	def load(self,filename):
		bf = list(open(filename,'rb').read())
		self.battleField = []
		for tile in bf:
			self.battleField.append(BattlefieldTile(tile))
	def getTile(self,x,y):
		return self.battleField[x + y * BATTLEFIELD_WIDTH]
	def setTile(self,x,y,tile):
		self.battleField[x + y * BATTLEFIELD_WIDTH] = tile

battleField = Battlefield()
battleField.load('./_FL/AUSTIN.FL')

satelliteRenderer = None
if False:
	SATELLITE_BLOCK_SIZE = 4
	satelliteTerrainMapColors = [0]*44 + [6]*9 + [12] + [5] + [0]*6 + [1]*8 + [12] + [6]*2 + [1]*4 + [5] + [12]*2 + [2] + [5] + [2] + [0]*3 + [1]*4 + [12] + [0]*2 + [1] + [4] + [1] + [0]
	assert(len(satelliteTerrainMapColors) == 96)
	satelliteWindow = Window('Satellite Relay', size=(BATTLEFIELD_WIDTH * SATELLITE_BLOCK_SIZE, BATTLEFIELD_HEIGHT * SATELLITE_BLOCK_SIZE))
	satelliteWindow.position = (battleFieldWindow.position[0] + battleFieldWindow.size[0] + 20,100)
	satelliteRenderer = Renderer(satelliteWindow)

if False:
	colorWindow = Window('Colors', size=(320,50))
	colorWindow.position = (satelliteWindow.position[0],satelliteWindow.position[1] + satelliteWindow.size[1] + 50)
	colorWindowRenderer = Renderer(colorWindow)
	colorWindowRenderer.draw_color = (255,255,255,0)
	colorWindowRenderer.clear()
	for index in range(0,16):
		colorWindowRenderer.draw_color = tileLibraries.currentColorTable[index]
		colorWindowRenderer.fill_rect(pygame.Rect(index * 20,0,(index+1) * 20,colorWindow.size[1]))
	colorWindowRenderer.present()

if True:
	pygame.font.init()
	logFont = pygame.font.SysFont('firacodevf', 12)
	
	logWindow = Window('Log', size=(500,BATTLEFIELD_HEIGHT * SIZE))
	logWindow.position = (battleFieldWindow.position[0] + battleFieldWindow.size[0] + 20,100)
	logWindowRenderer = Renderer(logWindow)
	logWindowRenderer.draw_color = (255,255,255,0)
	
class TankVar(int, Enum):
	TSV_0 = 0
	SCANDIR = 1
	SCANRANGE = 2
	SCANANGLE = 3
	SCANDAMAGE = 4
	OBJX = 5
	OBJY = 6
	OBJDIST = 7
	OBJTYPE = 8
	ENEMYX = 9
	ENEMYY = 10
	ENEMYDIST = 11
	ENEMYFOUND = 12
	OBSTACLEX = 13
	OBSTACLEY = 14
	OBSTACLEDIST = 15
	OBSTACLETYPE = 16
	INTDAMAGE = 17
	FUELLEVEL = 18
	TANKDIR = 19
	TANKDESTX = 20
	TANKDESTY = 21
	TANKX = 22
	TANKY = 23
	TREADDAMAGE = 24
	ARMORDAMAGE = 25
	TANKNUM = 26
	TANKWEAPON = 27
	WEAPDAMAGE = 28
	ALLYX = 29
	ALLYY = 30
	ALLYDIST = 31
	ALLYDIR = 32
	ALLYENEMYX = 33
	ALLYENEMYY = 34
	ALLYENEMYDIST = 35
	ALLYENEMYDIR = 36
	KITSLEFT = 37
	REMOTESLEFT = 38
	ALLYCODE = 39
	KEEPVAL = 40
	XYDIST = 41
	ENEMYHQX = 42
	ENEMYHQY = 43
	ENEMYHQDIST = 44
	RANDOMNUM = 45
	COPYNUM = 46
	ALLYNUM = 47
	COPYX = 48
	COPYY = 49
	COPYDIST = 50
	COPYDIR = 51
	COPYENEMYX = 52
	COPYENEMYY = 53
	COPYENEMYDIST = 54
	COPYENEMYDIR = 55
	COPYCODE = 56
	ALLYHQX = 57
	ALLYHQY = 58
	SCANNERLOCKEDOBJ = 59
	SHIELDUP = 60
	ISDEAD = 61
	GUNDIR = 62
	SCANMODE = 63
	SWITCHED_ON = 64
	TSV_65 = 65
	USERVARS_BASE = 66
	USERVARS_0 = 66
	USERVARS_1 = 67
	USERVARS_2 = 68
	USERVARS_3 = 69
	USERVARS_4 = 70
	USERVARS_5 = 71
	USERVARS_6 = 72
	USERVARS_COUNT = 32
	VARS_MAX = USERVARS_BASE+USERVARS_COUNT
assert(TankVar.VARS_MAX == 98)

class CompareOp(Enum):
	EQUAL = 0
	NOT_EQUAL = 1
	LESS_THAN = 2
	GREATER_THAN = 3
	GREATER_EQUAL = 4
	LESS_EQUAL = 5

class Direction(int, Enum):
	NORTH = 0
	NORTHEAST = 1
	EAST = 2
	SOUTHEAST = 3
	SOUTH = 4
	SOUTHWEST = 5
	WEST = 6
	NORTHWEST = 7
	
		
class SimulationTank(Tank):
	def __init__(self,filename):
		Tank.__init__(self, filename)
		self.filename = filename
		self.variables = {}
		self.stack = []
		self.currentPC = 0
		self.neededCPUCycles = 0
		self.driveSystemWeight = 0
		self.opcodeHistory = []
	def getTankVar(self,var :TankVar):
		if var in self.variables:
			return self.variables[var]
		return 0
	def setTankVar(self,var :TankVar,value):
		if var == 0x80:
			calltest()
		self.variables[var] = value
	def resetTankVar(self):
		variables = {}
	def __repr__(self):
		str = 'Tank(%s) : %04x/%2d' % (self.filename, self.currentPC, self.neededCPUCycles)
#		str += ' %s' % self.variables
		return str
	


class Simulation:
	MAX_TANKS = 15
	MAX_TEAMS = 2

	housesAndWallsTiles = [
		BattlefieldTile.HOUSE_A_1, BattlefieldTile.HOUSE_A_2, BattlefieldTile.HOUSE_A_3, BattlefieldTile.HOUSE_A_4,
		BattlefieldTile.HOUSE_B_1, BattlefieldTile.HOUSE_B_2, BattlefieldTile.HOUSE_B_3, BattlefieldTile.HOUSE_B_4,
		BattlefieldTile.HOUSE_C_1, BattlefieldTile.HOUSE_C_2, BattlefieldTile.HOUSE_C_3, BattlefieldTile.HOUSE_C_4,
		BattlefieldTile.WALL,
		BattlefieldTile.PYRAMID_HQ,
		BattlefieldTile.HOUSE_D_1, BattlefieldTile.HOUSE_D_2, BattlefieldTile.HOUSE_D_3,
		BattlefieldTile.SIGN,
		BattlefieldTile.COLUMNS,
		BattlefieldTile.HOUSE_D_4,
	]
	waterTiles = [
		BattlefieldTile.WATER_1, BattlefieldTile.WATER_2, BattlefieldTile.WATER_3, BattlefieldTile.WATER_4, BattlefieldTile.WATER_5, BattlefieldTile.WATER_6, BattlefieldTile.WATER_7, BattlefieldTile.WATER_8, BattlefieldTile.WATER_ALL_BLUE,
		BattlefieldTile.POOL_LEFT, BattlefieldTile.POOL_RIGHT,
	]

	class ScanningMode(int,Enum):
		CLOSEST_OBJECT = 1
		ENEMY_TANK = 2
		ENEMY_HQ = 3
		AT_XY = 4
		OBSTRUCTION_AT_TANK_DIR = 5
		OBSTRUCTION_AT_SCANNER_DIR = 6

	class TileCollType(int,Enum):
		NONE = 0
		ROAD_GRASS = 1
		WATER = 2
		CRATER = 3
		TREE = 4
		HOUSES_HQ = 5
		BUILDINGS_BARRIERS = 6
		
	TileCollisionTable = [TileCollType.NONE]*1 + [TileCollType.ROAD_GRASS]*9 + [TileCollType.NONE]*1 + [TileCollType.ROAD_GRASS]*3 + [TileCollType.NONE]*1 + [TileCollType.ROAD_GRASS]*2 + [TileCollType.NONE]*1 + [TileCollType.ROAD_GRASS]*2 + [TileCollType.NONE]*1 + [TileCollType.ROAD_GRASS]*23 + [TileCollType.WATER]*9 + [TileCollType.NONE]*1 + [TileCollType.TREE]*1 + [TileCollType.NONE]*2 + [TileCollType.ROAD_GRASS]*4 + [TileCollType.BUILDINGS_BARRIERS]*4 + [TileCollType.HOUSES_HQ]*4 + [TileCollType.NONE]*1 + [TileCollType.WATER]*2 + [TileCollType.HOUSES_HQ]*4 + [TileCollType.TREE]*1 + [TileCollType.ROAD_GRASS]*1 + [TileCollType.NONE]*2 + [TileCollType.CRATER]*2 + [TileCollType.BUILDINGS_BARRIERS]*1 + [TileCollType.HOUSES_HQ]*1 + [TileCollType.CRATER]*1 + [TileCollType.BUILDINGS_BARRIERS]*3 + [TileCollType.TREE]*1 + [TileCollType.ROAD_GRASS]*3 + [TileCollType.BUILDINGS_BARRIERS]*1 + [TileCollType.TREE]*1 + [TileCollType.BUILDINGS_BARRIERS]*1 + [TileCollType.NONE]*1
	assert(len(TileCollisionTable) == BattlefieldTile.MAX)

	def __init__(self,tankNames):
		self.scantblFileData = open('./_DAT/SCANTBL.DAT','rb').read()
		self.numberOfBattles = 0
		self.lastKeyPressed = 0
		self.headquarters = [(0,0)] * self.MAX_TEAMS
		self.tankTeams = [0] * self.MAX_TANKS
		self.rankings = [[0] * 9] * self.MAX_TANKS
		self.tankYPositions = []
		self.tankXPositions = []
		self.tankNames = []
		self.tanks = []
		self.outOfFuelTanks = [None] * self.MAX_TANKS
		for tankName in tankNames:
			self.tankNames.append(tankName)
			self.tanks.append(SimulationTank(tankName))
			self.tankYPositions.append(BATTLEFIELD_HEIGHT)
			self.tankXPositions.append(BATTLEFIELD_WIDTH)

	def setTankVar(self,tankIndex,var,value):
		tank = self.tanks[tankIndex]
		tank.setTankVar(var, value)
	def getTankVar(self,tankIndex,var):
		tank = self.tanks[tankIndex]
		return tank.getTankVar(var)

	def findTankOnTile(self,x,y):
		for tankIndex in range(len(self.tanks)):
			tank = self.tanks[tankIndex]
			if tank.getTankVar(TankVar.TANKX) == x and tank.getTankVar(TankVar.TANKY) == y and not tank.getTankVar(TankVar.ISDEAD):
				return tankIndex + 1
		return 0

	def isValidField(self,x,y,tankIndex):
		tile = battleField.getTile(x,y)
		if tile & 0x80:
			fTankIndex = self.findTankOnTile(x,y)
			if fTankIndex - 1 != tankIndex:
				return False # a different tank is already on this field
		for hq in self.headquarters:
			if hq[0] == x and hq[1] == y:
				return False # a headquarter is on this field
		for index in range(len(self.housesAndWallsTiles)):
			if self.housesAndWallsTiles[index] == tile:
				return False
		if tankIndex < 0: # negative values are for searching a headquarter spot
			for index in range(len(self.waterTiles)):
				if self.waterTiles[index] == tile:
					return False
		return True

	def SIM_coord_is_valid_range(self, x,y):
		if x < 0 and x > BATTLEFIELD_WIDTH-1:
			return False
		if y < 0 and y > BATTLEFIELD_HEIGHT-1:
			return False
		return True

	def SIM_clip_to_battlefield(self, x,y):
		if x < 0:
			x = 0
		elif x > BATTLEFIELD_WIDTH-1:
			x = BATTLEFIELD_WIDTH-1
		if y < 0:
			y = 0
		elif y > BATTLEFIELD_HEIGHT-1:
			y = BATTLEFIELD_HEIGHT-1
		return (x,y)
	
	def SIM_change_tile(self, x,y, tile):
		if not self.SIM_coord_is_valid_range(x,y):
			return
		battleField.setTile(x, y, tile)
		if tile != BattlefieldTile.PYRAMID_HQ:
			tankIndex = self.findTankOnTile(x, y)
			if tankIndex != 0:
				battleField.setTile(x, y, tile | 0x80)

	def findRandomPosition(self,tankIndex):
		tankX = None
		tankY = None
		isValid = False
		for tries in range(500):
			tankX = random.randint(1,62)
			tankY = random.randint(1,62)
			isValid = self.isValidField(tankX, tankY, -1)
			if isValid:
				break
		if not isValid:
			for y in range(1,62):
				for x in range(1,62):
					if self.isValidField(x, y, -1):
						isValid = True
						tankX = x
						tankY = y
						break
		if isValid:
			if tankIndex < 0:
				self.headquarters.append((tankX, tankY))
			else:
				self.setTankVar(tankIndex, TankVar.TANKX, tankX)
				self.setTankVar(tankIndex, TankVar.TANKY, tankY)
				# mark field with tank
				oldTile = battleField.getTile(tankX, tankY)
				battleField.setTile(tankX, tankY, oldTile | 0x80)
		return isValid

	def SIM_tank_reset_destination_pos(self):
		tank = self.currentTank
		tank.setTankVar(TankVar.TANKDESTX, tank.getTankVar(TankVar.TANKX))
		tank.setTankVar(TankVar.TANKDESTY, tank.getTankVar(TankVar.TANKY))

	def SIM_tank_calc_move_direction(self, tankX, tankY, wantedNewX, wantedNewY):
		if tankX < wantedNewX:
			tankX += 1
		elif tankX > wantedNewX:
			tankX -= 1
		if tankY < wantedNewY:
			tankY += 1
		elif tankY > wantedNewY:
			tankY -= 1
		return (tankX, tankY)

	def SIM_calc_line_to_destination(self,startX,startY,midX,midY,endX,endY):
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
	
	def SIM_scan_follow_lightofsight(self,y,x,destinationY,destinationX):
		tankX = x
		tankY = y
		while True:
			(x,y) = self.SIM_calc_line_to_destination(tankX,tankY,x,y,destinationX,destinationY)
			if y == destinationY and x == destinationX:
				return False
			tile = battleField.getTile(x,y)
			if (tile & 0x80) == 0x80: # tank on the new field?
				return True
			if TileCollisionTable[tile] >= TileCollType.TREE:
				break
		return True

	def SIM_calc_dir_from_yx1_yx2(y1,x1,y2,x2):
		if x1 == x2:
			if y1 < y2:
				return Direction.SOUTH
			else:
				return Direction.NORTH
		elif x1 < x2:
			if y1 < y2:
				return Direction.SOUTHEAST
			elif y2 < y1:
				return Direction.NORTHEAST
			return Direction.EAST
		else:
			if y1 < y2:
				return Direction.SOUTHWEST
			elif y2 < y1:
				return Direction.NORTHWEST
			return Direction.WEST

	def SIM_TankCmd_burn_fuel_cycle(self):
		tank = self.tanks[self.currentTankIndex]
		tank.driveSystemWeight -= 3
		if tank.driveSystemWeight < 1:
			tank.driveSystemWeight = gDriveSystemWeightTable[tank.driveSystem]
			if tank.EnergyMiser:
				tank.driveSystemWeight << 1
			fuelLevel = tank.getTankVar(TankVar.FUELLEVEL) - 1
			if fuelLevel < 1 and tank.getTankVar(TankVar.FUELLEVEL) != 0:
					# Tank ran out of fuel
				tank.setTankVar(TankVar.SHIELDUP, False)
				self.teamMemberCount[self.tankTeams[self.currentTankIndex] & 0xf] -= 1
				self.outOfFuelTanks[len(self.tanks) - self.activeTankCount] = self.currentTankIndex
				self.activeTankCount -= 1
			tank.setTankVar(TankVar.FUELLEVEL, fuelLevel)

	def SIM_TankCmd_apply_damage(self, tankIndex, var, maxDamage):
		tank = self.tanks[tankIndex]
		# reduce the maximum damage depending on the tank class
		maxDamage >>= [0,0,0,2,0,2,1,2,1,1][tank.tankClass-1]
		val = min(tank.getTankVar(var) + 1 + maxDamage, 100)
		tank.setTankVar(var, val)
		if val >= 100 and (var == TankVar.INTDAMAGE or var == TankVar.ARMORDAMAGE):
			if not tank.getTankVar(TankVar.ISDEAD):
				tank.setTankVar(TankVar.ISDEAD, True)

	def SIM_scanner_calculation(self):
		tank = self.currentTank
		objInfo = tank.getTankVar(TankVar.SCANNERLOCKEDOBJ)
		if objInfo == 0:
			return False
		if objInfo & 0x80:
			self.SIM_OPCODE_25_UNLOCK()
			return False
		destTank = self.tanks[objInfo & 0xF]
		if (objInfo >> 4) == 2:
			var = TankVar.ENEMYFOUND
		else:
			var = TankVar.OBJTYPE
		if tank.getTankVar(var) == 0:
			self.SIM_OPCODE_25_UNLOCK()
			return False
		if not destTank.getTankVar(TankVar.ISDEAD):
			dtankX = destTank.getTankVar(TankVar.TANKX)
			dtankY = destTank.getTankVar(TankVar.TANKY)
			if SIM_scan_follow_lightofsight(tank.getTankVar(TankVar.TANKX), tank.getTankVar(TankVar.TANKY), dtankX, dtankY):
				self.SIM_OPCODE_25_UNLOCK()
				return False
			tank.setTankVar(var - 3, dtankX)
			tank.setTankVar(var - 2, dtankY)
			dir = SIM_calc_dir_from_yx1_yx2(tank.getTankVar(TankVar.TANKX), tank.getTankVar(TankVar.TANKY), dtankX, dtankY)
			tank.setTankVar(TankVar.SCANDIR, dir)
			return True
		self.SIM_OPCODE_25_UNLOCK()
		return False

	def SIM_tank_process_move(self):
		tank = self.currentTank
		tankX = tank.getTankVar(TankVar.TANKX)
		tankY = tank.getTankVar(TankVar.TANKY)
		wantedNewX = tank.getTankVar(TankVar.TANKDESTX)
		wantedNewY = tank.getTankVar(TankVar.TANKDESTY)
		if tankX == wantedNewX and tankY == wantedNewY:
			return False
		if tank.getTankVar(TankVar.TREADDAMAGE) < 100 and tank.driveSystem != 0:
			pass
		else:
			# no drive system or threads are gone
			self.SIM_tank_reset_destination_pos();
			return False
		(tankX,tankY) = self.SIM_tank_calc_move_direction(tankX,tankY,wantedNewX,wantedNewY)
		# self.SIM_tank_play_sound_if_display(SOUND_EFFECT_TANK_MOVING)
		self.SIM_TankCmd_burn_fuel_cycle()
		self.SIM_TankCmd_burn_fuel_cycle()
		self.tanksIdleCounter = 0 # reset idle counter
		self.neededCPUCycles = 40 # default time for moveing a single field
		self.neededCPUCycles += [0,5,10,0,5,5,0,10,5,5,0,0][tank.tankClass]
		self.neededCPUCycles += [0,8,4,0,-3,-6,-7,-10,-13,-17,-20,0][tank.driveSystem]
		tile = battleField.getTile(tankX,tankY)
		if (tile & 0x80) == 0x80: # tank on the new field?
			self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.ARMORDAMAGE,3)
			self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.INTDAMAGE,2)
			self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.TREADDAMAGE,1)
			tankIndex = self.findTankOnTile(tankX, tankY)
			self.SIM_TankCmd_apply_damage(tankIndex,TankVar.ARMORDAMAGE,7)
			self.SIM_TankCmd_apply_damage(tankIndex,TankVar.INTDAMAGE,4)
			self.SIM_TankCmd_apply_damage(tankIndex,TankVar.TREADDAMAGE,2)
			self.SIM_tank_reset_destination_pos()
			return False
		else: # regular tile
			collisionTile = self.TileCollisionTable[tile]
			if collisionTile == self.TileCollType.WATER:
				# can this tank swim?
				if not [False,False,True,False,False,True,False,False,True,True,True,False][tank.tankClass]:
					self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.ARMORDAMAGE,2)
					self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.ARMORDAMAGE,2)
					self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.INTDAMAGE,25)
					self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.TREADDAMAGE,4)
			elif collisionTile == self.TileCollType.CRATER:
				#self.SIM_tank_play_sound_if_display(SOUND_EFFECT_COLLIDE)
				pass
			elif collisionTile == self.TileCollType.TREE:
				#self.SIM_tank_play_sound_if_display(SOUND_EFFECT_COLLIDE)
				self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.ARMORDAMAGE,5)
				self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.INTDAMAGE,2)
				self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.TREADDAMAGE,3)
				if random.randint(0,4) == 0: # 25% chance to bounce off
					self.SIM_tank_reset_destination_pos()
					return False
				self.SIM_change_tile(tankY,tankX,BattlefieldTile.BROWN_STUMP)
			elif collisionTile == self.TileCollType.HOUSES_HQ:
				#self.SIM_tank_play_sound_if_display(SOUND_EFFECT_COLLIDE)
				self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.ARMORDAMAGE,3)
				self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.INTDAMAGE,2)
				self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.TREADDAMAGE,2)
				if random.randint(0,4) == 0: # 25% chance to bounce off
					self.SIM_tank_reset_destination_pos()
					return False
				# BUG in Omega: it checks for collisionTile instead of tile, which is always true
				# This means: you can not destroy a HQ by driving into it
				if True or tile != BattlefieldTile.PYRAMID_HQ:
					self.SIM_change_tile(tankY,tankX,BattlefieldTile.CRATER)
				else:
					self.SIM_change_tile(tankY,tankX,BattlefieldTile.PYRAMID_HQ_EXPLOSION)
					if simulation.headquarters[0][0] == tankX and simulation.headquarters[0][0] == tankY:
						simulation.teamMemberCount[0] = 0
					else:
						simulation.teamMemberCount[1] = 0
			elif collisionTile == self.TileCollType.BUILDINGS_BARRIERS:
				#self.SIM_tank_play_sound_if_display(SOUND_EFFECT_COLLIDE)
				self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.ARMORDAMAGE,9)
				self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.INTDAMAGE,7)
				self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.TREADDAMAGE,6)
				self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.SCANDAMAGE,3)
				self.SIM_TankCmd_apply_damage(self.currentTankIndex,TankVar.WEAPDAMAGE,3)
				self.SIM_tank_reset_destination_pos()
				return False
			else:
				#self.SIM_tank_set_to_new_position(tank,tankY,tankX)
				tank.setTankVar(TankVar.TANKX, tankX)
				tank.setTankVar(TankVar.TANKY, tankY)
				return True
	
	def SIM_TankCmd_Move(self, distance, direction):
		self.currentTank.neededCPUCycles = 40
		x = self.currentTank.getTankVar(TankVar.TANKX) + [0,1,1,1,0,-1,-1,-1][direction] * distance
		if x < 0:
			x = 0
		elif x > BATTLEFIELD_WIDTH:
			x = BATTLEFIELD_WIDTH
		self.currentTank.setTankVar(TankVar.TANKDESTX, x)
		y = self.currentTank.getTankVar(TankVar.TANKY) + [-1,-1,0,1,1,1,0,-1][direction] * distance
		if y < 0:
			y = 0
		elif y > BATTLEFIELD_HEIGHT:
			y = BATTLEFIELD_HEIGHT
		self.currentTank.setTankVar(TankVar.TANKDESTY, y)

	def SIM_animate_tank_turn(self, tankIndex,direction,gunDirFollows):
		tank = self.tanks[tankIndex]
		tank.setTankVar(TankVar.TANKDIR, direction)
		if gunDirFollows:
			tank.setTankVar(TankVar.GUNDIR, direction)
			
	def SIM_TankCmd_TurnTank(self, direction):
		self.currentTank.neededCPUCycles = 16
		if self.currentTank.getTankVar(TankVar.TREADDAMAGE) < 100 and self.currentTank.driveSystem != 0 and self.currentTank.getTankVar(TankVar.FUELLEVEL) != 0:
			self.SIM_TankCmd_burn_fuel_cycle()
			self.SIM_animate_tank_turn(self.currentTankIndex, direction & 7, True)
			self.currentTank.setTankVar(TankVar.TANKDIR, direction & 7)

	def SIM_animate_gun_direction(self, tankIndex,direction):
		tank = self.tanks[tankIndex]
		tank.setTankVar(TankVar.GUNDIR, direction)
	
	def SIM_TankCmd_change_direction_scanner_gun(self, direction):
		self.currentTank.neededCPUCycles = 16
		if self.currentTank.getTankVar(TankVar.WEAPDAMAGE) < 100 and self.currentTank.weapon != 0 and self.currentTank.getTankVar(TankVar.FUELLEVEL) != 0:
			self.SIM_TankCmd_burn_fuel_cycle()
			self.SIM_animate_gun_direction(self.currentTankIndex, direction & 7)
			self.currentTank.setTankVar(TankVar.SCANDIR, direction & 7)
	
	def SIM_TankCmd_Scan(self, scanningMode,tankVar):
		self.currentTank.setTankVar(TankVar.SCANMODE, scanningMode)
		if scanningMode < Simulation.ScanningMode.AT_XY:
			self.currentTank.setTankVar(TankVar.SCANNERLOCKEDOBJ, 0)
			self.currentTank.neededCPUCycles = 8
		else:
			self.currentTank.neededCPUCycles = 4
		if scanningMode != Simulation.ScanningMode.ENEMY_HQ:
			self.currentTank.setTankVar(tankVar, 0) # ...TYPE
		self.currentTank.setTankVar(TankVar(int(tankVar) - 1), 0) # ...DIST
		self.currentTank.setTankVar(TankVar(int(tankVar) - 2), 0) # ...Y
		self.currentTank.setTankVar(TankVar(int(tankVar) - 3), 0) # ...X
		self.SIM_TankCmd_burn_fuel_cycle()
		scanDir = Direction(self.currentTank.getTankVar(TankVar.SCANDIR))
		if scanningMode < Simulation.ScanningMode.AT_XY:
			if self.currentTank.getTankVar(TankVar.SCANDAMAGE) >= 100:
				return
			if self.currentTank.scanner == 0:
				return
			if self.currentTank.getTankVar(TankVar.FUELLEVEL) == 0:
				return
			scanAngle = self.currentTank.getTankVar(TankVar.SCANANGLE)
			scanRange = self.currentTank.getTankVar(TankVar.SCANRANGE) 
			if self.currentTank.getTankVar(TankVar.SHIELDUP):
				scanRange >>= 1
			if (scanDir & 1):
				scanRange <<= 1
		else:
			if scanningMode == Simulation.ScanningMode.AT_XY:
				scanDir = Direction(Opcodes.SIM_OPCODE_get_parameter() & 7)
			elif scanningMode == Simulation.ScanningMode.OBSTRUCTION_AT_TANK_DIR:
				scanDir = Direction(self.currentTank.getTankVar(TankVar.TANKDIR))
			scanAngle = 0
			scanRange = 3
		self.SIM_animate_gun_direction(self.currentTankIndex, scanDir)
		scantableStartOffset = struct.unpack('>H',self.scantblFileData[(scanAngle * 8 + scanDir) * 2:(scanAngle * 8 + scanDir + 1) * 2])[0]
		scanTable = struct.unpack('>%db' % len(self.scantblFileData[0x50:]),self.scantblFileData[0x50:])
		
		tankX = self.currentTank.getTankVar(TankVar.TANKX)
		tankY = self.currentTank.getTankVar(TankVar.TANKY) 
		leftTileX = tankX
		leftTileY = tankY
		rightTileX = tankX
		rightTileY = tankY
		scantablePos = scantableStartOffset
		for srange in range(scanRange):
			if (scanTable[scantablePos] & 0xf0) == 0x80:
				scantablePos = scantableStartOffset + (scanTable[scantablePos] & 0xF)
			leftTileY += scanTable[scantablePos]
			leftTileX += scanTable[scantablePos + 1]
			rightTileY += scanTable[scantablePos + 2]
			rightTileX += scanTable[scantablePos + 3]
			scantablePos = scantablePos + 4
			(leftTileX,leftTileY) = self.SIM_clip_to_battlefield(leftTileX,leftTileY)
			(rightTileX,rightTileY) = self.SIM_clip_to_battlefield(rightTileX,rightTileY)
			y = leftTileY
			x = leftTileX
			while True:
				tile = battleField.getTile(x,y)
				if (tile & 0x80) == 0x00: # tank on the new field?
					collisionTile = self.TileCollisionTable[tile]
					collision = False
					# if we can for a tank, this field is clear of it
					if scanningMode != Simulation.ScanningMode.ENEMY_TANK:
						if scanningMode == Simulation.ScanningMode.CLOSEST_OBJECT:
							if self.TileCollType.CRATER < collisionTile:
								self.currentTank.setTankVar(tankVar, collisionTile) # ...TYPE
								collision = True
						elif scanningMode == Simulation.ScanningMode.ENEMY_HQ:
							if tile == BattlefieldTile.PYRAMID_HQ:
								pass
						elif scanningMode == Simulation.ScanningMode.AT_XY or scanningMode == Simulation.ScanningMode.OBSTRUCTION_AT_TANK_DIR or scanningMode == Simulation.ScanningMode.OBSTRUCTION_AT_SCANNER_DIR:
							if self.TileCollType.WATER < collisionTile:
								self.currentTank.setTankVar(tankVar, collisionTile) # ...TYPE
								collision = True
					if collision:
						angleTab = ['0º','30º','45º','60º','90º']
						print('Tank:(%d,%d) Scan:(%d,%d) dir:%s range:%d/%d angle:%s tile:%s, collision:%s' % (tankX,tankY, x,y, scanDir,srange,scanRange,angleTab[scanAngle], tile, collisionTile))
						dist = max(abs(tankX - x), abs(tankY - y))
						self.currentTank.setTankVar(TankVar(int(tankVar) - 1), dist) # ...DIST
						self.currentTank.setTankVar(TankVar(int(tankVar) - 2), y) # ...Y
						self.currentTank.setTankVar(TankVar(int(tankVar) - 3), x) # ...X
						return
				else:
					pass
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
			# scanning complete outside of the field
			if leftTileY == 0 and rightTileY == 0:
				break
			if leftTileX == 0 and rightTileX == 0:
				break
			if leftTileY >= BATTLEFIELD_HEIGHT-1 and rightTileY >= BATTLEFIELD_HEIGHT-1:
				break
			if leftTileX >= BATTLEFIELD_WIDTH-1 and rightTileX >= BATTLEFIELD_WIDTH-1:
				break
	

	def startup(self):
		self.teamMemberCount = [0] * self.MAX_TEAMS
		self.singlePlayerCount = 0
		for tankIndex in range(len(self.tanks)):
			tank = self.tanks[tankIndex]
			self.currentTank = tank
			self.currentTankIndex = tankIndex
			tank.currentPC = 0
			tank.neededCPUCycles = 0
			tank.stack = []
			keep = tank.getTankVar(TankVar.KEEPVAL)
			tank.resetTankVar()
			tank.setTankVar(TankVar.KEEPVAL, keep)
			if self.tankYPositions[tankIndex] < BATTLEFIELD_HEIGHT:
				tank.setTankVar(TankVar.TANKX, self.tankXPositions[tankIndex])
				tank.setTankVar(TankVar.TANKY, self.tankYPositions[tankIndex])
				# mark field with tank
				oldTile = battleField.getTile(self.tankXPositions[tankIndex], self.tankYPositions[tankIndex])
				battleField.setTile(self.tankXPositions[tankIndex], self.tankYPositions[tankIndex], oldTile | 0x80)
			else:
				if not self.findRandomPosition(tankIndex):
					return False
			if tank.scanner == 10:
				tank.setTankVar(TankVar.SCANANGLE, 4)
			else:
				tank.setTankVar(TankVar.SCANANGLE, ((tank.scanner - 1) % 3) + 1)
			if tank.scanner <= 3:
				srange = 20
			elif tank.scanner <= 6:
				srange = 35
			else:
				srange = 50
			tank.setTankVar(TankVar.SCANRANGE, srange)
			tank.setTankVar(TankVar.FUELLEVEL, tank.fuelCells * 10)
			tank.driveSystemWeight = gDriveSystemWeightTable[tank.driveSystem]
			self.SIM_tank_reset_destination_pos()
			tank.setTankVar(TankVar.TANKNUM, (self.tankTeams[tankIndex] >> 4) & 0xF)
			tank.setTankVar(TankVar.TANKWEAPON, tank.weapon)
			if tank.RepairKit:
				tank.setTankVar(TankVar.KITSLEFT, 4)
			if tank.Launcher:
				tank.setTankVar(TankVar.REMOTESLEFT, 4)
			if self.tankTeams[tankIndex] == 0:
				self.singlePlayerCount += 1
			else:
				teamIndex = (self.tankTeams[tankIndex] & 0xF) - 1
				tank.setTankVar(TankVar.ALLYHQX, self.headquarters[teamIndex][0])
				tank.setTankVar(TankVar.ALLYHQY, self.headquarters[teamIndex][1])
				self.teamMemberCount[teamIndex] += 1
				tank.setTankVar(TankVar.SWITCHED_ON, True)
		self.lastKeyPressed = None
		#SIM_select_current_tank(0,0)
		self.tanksIdleCounter = 0
		self.activeTankCount = len(self.tanks)
		self.enemyDistY = 0
		self.enemyDistX = 0
		self.toggleFlagEachRound = False
		return True

	def SIM_is_stopped_running(self):
		if self.activeTankCount < 1:
			return True # only one tank left
		if self.tanksIdleCounter >= 0x1400:
			return True # no tank moved for a significant time
		if self.singlePlayerCount != 0:
			return False # single player still alive
		if self.teamMemberCount[0] != 0 and teamMemberCount[1] != 0:
			return False # all teams are still alive
		return True # all players dead or only one team left
	
	def execute_opcode(self, opcode):
		class Opcodes:
			# common opcode functions
			def SIM_OPCODE_get_parameter():
				val = self.currentTank.pcode[self.currentPC]
				self.currentPC += 1
				if val & 0x80:
					varIndex = val & 0x7F
					if varIndex < 0x30:
						return self.currentTank.getTankVar(TankVar(varIndex + int(TankVar.USERVARS_BASE)))
					else:
						return self.currentTank.getTankVar(varIndex - 0x30)
				else:
					return val
				
			def SIM_OPCODE_get_label_destination():
				msb = self.currentTank.pcode[self.currentPC]
				lsb = self.currentTank.pcode[self.currentPC + 1]
				self.currentPC += 2
				destAddr = (msb << 8) | lsb
				if (destAddr & 0x3FFF) >= len(self.currentTank.pcode):
					print('Lab 0x%x/0x%x tnk %d off 0x%x' % (destAddr, len(self.currentTank.pcode), self.currentTankIndex, self.currentPC))
					sys.exit(0)
				return destAddr
			
			def SIM_OPCODE_COMPARE(a,compOp,b):
				if compOp == CompareOp.EQUAL:
					return a == b
				if compOp == CompareOp.NOT_EQUAL:
					return a != b
				if compOp == CompareOp.LESS_THAN:
					return a < b
				if compOp == CompareOp.GREATER_THAN:
					return a > b
				if compOp == CompareOp.LESS_EQUAL:
					return a <= b
				if compOp == CompareOp.GREATER_EQUAL:
					return a >= b
				return False
			
			def SIM_OPCODE_IF(cond):
				if cond == False:
					self.currentPC += 2
				else:
					Opcodes.OPCODE_31() # BRANCH TO #LABEL
					
			def SIM_OPCODE_ASSIGN_VAR(var, value):
				if value < 0:
					value = 0
				elif value > 100:
					value = 100
				self.currentTank.setTankVar(TankVar((var & 0x1F) + TankVar.USERVARS_BASE), value)

			def SIM_OPCODE_DO(destAddr):
				self.currentTank.stack.append(self.currentPC)
				self.currentPC = destAddr & 0x7FFF
	
			# direct implementation for all opcodes
			def OPCODE_00(): # RESUME
				if len(tank.stack) == 0:
					self.currentPC = 0
				else:
					Opcodes.OPCODE_33()
			def OPCODE_01(): # MOVE [TANK] FORWARD #CONST64
				direction = self.currentTank.getTankVar(TankVar.TANKDIR)
				distance = Opcodes.SIM_OPCODE_get_parameter()
				self.SIM_TankCmd_Move(distance, direction)
			def OPCODE_02(): # MOVE [TANK] BACKWARD #CONST64
				direction = (self.currentTank.getTankVar(TankVar.TANKDIR) + 4) & 7
				distance = Opcodes.SIM_OPCODE_get_parameter()
				self.SIM_TankCmd_Move(distance, direction)
			def OPCODE_04(): # SELF DESTRUCT
				if not self.currentTank.getTankVar(TankVar.ISDEAD):
					self.currentTank.setTankVar(TankVar.ISDEAD, 1)
			def OPCODE_05(): # TURN [TANK] LEFT #CONST8
				dirOffset = Opcodes.SIM_OPCODE_get_parameter()
				self.SIM_TankCmd_TurnTank(self.currentTank.getTankVar(TankVar.TANKDIR) - dirOffset)
			def OPCODE_06(): # TURN [TANK] RIGHT #CONST8
				dirOffset = Opcodes.SIM_OPCODE_get_parameter()
				self.SIM_TankCmd_TurnTank(self.currentTank.getTankVar(TankVar.TANKDIR) - dirOffset)
			def OPCODE_07(): # TURN [TANK] TO #CONST8
				self.SIM_TankCmd_TurnTank(Opcodes.SIM_OPCODE_get_parameter())
			def OPCODE_15(): # ROTATE [SCANNER] LEFT #CONST8
				dirOffset = Opcodes.SIM_OPCODE_get_parameter()
				self.SIM_TankCmd_change_direction_scanner_gun(self.currentTank.getTankVar(TankVar.SCANDIR) - dirOffset)
			def OPCODE_16(): # ROTATE [SCANNER] RIGHT #CONST8
				dirOffset = Opcodes.SIM_OPCODE_get_parameter()
				self.SIM_TankCmd_change_direction_scanner_gun(self.currentTank.getTankVar(TankVar.SCANDIR) + dirOffset)
			def OPCODE_17(): # ROTATE [SCANNER] TO #CONST8
				directory = Opcodes.SIM_OPCODE_get_parameter()
				self.SIM_TankCmd_change_direction_scanner_gun(directory)
			def OPCODE_24(): # DETECT [OBSTRUCTION] AT TANK DIRECTION
				self.SIM_TankCmd_Scan(self.ScanningMode.OBSTRUCTION_AT_TANK_DIR,TankVar.OBSTACLETYPE)
			def OPCODE_27(): # IF [MOVEMENT] [IS] OBSTRUCTED THEN
				Opcodes.SIM_OPCODE_IF(self.currentTank.getTankVar(TankVar.OBSTACLEDIST) == 1)
			def OPCODE_31(): # BRANCH TO #LABEL
				destAddr = Opcodes.SIM_OPCODE_get_label_destination()
				if (destAddr & 0x8000) == 0:
					self.currentPC = destAddr
				else:
					Opcodes.SIM_OPCODE_DO(destAddr)
			def OPCODE_32(): # DO #LABEL
				Opcodes.SIM_OPCODE_DO(Opcodes.SIM_OPCODE_get_label_destination())
			def OPCODE_33(): # RESUME
				if len(self.currentTank.stack):
					self.currentPC = self.currentTank.stack[-1]
					self.currentTank.stack = self.currentTank.stack[:-1]
			def OPCODE_34(): # #ASSIGNABLE = #VAR_NUM
				var = self.currentTank.pcode[self.currentPC]
				self.currentPC += 1
				val = Opcodes.SIM_OPCODE_get_parameter()
				Opcodes.SIM_OPCODE_ASSIGN_VAR(var, val)
			def OPCODE_3a(): # SCAN FOR [ENEMY] TANK
				self.SIM_TankCmd_Scan(self.ScanningMode.ENEMY_TANK,TankVar.ENEMYFOUND)
			def OPCODE_3b(): # IF [ENEMY] TANK [WAS] FOUND THEN
				Opcodes.SIM_OPCODE_IF(self.currentTank.getTankVar(TankVar.ENEMYFOUND) != 0)
			def OPCODE_40(): # IF #VAR #COND #VAR_NUM THEN
				a = Opcodes.SIM_OPCODE_get_parameter()
				condition = self.currentTank.pcode[self.currentPC]
				self.currentPC += 1
				b = Opcodes.SIM_OPCODE_get_parameter()
				Opcodes.SIM_OPCODE_IF(Opcodes.SIM_OPCODE_COMPARE(a, condition, b))
	
		try:
			opcodeCode = getattr(Opcodes, 'OPCODE_%02x' % opcode)
		except:
			followingOpcodes = self.currentTank.pcode[self.currentPC:]
			print('### %#06x: Unknown Opcode:%#04x:%s' % (self.currentPC,opcode, binascii.hexlify(followingOpcodes[:10]).decode('utf8')))
			sys.exit(0)
			return
		opcodeCode()

	def logTank(self, tank, updateHistory=False):
		global ypos
		logWindowRenderer.clear()
		ypos = 0
		def logText(str):
			global ypos
			xpos = 10
			for text in str.split(':'):
				text = text.strip(' ').strip('\t')
				texture = Texture.from_surface(logWindowRenderer, logFont.render(text, False, (0, 0, 0)))
				texture.draw(dstrect=(xpos,ypos))
				xpos += 120
			ypos += 12
		logText('Tank Name:%s' % tank.tnkName)
		logText('Tank Class:%s' % gTankUnits['Tank Class'].names[tank.tankClass])
		logText('Fuel Cells:%s' % gTankUnits['Fuel Cells'].names[tank.fuelCells])
		logText('Drive System:%s' % gTankUnits['Drive System'].names[tank.driveSystem])
		logText('Weapon Type:%s' % gTankUnits['Weapon Type'].names[tank.weapon])
		logText('Scanner:%s' % gTankUnits['Scanner'].names[tank.scanner])
		ypos += 12
		disass = PcodeDisassembler(symbols=tank.tnkSymbolTable)
		def labelForAddress(addr):
			label = disass.findLabel(addr)
			if not label:
				if tank.tnkSymbolTable:
					pos = tank.currentPC - 1
					while pos > 0:
						label = disass.findLabel(pos)
						if label:
							label += '+%d' % (tank.currentPC - pos)
							break
						pos -= 1
				else:
					label = 'L%04x' % tank.currentPC
			return label
		logText('PC:%s' % labelForAddress(tank.currentPC))
		logText('WAITCYCLES:%d' % tank.neededCPUCycles)
		logText('FUELCYCLES:%d' % tank.driveSystemWeight)
		logText('IDLECYCLES:%d' % self.tanksIdleCounter)
		for sindex in range(8):
			if sindex < len(tank.stack):
				logText('STACK #%d:%s' % (sindex,labelForAddress(tank.stack[sindex])))
			else:
				logText('STACK #%d:<empty>' % (sindex))
		ypos += 12
		if updateHistory:
			(offset,disassOutput) = disass.Disassemble(tank.pcode,tank.currentPC)
			label = labelForAddress(tank.currentPC)
			tank.opcodeHistory.append((label,disassOutput))
			while len(tank.opcodeHistory) > 30:
				del tank.opcodeHistory[0]
		for history in tank.opcodeHistory:
			logText('%s:%s' % history)
		ypos += 12
		for key in sorted(tank.variables):
			name = '%s' % key
			if name.startswith('TankVar.'):
				name = name.split('.')[1]
			if name == 'USERVARS_BASE':
				name = 'USERVARS_0'
				ypos += 6
			if name.startswith('USERVARS_'):
				name = disass.getVariableName(int(name.split('_')[1]))
			logText('%s:%d' % (name, tank.variables[key]))
		logWindowRenderer.present()
	
	def process(self):
		exitFlag = False
		while not exitFlag:
			self.tanksIdleCounter += 1
			for tankIndex in range(len(self.tanks)):
				self.currentTankIndex = tankIndex
				self.currentTank = self.tanks[tankIndex]
				self.logTank(self.currentTank)
				if self.currentTank.getTankVar(TankVar.ISDEAD): # dead tanks are ignored
					continue
				# skip processing every other cycle, except if the Accelerator is installed
				if self.toggleFlagEachRound and not self.currentTank.Accelerator and self.currentTank.neededCPUCycles > 10:
					continue
				# wait till the tank CPU is available
				if self.currentTank.neededCPUCycles > 0:
					self.currentTank.neededCPUCycles -= 1
					continue
				# no opcode processing, while the tank is in motion
				if self.currentTank.getTankVar(TankVar.TANKX) == self.currentTank.getTankVar(TankVar.TANKDESTX) and self.currentTank.getTankVar(TankVar.TANKY) == self.currentTank.getTankVar(TankVar.TANKDESTY):
					# process opcode
					self.currentPC = self.currentTank.currentPC
					opcode = self.currentTank.pcode[self.currentPC]
					self.currentPC += 1
					self.execute_opcode(opcode)
					self.logTank(self.currentTank,updateHistory=True)
					self.currentTank.currentPC = self.currentPC
				if self.currentTank.getTankVar(TankVar.SHIELDUP):
					simulation.SIM_TankCmd_burn_fuel_cycle()
				if self.currentTank.getTankVar(TankVar.FUELLEVEL):
					scanningDetectedFlag = False
					if self.currentTank.getTankVar(TankVar.SCANDAMAGE) < 100 and self.currentTank.getTankVar(TankVar.SCANANGLE) != 0:
						scanningDetectedFlag = self.SIM_scanner_calculation()
					movementFlag = self.SIM_tank_process_move()
					if scanningDetectedFlag or movementFlag:
						if self.currentTank.getTankVar(TankVar.SCANDAMAGE) < 100 and self.currentTank.getTankVar(TankVar.SCANANGLE) != 0:
							pass # SIM_tank_update_scanner_vars(tank)
			if not exitFlag:
				pass # SIM_check_for_dead_tank()
			self.toggleFlagEachRound = not self.toggleFlagEachRound

			exitFlag = True # for testing ONLY

simulation = Simulation(['./USER/VIPER.TNK']*1)
simulation.tankXPositions[0] = 34
simulation.tankYPositions[0] = 24
simulation.startup()

clock = pygame.time.Clock()
running = True
tankDir = 0
gunDir = 2
scanDir = 4
while running:
	for event in pygame.event.get():
		if event.type == pygame.KEYDOWN:
			if event.key == pygame.K_ESCAPE:
				running = False
		elif event.type == pygame.QUIT:
			running = False

	# draw the satellite view
	if satelliteRenderer:
		satelliteRenderer.clear()
		for y in range(0,BATTLEFIELD_HEIGHT):
			for x in range(0,BATTLEFIELD_WIDTH):
				tile = battleField.getTile(x,y)
				if (tile & 0x80) == 0:
					satelliteRenderer.draw_color = tileLibraries.currentColorTable[satelliteTerrainMapColors[tile]]
					satelliteRenderer.fill_rect(pygame.Rect(x * SATELLITE_BLOCK_SIZE,y * SATELLITE_BLOCK_SIZE,(x+1) * SATELLITE_BLOCK_SIZE,(y+1) * SATELLITE_BLOCK_SIZE))
		satelliteRenderer.present()

	battleFieldRenderer.clear()
	def drawTile(tile, x, y):
		tile.texture.draw(dstrect=(x * SIZE - tile.xOffset,y * SIZE - tile.yOffset + 16))

	# draw the battlefield
	for y in range(0,BATTLEFIELD_HEIGHT):
		for x in range(0,BATTLEFIELD_WIDTH):
			tile = terrainTiles[battleField.getTile(x,y) & 0x7F]
			drawTile(tile,x,y)

	simulation.process()
	if simulation.SIM_is_stopped_running(): # game over?
		#break
		pass
	
	for tank in simulation.tanks:
		if tank.getTankVar(TankVar.ISDEAD):
			continue
		
		def drawTankTile(tileIndex, x, y):
			direction = tileIndex & 7
			if direction == 0:
				direction = 7
			else:
				direction -= 1
			tileIndex = (tileIndex & ~7) | direction
			tile = tanksTiles[tileIndex]
			tile.texture.draw(dstrect=(x * SIZE - tile.xOffset,y * SIZE - tile.yOffset + 16))
	
		def drawTank(tankX, tankY, tankDir, gunDir, scanDir):
			drawTankTile(tankDir, tankX,tankY)
			drawTankTile(gunDir+8, tankX,tankY)
			if scanDir != None:
				scanXOffset = 0
				scanYOffset = 0
				if scanDir >= 1 and scanDir <= 3:
					scanXOffset += 1
				elif scanDir >= 5 and scanDir <= 7:
					scanXOffset -= 1
				if scanDir <= 1 or scanDir >= 7:
					scanYOffset -= 1
				elif scanDir >= 3 and scanDir <= 5:
					scanYOffset += 1
				drawTankTile(scanDir+16,tankX+scanXOffset,tankY+scanYOffset)
		
		tankDir = tank.getTankVar(TankVar.TANKDIR)
		gunDir = tank.getTankVar(TankVar.GUNDIR)
		scanDir = tank.getTankVar(TankVar.SCANDIR)
		drawTank(tank.getTankVar(TankVar.TANKX), tank.getTankVar(TankVar.TANKY), tankDir, gunDir, None)#tank.getTankVar(TankVar.SCANDIR))
	
	battleFieldRenderer.present()
	
	#clock.tick(20)
	