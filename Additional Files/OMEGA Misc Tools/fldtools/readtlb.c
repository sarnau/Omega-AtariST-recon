/**************************************************

   readtlb - read a .TLB file and save its contents
   as BMP files

**************************************************/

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

void swap32(ULONG *v)
{
 char t;
 char *p=(char *)v;
 t=p[0];
 p[0]=p[3];
 p[3]=t;
 t=p[1];
 p[1]=p[2];
 p[2]=t;
}

void swap16(UWORD *v)
{
 char t;
 char *p=(char *)v;
 t=p[0];
 p[0]=p[1];
 p[1]=t;
}

void main(int argc,char *argv[])
{
 char fname[80];
 char tfname[5];
 FILE *file,*outfile;
 byte bnum;
 word bval;
 byte rdbuf[32767],bmpbuf[16384];
 int i,n,off,j,k;
 word width,height,bmwidth;
 ULONG bmcnt,fsize;
 ULONG *tptr;
 UWORD *lens,lv1,lv2,lv3,lv4;
 BITMAPFILEHEADER bmfh={0x4D42,0x8076,0,0,0x76};
 BITMAPINFOHEADER bmih={0x28,0x0100,0x0100,1,4,0,0,0,0,0,0};
 RGBQUAD palette[16]={{0,0,0,0},
                      {0,0xFF,0,0},
		      {0,0xFF,0,0},
                      {0,0,0xFF,0},
		      {0,0xA0,0,0},
		      {0,0xFF,0,0},
		      {0,0xFF,0xFF,0},
		      {0xFF,0xFF,0xFF,0},
                      {0,0,0,0},{0,0,0xFF,0},{0,0xFF,0,0},{0,0x40,0x80,0},
                      {0,0x60,0,0},{0xFF,0,0xFF,0},{0xFF,0xFF,0,0},
		      {0xFF,0xFF,0xFF,0}};
 if (argc!=2)
 {
  fprintf(stderr,"Usage: READTLB <file name>\n");
  exit(1);
 }
 sprintf(fname,"%s.tlb",argv[1]);
#ifdef MSDOS
 if (!(file=fopen(fname,"rb")))
#else
 if (!(file=fopen(fname,"r")))
#endif
 {
  fprintf(stderr,"Failed to open .TLB file\n");
  exit(1);
 }
 if (fread(rdbuf,1,4,file)!=4)
 {
  fprintf(stderr,"Short file\n");
  exit(1);
 }
 if (strncmp(rdbuf,"TLBR",4))
 {
  fprintf(stderr,"Not a TLBR file\n");
  exit(1);
 }
 if (fread(rdbuf,1,4,file)!=4)
 {
  fprintf(stderr,"Short file\n");
  exit(1);
 }
 tptr=(ULONG *)rdbuf;
 fprintf(stderr,"Length of file: %ld\n",*tptr);
 fsize=*tptr;
 if (fread(rdbuf,1,4,file)!=4)
 {
  fprintf(stderr,"Short file\n");
  exit(1);
 }
 tptr=(ULONG *)rdbuf;
 fprintf(stderr,"Number of bitmaps in file: %ld\n",*tptr);
 bmcnt=*tptr;
 lens=(UWORD *)malloc(bmcnt*sizeof(UWORD));
 for (i=0;i<bmcnt;i++)
 {
  fread(rdbuf,4,1,file);
  lens[i]=rdbuf[2]+(rdbuf[3]<<8);
 }
 off=fsize-lens[bmcnt-1];
 for (i=bmcnt-1;i>0;i--)
  lens[i]-=lens[i-1];
 fseek(file,off,SEEK_SET);
 strncpy(tfname,argv[1],4);
 tfname[4]='\0';
 for (i=0;i<bmcnt;i++)
 {
  fread(rdbuf,1,lens[i],file);
  width=rdbuf[0]+(rdbuf[1]<<8);
  height=rdbuf[2]+(rdbuf[3]<<8);
  bmwidth=(((width/2)&0xFFFC)+(((width/2)&3)?4:0))*2;
  bmfh.bfSize=sizeof(bmfh)+sizeof(bmih)+sizeof(palette)+bmwidth*height/2;
  bmih.biWidth=width;
  bmih.biHeight=height;
  sprintf(fname,"%s%02X.bmp",tfname,i);
  if ((width*height/2<16384)&&(width*height!=0))
  {
   if (!(outfile=fopen(fname,"wd")))
    fprintf(stderr,"Failed to open BMP file\n");
   else
   {
    for (j=0;j<height;j++)
    {
     lv1=(rdbuf[8+j*2]<<8)+rdbuf[9+j*2];
     lv2=(rdbuf[8+height*2+j*2]<<8)+rdbuf[9+height*2+j*2];
     lv3=(rdbuf[8+height*4+j*2]<<8)+rdbuf[9+height*4+j*2];
     lv4=(rdbuf[8+height*6+j*2]<<8)+rdbuf[9+height*6+j*2];
     for (k=0;k<width;k++)
     {
      bnum=width-k-1;
      bval=1<<bnum;
      if ((j*width+k)&1)
       bmpbuf[((height-j-1)*bmwidth+k)/2]|=((lv1&bval)>>(bnum-0))|
	                                   ((lv2&bval)>>(bnum-1))|
                                           ((lv3&bval)>>(bnum-2))|
			                   ((lv4&bval)>>(bnum-3));
      else		
       bmpbuf[((height-j-1)*bmwidth+k)/2]=(((lv1&bval)>>(bnum-0))|
	                                   ((lv2&bval)>>(bnum-1))|
                                           ((lv3&bval)>>(bnum-2))|
					   ((lv4&bval)>>(bnum-3)))<<4;
     }
    }
    fwrite((char *)&bmfh,1,sizeof(bmfh),outfile);
    fwrite((char *)&bmih,1,sizeof(bmih),outfile);
    fwrite((char *)&palette,1,sizeof(palette),outfile);
     fwrite((char *)bmpbuf,1,bmwidth*height/2,outfile);
    fclose(outfile);
   }
  }
   
  fprintf(stderr,"BM %d: len %d, size: %d/%dX%d\n",i,lens[i],width,bmwidth,height);
 }
 free(lens);
 fclose(file);
}
