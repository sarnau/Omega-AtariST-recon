/***********************************************

    rdtxt - read a .BTX file and print the
    messages contained therein, or create a
    new one, reading texts from stdin

***********************************************/


#include<fcntl.h>
#include<stdio.h>
#include<sys/stat.h>
#include<string.h>

typedef unsigned long ULONG;
typedef char boolean;
typedef char *string;
#define TRUE 1
#define FALSE 0

#ifndef MSDOS
#define O_BINARY 0
#endif

ULONG getULONG(int file)
{
 char buf[4];
 ULONG val;
 int i;
 char *buf2=(char *)&val;
 if (read(file,buf,4)<4)
  return 0;
 for (i=0;i<4;i++)
  buf2[i]=buf[3-i];
 return val;
}

void putULONG(int file,ULONG val)
{
 char buf[4];
 int i;
 char *buf2=(char *)&val;
 for (i=0;i<4;i++)
  buf[i]=buf2[3-i];
 write(file,buf,4);
}

boolean getsig(int file)
{
 char buf[5];
 if (read(file,buf,4)<4)
  return FALSE;
 buf[4]=0;
 if (strcmp(buf,"TEXT"))
  return FALSE;
 return TRUE;
}

void putsig(int file)
{
 write(file,"TEXT",4);
}

void main(int argc,char *argv[])
{
 int file,i;
 string *strarray; 
 ULONG lens[4096];
 ULONG strcnt;
 ULONG filelen;
 ULONG addr,addr2;
 char linbuf[80];
 char txtbuf[256];
 int ap=1;
 boolean cflag=FALSE;
 if (argc==3)
  if (!strcmp(argv[1],"-c"))
  {
   cflag=TRUE;
   ap=2;
  }
 if ((argc!=2)&&(!cflag))
 {
  fprintf(stderr,"Usage: %s [-c] <file>\n",argv[0]);
  exit(1);
 }
 if (cflag)
 {
  if ((file=open(argv[ap],O_RDWR|O_TRUNC|O_BINARY|O_CREAT,S_IREAD))==-1)
  {
   fprintf(stderr,"Error creating file\n");
   exit(1);
  }
  putsig(file);
  printf("Enter # of strings: ");
  fgets(linbuf,80,stdin);
  strcnt=atol(linbuf);
  if (!(strarray=(string *)malloc(strcnt*sizeof(string))))
  {
   close(file);
   fprintf(stderr,"Error allocating memory\n");
   exit(1);
  }
  filelen=4+sizeof(ULONG)*(2+strcnt);
  addr=filelen;
  for (i=0;i<strcnt;i++)
  {
   printf("Enter string #%d.\n",i);
   fgets(txtbuf,256,stdin);
   if (txtbuf[strlen(txtbuf)-1]=='\n')
    txtbuf[strlen(txtbuf)-1]='\0';
   strarray[i]=(string)malloc(strlen(txtbuf)+1);
   strcpy(strarray[i],txtbuf);
   filelen+=strlen(txtbuf);
  }
  putULONG(file,filelen);
  putULONG(file,strcnt);
  for (i=0;i<strcnt;i++)
  {
   putULONG(file,addr);
   addr+=strlen(strarray[i]);
  }
  for (i=0;i<strcnt;i++)
  {
   write(file,strarray[i],strlen(strarray[i]));
   free(strarray[i]);
  }
  free(strarray);
  close(file);
 }
 else
 {
  if ((file=open(argv[ap],O_RDONLY|O_BINARY))==-1)
  {
   fprintf(stderr,"Error opening file\n");
   exit(1);
  }
  if (!getsig(file))
  {
   fprintf(stderr,"Signature check failed\n");
   exit(1);
  }
  filelen=getULONG(file);
  strcnt=getULONG(file);
  printf("%ld\n",strcnt);
/*  printf("%ld\n",filelen);*/
  addr=getULONG(file);
  for (i=0;i<strcnt-1;i++)
  {
   addr2=getULONG(file);
   lens[i]=addr2-addr;
   addr=addr2;
  }
  lens[strcnt-1]=filelen-addr;
  for (i=0;i<strcnt;i++)
  {
   read(file,txtbuf,lens[i]);
   txtbuf[lens[i]]='\0';
printf("%s\n",txtbuf);
  }
  close(file);
 }
}
   
    
    
   
  
   
    
  
  
  
 

 
