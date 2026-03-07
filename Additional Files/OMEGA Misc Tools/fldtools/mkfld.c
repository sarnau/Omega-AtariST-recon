/***************************************************

  mkfld - create a .FLD file

***************************************************/

#include <fcntl.h>
#include<sys/stat.h>
#include<stdio.h>

#ifndef MSDOS
#define O_BINARY 0
#endif

void main(int argc,char *argv[])
{
 char fname[80];
 int i,of;
 int v;
 char v2;
 if (argc!=3)
 {
  fprintf(stderr,"Usage: %s <field> <pat>\n",argv[0]);
  exit(1);
 }
 sprintf(fname,"%s.fld",argv[1]);
 if ((of=open(fname,O_WRONLY|O_BINARY|O_CREAT,S_IREAD|S_IWRITE))==-1)
 {
  fprintf(stderr,"Failed to create field file %s\n",fname);
  exit(1);
 }
 sscanf(argv[2],"%02X",&v);
 v2=v;
 srand(57);
 for (i=0;i<4096;i++)
 {
  v2=rand()%83;
  write(of,&v2,1);
 }
 close(of);
}
