/*************************************************

  banfld - make a field file with a banner text

*************************************************/

#include <fcntl.h>
#include<sys/stat.h>
#include<stdio.h>
#include<string.h>

#ifndef MSDOS
#define O_BINARY 0
#endif

#define grass 0x35
#define building 0x53
#define brick 0x52

#define FONTSIZE 8

struct fon
{
 char ch;
 unsigned char map[FONTSIZE];
} chargen[128];

typedef unsigned char fldarray[64][64];

void drawchar(fldarray *fld,int x,int y,char c)
{
 int i=0;
 int x1,y1;

 while((i<128)&&(chargen[i].ch!=c))
  i++;
 if (i==128)
  return;

 for (y1=0;y1<FONTSIZE;y1++)
  for (x1=0;x1<8;x1++)
   if ((chargen[i].map[y1])&(1<<(7-x1)))
    (*fld)[y+y1][x+x1]=building;
}

void main(int argc,char *argv[])
{
 char fname[80];
 long dummy;
 fldarray fld;
 int i,of,len,x,y;
 int v;
 int ifil1,ifil2;
 char v2;
 if (argc!=3)
 {
  fprintf(stderr,"Usage: %s <field> <txt>\n",argv[0]);
  exit(1);
 }
 sprintf(fname,"%s.fld",argv[1]);
 if ((of=open(fname,O_WRONLY|O_BINARY|O_CREAT,S_IREAD|S_IWRITE))==-1)
 {
  fprintf(stderr,"Failed to create file %s\n",fname);
  exit(1);
 }
 
 if ((ifil1=open("ofon.txt",O_RDONLY))==-1)
 {
  fprintf(stderr,"Cold not open charfile\n");
  exit(1);
 }
 
 if ((ifil2=open("omega.fon",O_RDONLY|O_BINARY))==-1)
 {
  fprintf(stderr,"Cold not open font file\n");
  exit(1);
 }
 
 for (i=0;i<128;i++)
 {
  read(ifil1,&(chargen[i].ch),1);
  read(ifil2,&(chargen[i].map[0]),2);
  read(ifil2,&dummy,1);
  read(ifil2,&(chargen[i].map[2]),2);
  read(ifil2,&dummy,1);
  read(ifil2,&(chargen[i].map[4]),1);
  read(ifil2,&dummy,1);
  read(ifil2,&(chargen[i].map[5]),3);
  read(ifil2,&dummy,1);
 }

 close(ifil1);
 close(ifil2);
 
 len=strlen(argv[2]);

 for (x=0;x<64;x++)
  for (y=0;y<64;y++)
   fld[y][x]=grass;
  
 x=1;
 y=1;
 i=0;
 while(i<len)
 {
  drawchar(&fld,x,y,argv[2][i++]);
  x+=8;
  if (x>56)
  {
   x=1;
   y+=FONTSIZE;
   if (y>64-FONTSIZE)
    i=90;
  }
 }
 for (y=0;y<64;y++)
  write(of,fld[y],64);
 close(of);
}
