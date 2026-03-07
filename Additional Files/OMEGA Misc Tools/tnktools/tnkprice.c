/****************************************************

      tnkprice - calculate price of a tank from
      its .TNK file

****************************************************/

#include<fcntl.h>
#include<stdio.h>
#include<math.h>

typedef char boolean;
#define TRUE 1
#define FALSE 0

#ifndef O_BINARY
#define O_BINARY 0
#endif

char *spc(int len)
{
 static char s[256];
 int i;
 for (i=0;i<len;s[i++]=' ');
 s[i]='\0';
 return s;
}

void main(int argc,char *argv[])
 {
  int infile,i;
  unsigned int price=0;
  boolean failed=FALSE;
  char txtbuf[128];
  int Hull_Cost[]={0,200,350,500,650,750,825,975,1100,1500,2000};
  int Fuel_Cost[]={0,20,60,100,140,180,250,300};
  int Drive_Cost[]={0,150,275,400,525,700,900,1200,1500,2000,2500};
  int Weapon_Cost[]={0,175,250,475,675,750,900,1300,1800};
  int Scanner_Cost[]={0,100,150,225,300,375,500,650,750,850,1000};
  int Item_Cost[]={250,325,375,450,500,750,800,1450,1975};
  if (argc!=2)
  {
   fprintf(stderr,"Usage: TNKPRICE <tank>\n");
   exit(1);
  }

  sprintf(txtbuf,"%s.tnk",argv[1]);
  if ((infile=open(txtbuf,O_RDONLY|O_BINARY))==-1)
  {
   fprintf(stderr,"Failed to open input file\n");
   exit(1);
  }

  i=read(infile,txtbuf,0x80);

  if (txtbuf[2]<sizeof(Hull_Cost)/sizeof(int))
   price+=Hull_Cost[txtbuf[2]];
  else
   failed=TRUE;
  
  if (txtbuf[3]<sizeof(Fuel_Cost)/sizeof(int))
   price+=Fuel_Cost[txtbuf[3]];
  else
   failed=TRUE;

  if (txtbuf[4]<sizeof(Drive_Cost)/sizeof(int))
   price+=Drive_Cost[txtbuf[4]];
  else
   failed=TRUE;
  
  if (txtbuf[5]<sizeof(Weapon_Cost)/sizeof(int))
   price+=Weapon_Cost[txtbuf[5]];
  else
   failed=TRUE;

  if (txtbuf[6]<sizeof(Scanner_Cost)/sizeof(int))
   price+=Scanner_Cost[txtbuf[6]];
  else
   failed=TRUE;

  for (i=7;i<7+sizeof(Item_Cost)/sizeof(int);i++)
   if (txtbuf[i])
    price+=Item_Cost[i-7];

 sprintf(txtbuf,"%s        ",argv[1]);
/* txtbuf[10]='\0';*/
 if (failed)
  printf("%s FAILED\n",txtbuf);
 else
  printf("%s%s%d\n",txtbuf,spc(6-(int)(log(price)/log(10))),price);
 close(infile);

}
