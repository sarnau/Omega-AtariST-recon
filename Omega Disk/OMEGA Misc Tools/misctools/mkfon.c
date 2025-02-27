/*****************************************

  mkfon - create a font file (Omega.fon)

*****************************************/

#include<fcntl.h>
#include<sys/stat.h>
#include<stdio.h>

#ifndef MSDOS
#define O_BINARY 0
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

#endif

void main(int argc,char *argv[])
{
 int charfile,infile,outfile,charnum,i;
 unsigned char first,last;
 unsigned int offs[256];
 unsigned char fname[80],charlist[256],buf[13];
 if (argc!=2)
 {
  fprintf(stderr,"Usage: %s <font name>\n",argv[0]);
  exit(1);
 }
 sprintf(fname,"%s.fnt",argv[1]);
 if ((charfile=open("ofon.txt",O_RDONLY|O_BINARY))==-1)
 {
  fprintf(stderr,"Failed to open character list OFON.TXT\n");
  exit(1);
 }
 charnum=filelength(charfile);
 read(charfile,charlist,charnum);
 close(charfile);

 fprintf(stderr,"%s\n",charlist);
 if ((outfile=open("omega.fon",O_WRONLY|O_BINARY|O_CREAT,S_IREAD|S_IWRITE))==-1)
 {
  fprintf(stderr,"Failed to open output file\n");
  exit(1);
 }

 if ((infile=open(fname,O_RDONLY|O_BINARY))==-1)
 {
  fprintf(stderr,"Failed to open input file\n");
  close(outfile);
  exit(1);
 }
 lseek(infile,(long)0x5F,SEEK_SET);
 read(infile,&first,1);
 read(infile,&last,1);
 fprintf(stderr,"First:%d, Last:%d\n",first,last);
 lseek(infile,(long)0x76,SEEK_SET);
 for (i=first;i<last;i++)
 {
  read(infile,&(offs[i-first]),2);
  read(infile,&(offs[i-first]),2);
 }
 buf[10]=0;
 buf[11]=0;
 buf[12]=0;
 for(i=0;i<charnum;i++)
 {
  printf("%c,%d,%04X/%04X\n",charlist[i],charlist[i],((charlist[i]-32)*10)+0x3FB,offs[charlist[i]-32]+1);
  lseek(infile,(long)(offs[charlist[i]-32]+1),SEEK_SET);
  read(infile,buf,10);
  write(outfile,buf+1,3);
  write(outfile,buf+3,3);
  write(outfile,buf+5,2);
  write(outfile,buf+6,4);
 }
 close(infile);
 close(outfile);
}

   
 
 
