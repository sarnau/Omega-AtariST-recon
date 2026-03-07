/*******************************************

  anatnk - incremental disassembler/
  TNK analyzer - I used it for working out
  the binary language

*******************************************/

#include<fcntl.h>
#include<sys/stat.h>
#include<stdio.h>

#ifndef MSDOS
#define O_BINARY 0
#define O_TEXT 0
void setmode (FILE *a,int b) {};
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

#define BUFSIZE 128

char whitespace(char c)
{
 if ((c==' ')||(c=='\n')||(c=='\t'))
  return 1;
 else
  return 0;
}

void main(int argc,char *argv[])
{
 int tnkin;
 FILE *dsnin;
 FILE *outfile;
 char txtbuf1[BUFSIZE];
 char txtbuf2[BUFSIZE];
 unsigned char codebuf[16384];
 char doit;
 int i,j,len,ilen;
 if (argc!=2)
 {
  fprintf(stderr,"Tank name missing\n");
  exit(1);
 }
 sprintf(txtbuf1,"%s.tnk",argv[1]);
 if ((tnkin=open(txtbuf1,O_RDONLY|O_BINARY))==-1)
 {
  fprintf(stderr,"Failed to open .TNK file\n");
  exit(1);
 }
 sprintf(txtbuf1,"%s.dsn",argv[1]);
 if (!(dsnin=fopen(txtbuf1,"r")))
 {
  fprintf(stderr,"Failed to open .DSN file\n");
  close(tnkin);
  exit(1);
 }
 sprintf(txtbuf1,"%s.log",argv[1]);
 if (!(outfile=fopen(txtbuf1,"w")))
 {
  fprintf(stderr,"Failed to open log file\n");
  close(tnkin);
  fclose(dsnin);
  exit(1);
 }
 setmode(dsnin,O_BINARY);
 for (i=0;i<32;i++)
  fgetc(dsnin);
 setmode(dsnin,O_TEXT);
 read(tnkin,codebuf,0x80);
 len=filelength(tnkin)-0x80;
 printf("Length of code: %d/%04X\n",len,len);
 read(tnkin,codebuf,len);
 fgets(txtbuf1,BUFSIZE,dsnin);
 i=0;
 while (!feof(dsnin))
 {
  if (txtbuf1[strlen(txtbuf1)-1]=='\n')
   txtbuf1[strlen(txtbuf1)-1]='\0';
  if (txtbuf1[0]=='*')
  {
   printf("Comment: %s\n",txtbuf1);
   doit=0;
  }
  else if (strlen(txtbuf1)==0)
   doit=0;
  else if (!whitespace(txtbuf1[0]))
  {
   printf("Label: %s\n",txtbuf1);
   fprintf(outfile,"Label: %s = %04X\n",txtbuf1,i);
   doit=0;
  }
  else
  {
   doit=0;
   for (j=0;j<strlen(txtbuf1);j++)
    if (!whitespace(txtbuf1[j]))
     doit=1;
  }
  if (doit)
  {
   printf("%s\n",txtbuf1);
   printf("%04X:",i);
   for (j=i;(j<i+8)&&(j<len);j++)
    printf(" %02X",codebuf[j]);
   printf("\nEstimated length of instruction? ");
   ilen=0;
   while(!ilen)
   {
    gets(txtbuf2);
    ilen=atoi(txtbuf2);
    if (ilen>10)
     ilen=0;
   }
   fprintf(outfile,"%04X:",i);
   for (j=i;j<i+ilen;j++)
    fprintf(outfile," %02X",codebuf[j]);
   i+=ilen;
   for (j=ilen;j<5;j++)
    fprintf(outfile,"   ");
   fprintf(outfile,"%s\n",txtbuf1);
  }
  fgets(txtbuf1,BUFSIZE,dsnin);
 }
 fclose(dsnin);
 fclose(outfile);
 close(tnkin);
}
  
 
