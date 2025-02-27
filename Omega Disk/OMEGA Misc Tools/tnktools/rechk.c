/*****************************************

  rechk - recalculate checksum in a tank
  file after changing something

*****************************************/


#include<fcntl.h>
#ifdef MSDOS
#include<dos.h>
#endif
#include<stdio.h>
#define chkoff 0x12

#ifndef MSDOS
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

unsigned long filelength(int file)
{
  struct stat sbuf;
  if (fstat(file,&sbuf)==-1)
    {
      perror("tank file");
      exit(1);
    }
  else
    return sbuf.st_size;
}

#define O_BINARY 0
#endif

void main(int argc,char *argv[])
{
 int tnkfile;
 int i,len;
 unsigned char sum;
 unsigned char tmpc;
 if (argc!=2)
 {
  fprintf(stderr,"Usage: %s <tank>\n",argv[0]);
  exit(1);
 }
 if ((tnkfile=open(argv[1],O_RDWR|O_BINARY))==-1)
 {
  fprintf(stderr,"Error opening tank file\n");
  exit(1);
 }
 sum=0;
 lseek(tnkfile,0L,SEEK_SET);
 len=filelength(tnkfile);
 for (i=0;i<len;i++)
 {
  read(tnkfile,&tmpc,1);
  if (i!=chkoff)
   sum=sum+tmpc;
 }
 sum=0x100-sum;
 lseek(tnkfile,(long)chkoff,SEEK_SET);
 write(tnkfile,&sum,1);
 close(tnkfile);
}
 
