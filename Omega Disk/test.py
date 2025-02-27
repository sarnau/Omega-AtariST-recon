#!/usr/bin/env python3

import sys
import os
import random
import pygame
import binascii
from Omega_Tile_Library import * # the tile library
from Omega_Tank_Reader import * # the tank library

if pygame.get_sdl_version()[0] < 2:
	raise SystemExit('Omega requires pygame 2 and SDL2. _sdl2 is experimental and will change.')
from pygame._sdl2 import Window, Renderer, Texture

pygame.init()

tileLibraries = OmegaTileLibrary( ('TERRAIN.TLB', 'CREDITS.TLB'))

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
	
	
class Battlefield:
	battleField = None
	def load(self,filename):
		bf = list(open(filename,'rb').read())
		self.battleField = []
		for tile in bf:
			self.battleField.append(tile)
	def getTile(self,x,y):
		return self.battleField[x + y * BATTLEFIELD_WIDTH]
	def setTile(self,x,y,tile):
		self.battleField[x + y * BATTLEFIELD_WIDTH] = tile
		
battleField = Battlefield()
battleField.load('./_FL/AUSTIN.FL')


battleFieldRenderer.clear()
for y in range(0,BATTLEFIELD_HEIGHT):
	for x in range(0,BATTLEFIELD_WIDTH):
		tile = terrainTiles[battleField.getTile(x,y) & 0x7F]
		tile.texture.draw(dstrect=(x * SIZE - tile.xOffset,y * SIZE - tile.yOffset + 16))
battleFieldRenderer.present()


clock = pygame.time.Clock()
running = True
while running:
	for event in pygame.event.get():
		if event.type == pygame.KEYDOWN:
			if event.key == pygame.K_ESCAPE:
				running = False
		elif event.type == pygame.QUIT:
			running = False

	if False:
		battleFieldRenderer.clear()
		x = 1
		y = 1
		t = battleField.getTile(x,y) & 0x7F
		t += 1
		if t >= len(terrainTiles):
			t = 0
		battleField.setTile(x,y, t)
		tile = terrainTiles[battleField.getTile(x,y) & 0x7F]
		tile.texture.draw(dstrect=(x * SIZE - tile.xOffset,y * SIZE - tile.yOffset + 16))
		battleFieldRenderer.present()

	clock.tick(0)
	battleFieldWindow.title = str('FPS:%5.1f' % clock.get_fps())
