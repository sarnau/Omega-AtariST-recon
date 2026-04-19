/*******************************************

     readsym - read a .SYM file and list the
     variables and the labels (with offsets)

*******************************************/

#include <fcntl.h>
#include <stdio.h>
#ifdef MSDOS
#include<dos.h>
#endif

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

unsigned short swap16(unsigned short n)
{
 unsigned short ret;
 char *b=(char *)&n,*b2=(char *)&ret;
 b2[0]=b[1];
 b2[1]=b[0];
 return ret;
}

void main(int argc,char *argv[])
{
 char txtbuf[80];
 int infil;
 unsigned short offs[256];
 int i;
 unsigned char vars,labels;
 if (argc!=2)
 {
  fprintf(stderr,"Usage: %s <tank>\n",argv[0]);
  exit(1);
 }
 sprintf(txtbuf,"%s.sym",argv[1]);
 if ((infil=open(txtbuf,O_RDONLY|O_BINARY))==-1)
 {
  fprintf(stderr,"Failed to open input file %s\n",txtbuf);
  exit(1);
 }
 read(infil,&vars,sizeof(vars));
 read(infil,&labels,sizeof(labels));
 printf("Vars: %d, Labels: %d\n",vars,labels);
 for (i=0;i<=labels;i++)
 {
  read(infil,&offs[i],sizeof(unsigned short));
  offs[i]=swap16(offs[i]);
 }
 for (i=0;i<vars;i++)
 {
  read(infil,txtbuf,14);
  printf("Var %d: '%s'\n",i,txtbuf);
 }
 for (i=0;i<labels;i++)
 {
  read(infil,txtbuf,14);
  printf("Label %d: '%s'=%04X\n",i,txtbuf,offs[i]);
 }
 printf("End at %04X\n",offs[labels]);
 close(infil);
}
