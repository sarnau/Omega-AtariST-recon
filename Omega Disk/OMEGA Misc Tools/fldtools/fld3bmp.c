/*************************************************

  fld3bmp - create a full size bitmap map from a
  .FLD file

*************************************************/

#include "defs.h"
#include <stdio.h>

typedef int                 BOOL;
#define FALSE               0
#define TRUE                1

typedef unsigned char       BYTE;
typedef unsigned short      WORD;
typedef unsigned long       DWORD;

typedef unsigned short        UINT;

typedef signed long         LONG;

#define FAR
#define NEAR

typedef struct tagBITMAP
{
    WORD     bmType;
    WORD     bmWidth;
    WORD     bmHeight;
    WORD     bmWidthBytes;
    BYTE    bmPlanes;
    BYTE    bmBitsPixel;
    void FAR* bmBits;
} BITMAP ;
typedef BITMAP*       PBITMAP;
typedef BITMAP NEAR* NPBITMAP;
typedef BITMAP FAR*  LPBITMAP;

/* Bitmap Header structures */
typedef struct tagRGBTRIPLE
{
    BYTE    rgbtBlue;
    BYTE    rgbtGreen;
    BYTE    rgbtRed;
} RGBTRIPLE  ;
typedef RGBTRIPLE FAR* LPRGBTRIPLE;

typedef struct tagRGBQUAD
{
    BYTE    rgbBlue;
    BYTE    rgbGreen;
    BYTE    rgbRed;
    BYTE    rgbReserved;
} RGBQUAD ;
typedef RGBQUAD FAR* LPRGBQUAD;

/* structures for defining DIBs */
typedef struct tagBITMAPCOREHEADER
{
    DWORD   bcSize __attribute__ ((packed));;
    short   bcWidth;
    short   bcHeight;
    WORD    bcPlanes;
    WORD    bcBitCount;
} BITMAPCOREHEADER ;
typedef BITMAPCOREHEADER*      PBITMAPCOREHEADER;
typedef BITMAPCOREHEADER FAR* LPBITMAPCOREHEADER;

typedef struct tagBITMAPINFOHEADER
{
    DWORD   biSize __attribute__ ((packed));;
    LONG    biWidth;
    LONG    biHeight;
    WORD    biPlanes;
    WORD    biBitCount;
    DWORD   biCompression __attribute__ ((packed));;
    DWORD   biSizeImage __attribute__ ((packed));;
    LONG    biXPelsPerMeter;
    LONG    biYPelsPerMeter;
    DWORD   biClrUsed __attribute__ ((packed));;
    DWORD   biClrImportant __attribute__ ((packed));;
} BITMAPINFOHEADER ;
typedef BITMAPINFOHEADER*      PBITMAPINFOHEADER;
typedef BITMAPINFOHEADER FAR* LPBITMAPINFOHEADER;

/* constants for the biCompression field */
#define BI_RGB      0L
#define BI_RLE8     1L
#define BI_RLE4     2L

typedef struct tagBITMAPINFO
{
    BITMAPINFOHEADER bmiHeader;
    RGBQUAD          bmiColors[1];
} BITMAPINFO ;
typedef BITMAPINFO*     PBITMAPINFO;
typedef BITMAPINFO FAR* LPBITMAPINFO;

typedef struct tagBITMAPCOREINFO
{
    BITMAPCOREHEADER bmciHeader;
    RGBTRIPLE        bmciColors[1];
} BITMAPCOREINFO ;
typedef BITMAPCOREINFO*      PBITMAPCOREINFO;
typedef BITMAPCOREINFO FAR* LPBITMAPCOREINFO;

typedef struct tagBITMAPFILEHEADER
{
    UINT    bfType;
    DWORD   bfSize __attribute__ ((packed));
    UINT    bfReserved1;
    UINT    bfReserved2;
    DWORD   bfOffBits __attribute__ ((packed));;
} BITMAPFILEHEADER ;
typedef BITMAPFILEHEADER*      PBITMAPFILEHEADER;
typedef BITMAPFILEHEADER FAR* LPBITMAPFILEHEADER;

byte Object_Types[]={0,1,1,1,1,1,1,1,1,1,0,1,1,1,0,1,1,0,1,1,0,1,1,1,1,1,1,1,
                     1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,0,4,0,
                     0,1,1,1,1,6,6,6,6,5,5,5,5,0,2,2,5,5,5,5,4,1,0,0,3,3,6,5,
                     3,6,6,6,4,1,1,1,6,4,6,0};

void main(int argc,char *argv[])
{
 char fname[80];
 byte linebuf[512];
 FILE *file,*tilefile;
 field f;
 int i,j,n;
 BITMAPFILEHEADER bmfh={0x4D42,0x80076,0,0,0x76};
 BITMAPINFOHEADER bmih={0x28,0x0400,0x0400,1,4,0,0,0,0,0,0};
 RGBQUAD palette[16]={{0,0,0,0},
                      {0xFF,0xFF,0xFF,0},
		      {0,0,0xCF,0},
                      {0x30,0x30,0xFF,0},
		      {0,0xFF,0xFF,0},
		      {0,0xCF,0,0},
		      {0xFF,0,0,0},
		      {0xCF,0,0,0},
                      {0x50,0x50,0x50,0},
		      {0xA0,0xA0,0xA0,0},
		      {0,0xFF,0,0},
		      {0,0x30,0x90,0},
                      {0x30,0xFF,0x30,0},
		      {0x80,0xC0,0,0},
		      {0xFF,0xFF,0,0},
		      {0xFF,0xFF,0,0}};
 if (argc!=2)
 {
  fprintf(stderr,"Usage: FLD2BMP <field name>\n");
  exit(1);
 }
 if (!(tilefile=fopen("terrain.dat","r")))
 {
  fprintf(stderr,"Failed to open tile file\n");
  exit(1);
 }
 sprintf(fname,"%s.fld",argv[1]);
 if (!(file=fopen(fname,"r")))
 {
  fprintf(stderr,"Failed to open field file\n");
  exit(1);
 }
 for (i=0;i<FIELDHEIGHT;i++)
  if ((n=fread(f[i],1,FIELDWIDTH,file))!=FIELDWIDTH)
  {
   fprintf(stderr,"Error reading field data (%d/%d)\n",n,i);
   exit(1);
  }
 fclose(file);
 sprintf(fname,"%s.bmp",argv[1]);
 if (!(file=fopen(fname,"w")))
 {
  fprintf(stderr,"Failed to open BMP file\n");
  exit(1);
 }
 fwrite((char *)&bmfh,1,sizeof(bmfh),file);
 fwrite((char *)&bmih,1,sizeof(bmih),file);
 fwrite((char *)&palette,1,sizeof(palette),file);
 for (n=63;n>=0;n--)
 {
  for (j=0;j<16;j++)
  {
   for (i=0;i<64;i++)
   {
    fseek(tilefile,128*f[n][i]+j*8,SEEK_SET);
    fread(&linebuf[i*8],1,8,tilefile);
   }
   fwrite(linebuf,1,512,file);
  }
 }
    
 fclose(file);
}
