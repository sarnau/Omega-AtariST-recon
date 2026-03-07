/******************************************

 Remove 80 (hex) bytes from beginning of
 file...

******************************************/

#include<fcntl.h>
#include<sys/stat.h>
#include<stdio.h>

#ifndef MSDOS
#define O_BINARY 0
void setmode (int a,int b) {};
#endif

void main()
{
 int i;
 setmode(fileno(stdin),O_BINARY);
 setmode(fileno(stdout),O_BINARY);
 for (i=0;i<0x80;i++)
  getchar();
 while(!feof(stdin))
  putchar(getchar());
}

  
