/*************************************************

   varenum - small tool to enumerate the system
   variables along with their unique numbers

*************************************************/

#include<stdio.h>
void main()
{
 unsigned  char i;
 char txtbuf[80];
 FILE *vf;
 if (!(vf=(FILE *)fopen("omega.v","r")))
  exit(1);
 i=0xB1;
 fgets(txtbuf,80,vf);
 while(!feof(vf))
 {
  txtbuf[strlen(txtbuf)-1]='\0';
  printf("#define %s 0x%02X\n",txtbuf,i++);
  fgets(txtbuf,80,vf);
 }
 fclose(vf);
}

  
