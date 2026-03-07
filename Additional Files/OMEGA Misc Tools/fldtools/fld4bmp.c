/*************************************************

  fld4bmp - create a full size bitmap map from a
  .FLD file, along with a strip on the right side
  with the text of a text file (a tank AI source
  listing, perhaps) in the standard Omega font.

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

char fontspec[]=" !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~û±ABCDEFGHIJKLMNOPQRSTU----------";
#define FONTSIZE 12
#define FONTFILE "omega.fon"
#define PICWIDTH 1280
#define PICHEIGHT 1024
#define TEXTLINES (PICHEIGHT/FONTSIZE)
#define TEXTLINEWIDTH ((PICWIDTH-1024)/8)

void main(int argc,char *argv[])
{
 char fname[80];
 byte linebuf[PICWIDTH/2];
 FILE *file,*tilefile,*textfile,*fontfile;
 unsigned char fontbuf[sizeof(fontspec)*FONTSIZE], c;
 char textbuf[TEXTLINES][TEXTLINEWIDTH];
 char inbuf[1024];
 field f;
 int i,j,k,l,n,textline,textpix;
 BITMAPFILEHEADER bmfh={0x4D42,0xA0076,0,0,0x76};
 BITMAPINFOHEADER bmih={0x28,PICWIDTH,PICHEIGHT,1,4,0,0,0,0,0,0};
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
 if (argc!=3)
 {
  fprintf(stderr,"Usage: FLD2BMP <field name> <text file>\n");
  exit(1);
 }
 if (!(tilefile=fopen("terrain.dat","r")))
 {
  fprintf(stderr,"Failed to open tile file\n");
  exit(1);
 }
 if (!(fontfile=fopen(FONTFILE,"r")))
 {
  fprintf(stderr,"Failed to open font file\n");
  fclose(tilefile);
  exit(1);
 }
 if (!(textfile=fopen(argv[2],"r")))
 {
  fprintf(stderr,"Failed to open text file\n");
  fclose(tilefile);
  fclose(fontfile);
  exit(1);
 }
 for (i=0;i<TEXTLINES;i++)
   {
     if(fgets(inbuf,1024,textfile))
       if (inbuf[0]=='\t')
	 {
	   strcpy(textbuf[i],"        ");
	   strncpy(&(textbuf[i][8]),&(inbuf[1]),TEXTLINEWIDTH-7);
	 }
       else
	 strncpy(textbuf[i],inbuf,TEXTLINEWIDTH);
     else
       textbuf[i][0]='\0';
     for (j=strlen(textbuf[i]);j<TEXTLINEWIDTH;j++)
       textbuf[i][j]=' ';
   }
 fclose(textfile);
 sprintf(fname,"%s.fld",argv[1]);
 if (!(file=fopen(fname,"r")))
 {
  fprintf(stderr,"Failed to open field file\n");
  fclose(tilefile);
  fclose(fontfile);
  exit(1);
 }
 fread(fontbuf,1,sizeof(fontbuf),fontfile);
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
   for (i=512;i<640;i++)
     linebuf[i]=0x11;
   for (i=0;i<64;i++)
   {
    fseek(tilefile,128*f[n][i]+j*8,SEEK_SET);
    fread(&linebuf[i*8],1,8,tilefile);
   }
   textline=((n*16+15-j)/FONTSIZE);
   textpix=((n*16+15-j)%FONTSIZE);
   for (i=0;i<TEXTLINEWIDTH;i++)
     {
       c=textbuf[textline][i];
       l=0;
       while (l<sizeof(fontspec) & c!=fontspec[l])
	 l++;
       if (l < sizeof(fontspec))
	 {
	   for (k=0;k<4;k++)
	     linebuf[512+i*4+k]=((fontbuf[FONTSIZE*l+textpix]&(1<<((3-k)*2+1)))?0:0x10) | 
	                         ((fontbuf[FONTSIZE*l+textpix]&(1<<((3-k)*2)))?0:0x01);
	 }
     }
   fwrite(linebuf,1,PICWIDTH/2,file);
  }
 }
    
 fclose(file);
}
