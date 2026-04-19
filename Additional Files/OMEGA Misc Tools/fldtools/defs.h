/*********************************************

 Common definitions for the simulator and
 other programs

*********************************************/

#include<stdio.h>
#include<math.h>
#include<string.h>
#include<stdlib.h>
#include<time.h>

#define MSDOS
#define DEBUG
/*#define X*/
#define SILENT

#ifndef X
#define TRCSTDERR
#endif

#ifndef M_PI
#define M_PI        3.14159265358979323846
#endif
#ifndef M_PI_2
#define M_PI_2      1.57079632679489661923
#endif
#ifndef M_PI_4
#define M_PI_4      0.785398163397448309616
#endif
#ifndef M_2_PI
#define M_2_PI      (2*M_PI)
#endif

typedef unsigned char UBYTE;
typedef unsigned short UWORD;
typedef unsigned long ULONG;
typedef UBYTE boolean;
typedef UBYTE byte;
typedef UWORD word;
typedef char *string;

#define yes 1
#define no 0
#define TRUE 1
#define FALSE 0

#define FIELDWIDTH 64
#define FIELDHEIGHT 64

#define DESTROYEDTANK 0x51
#define OBJ_NONE 0
#define OBJ_ROAD 1
#define OBJ_GRASS 1
#define OBJ_WATER 2
#define OBJ_WRECK 3
#define OBJ_SQUASHED_TREE 3
#define OBJ_TREE 4
#define OBJ_HOUSE 5
#define OBJ_HQ 5
#define OBJ_BUILDING 6
#define OBJ_BARRIER 6

#define TankStackSize 256
typedef byte field[FIELDHEIGHT][FIELDWIDTH];

#define SP_ENERGYMISER	0x0001
#define SP_COMMLINK	0x0002
#define SP_REPAIRKIT	0x0004
#define SP_SCANNERLOCK	0x0008
#define SP_LISTENER	0x0010
#define SP_JAMMER	0x0020
#define SP_LAUNCHER	0x0040
#define SP_SHIELD	0x0080
#define SP_ACCELERATOR	0x0100

typedef struct 
{
 string name;
 short tanknum;
 short teamnum;
 byte hullclass;
 byte fuelclass;
 short driveclass;
 short weapclass;
 short scannerclass;
 word specials;
 boolean locked;
 byte obstruction;
 short lastscannedx,lastscannedy;
 boolean enemyfound,objectfound;
 boolean shield_up;
 word PC;
 ULONG fuelcounter;
#ifdef DEBUG
 byte labelcnt;
 byte varcnt;
 word labaddrs[64];
 char labels[64][14];
 char vars[32][14];
#endif
 byte parmoffs;
 byte status; 
 word waitcnt;
 word count;
 word place;
 word System_Stack[TankStackSize];
 word System_SP;
/* word User_Stack[TankStackSize];
 word User_SP;*/
 byte *mem;
} Tank;

#define inactive 0
#define active 1

/* System variables */

#define SV_ScanDir 0xB1&0x7F
#define SV_NotUsed 0xB2&0x7F
#define SV_ScanDamage 0xB4&0x7F
#define SV_ObjX 0xB5&0x7F
#define SV_ObjY 0xB6&0x7F
#define SV_ObjDist 0xB7&0x7F
#define SV_ObjType 0xB8&0x7F
#define SV_EnemyX 0xB9&0x7F
#define SV_EnemyY 0xBA&0x7F
#define SV_EnemyDist 0xBB&0x7F
#define SV_ObstacleX 0xBD&0x7F
#define SV_ObstacleY 0xBE&0x7F
#define SV_ObstacleDist 0xBF&0x7F
#define SV_ObstacleType 0xC0&0x7F
#define SV_IntDamage 0xC1&0x7F
#define SV_FuelLevel 0xC2&0x7F
#define SV_TankDir 0xC3&0x7F
#define SV_TankX 0xC6&0x7F
#define SV_TankY 0xC7&0x7F
#define SV_TreadDamage 0xC8&0x7F
#define SV_ArmorDamage 0xC9&0x7F
#define SV_TankNum 0xCA&0x7F
#define SV_WeapDamage 0xCC&0x7F
#define SV_AllyX 0xCD&0x7F
#define SV_AllyY 0xCE&0x7F
#define SV_AllyDist 0xCF&0x7F
#define SV_AllyDir 0xD0&0x7F
#define SV_AllyEnemyX 0xD1&0x7F
#define SV_AllyEnemyY 0xD2&0x7F
#define SV_AllyEnemyDist 0xD3&0x7F
#define SV_AllyEnemyDir 0xD4&0x7F
#define SV_KitsLeft 0xD5&0x7F
#define SV_RemotesLeft 0xD6&0x7F
#define SV_AllyCode 0xD7&0x7F
#define SV_XYDist 0xD9&0x7F
#define SV_EnemyHQX 0xDA&0x7F
#define SV_EnemyHQY 0xDB&0x7F
#define SV_EnemyHQDist 0xDC&0x7F
#define SV_RandomNum 0xDD&0x7F
#define SV_CopyNum 0xDE&0x7F
#define SV_AllyNum 0xDF&0x7F
#define SV_CopyX 0xE0&0x7F
#define SV_CopyY 0xE1&0x7F
#define SV_CopyDist 0xE2&0x7F
#define SV_CopyDir 0xE3&0x7F
#define SV_CopyEnemyX 0xE4&0x7F
#define SV_CopyEnemyY 0xE5&0x7F
#define SV_CopyEnemyDist 0xE6&0x7F
#define SV_CopyEnemyDir 0xE7&0x7F
#define SV_CopyCode 0xE8&0x7F
#define SV_AllyHQX 0xE9&0x7F
#define SV_AllyHQY 0xEA&0x7F
