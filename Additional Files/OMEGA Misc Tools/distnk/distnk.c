/*************************************************

    distnk - disassemble a TNK file into a .SRC
    file

*************************************************/

#include<fcntl.h>
#include<stdio.h>

#define GRAMFILE "/usr/local/etc/omega.p"
#define VARFILE "/usr/local/etc/omega.v"

#ifndef MSDOS
#define O_BINARY 0
#endif

/*
?       :       cond
%       :       key (0x81+ascii)
!       :       labnum eller 0x8000|labnum => GOSUB labnum
#       :       num eller 0x80|num => VAR<num>
*/

int debugflag;

/*#define DEBUG 1*/
#define SYSVARSTART 49
#define SYSVAREND 106
#define FIRSTPASS(p) ((p)==1)

int SECONDPASS(int pass)
{
 if (debugflag)
  return (((pass==2)||(pass==1))?1:0);
 else
  return ((pass==2)?1:0);
}
/*
#ifdef DEBUG
#define SECONDPASS(p) (((p)==2)||((p)==1))
#else
#define SECONDPASS(p) ((p)==2)
#endif
*/

typedef struct
{
 int type;
 int cyc;
 int parmfact; /* 0 => no param factor, 1 => n * # */
 int equipfact; /* 0 => no equip factor, 1 => n * tankclass,
                   2 => n * drivesystem, 3 => n * weapontype */
 char *pat;
} parseitem;

void releasept(parseitem (*p)[],int num)
{
 int i;
 for (i=0;i<num;i++)
  if ((*p)[i].pat)
   free((*p)[i].pat);
 }

 char printable(char c)
 {
  if ((c>=' ')&&(c<127))
   return 1;
  else
   return 0;
 }

unsigned short swap16(unsigned short n)
{
 unsigned short ret;
 char *b=(char *)&n,*b2=(char *)&ret;
 b2[0]=b[1];
 b2[1]=b[0];
 return ret;
}

typedef char *string;

 void main(int argc,char *argv[])
 {
  int infile;
  FILE *outfile;
  FILE *grmfile;
  char change;
  char txtbuf[128];
  unsigned char vars,labels,maxvar;
  char varnames[32][15];
  struct 
  {
   unsigned long addr;
   char name[15];
  } labnames[128];
  int pass;
  int i,iflen,j,k,l,found;
  int pnum,pargs,ptime,pfact,efact;
  unsigned char instr;
  unsigned char data[10];
  char *ptxt,*p1,*p2;
  parseitem parsetab[256];
  unsigned short ui;
  unsigned char *ifbuf;
  unsigned short lar[256];
  char tname[20];
  int lind;
  int firecycles,movecycles;
  string conds[]={"=","<>","<",">",">=","<="};
  string tankclass[]={"<none>","Cougar X","Sherman M7","Olympia V",
        "Bradley M4","Mercury","Centaur","Challenger","M5 Turtle",
        "Britannia","Bentley"};

  string fuelcells[]={"<none>","100 units","200 units","300 units",
        "400 units","500 units","600 units","700 units"};

  string drivesystem[]={"<none>","Light","Standard","Heavy","Turbo",
        "Dual-Turbo","Gyro","Flux","Fission","Fusion","Ion"};

  string weapontype[]={"<none>","Piercing","Explosive","High Explosive Anti-Tank",
        "Laser","Turbo Laser","Gauss Gun","Plasma Gun","Nuke"};

  string scanner[]={"<none>","20 Hm - 30 deg","20 Hm - 45 deg","20 Hm - 60 deg",
                                  "35 Hm - 30 deg","35 Hm - 45 deg","35 Hm - 60 deg",
                                  "50 Hm - 30 deg","50 Hm - 45 deg","50 Hm - 60 deg",
                                  "50 Hm - 90 deg"};

  string specialitems[]={"Energy Miser","Comm-link","Repair Kit","Scanner Lock","Listener",
                     "Jammer","Launcher","Shield","Accelerator"};

  string sysvar[SYSVAREND-SYSVARSTART+1];
  debugflag=0;
  if ((argc!=2)&&(argc!=3))
  {
   fprintf(stderr,"Usage: DISTNK [-d] <tank>\n");
   exit(1);
  }
  if (argc==3)
  {
   if (strcmp(argv[1],"-d"))
   {
    fprintf(stderr,"Usage: DISTNK [-d] <tank>\n");
    exit(1);
   }
   else
   {
    fprintf(stderr,"Debug on\n");
    debugflag=1;
    strcpy(tname,argv[2]);
   }
  }
  else
   strcpy(tname,argv[1]);
  if (!(grmfile=fopen(VARFILE,"r")))
  {
   fprintf(stderr,"Failed to open variable file %s\n",VARFILE);
   exit(1);
  }
  fgets(txtbuf,128,grmfile);
  i=0;
  while((!feof(grmfile))&&(i<SYSVAREND-SYSVARSTART+1))
  {
   if (txtbuf[strlen(txtbuf)-1]=='\n')
    txtbuf[strlen(txtbuf)-1]='\0';
   sysvar[i]=(char *)malloc(strlen(txtbuf)+1);
   strcpy(sysvar[i],txtbuf);
   i++;
   fgets(txtbuf,128,grmfile);
  }
  fclose(grmfile);
  if (!(grmfile=fopen(GRAMFILE,"r")))
  {
   fprintf(stderr,"Failed to open grammar file %s\n",GRAMFILE);
   exit(1);
  }
  fgets(txtbuf,128,grmfile);
  i=0;
  while (i<256)
  {
   if (!feof(grmfile))
   {
    p1=(char *)strchr(txtbuf,'\t');
    if (!p1)
    {
     fprintf(stderr,"Error reading grammar file\n");
     releasept(&parsetab,i-1);
     fclose(grmfile);
     exit(1);
    }
    *(p1++)='\0';
    sscanf(txtbuf,"%02X",&pnum);
    p2=(char *)strchr(p1,'\t');
    if (!p2)
    {
     fprintf(stderr,"Error reading grammar file\n");
     releasept(&parsetab,i-1);
     fclose(grmfile);
     exit(1);
    }
    *(p2++)='\0';
    ptime=atoi(p1);

    p1=(char *)strchr(p2,'\t');
    if (!p1)
    {
     fprintf(stderr,"Error reading grammar file\n");
     releasept(&parsetab,i-1);
     fclose(grmfile);
     exit(1);
    }
    *(p1++)='\0';
    pfact=atoi(p2);

    p2=(char *)strchr(p1,'\t');
    if (!p2)
    {
     fprintf(stderr,"Error reading grammar file\n");
     releasept(&parsetab,i-1);
     fclose(grmfile);
     exit(1);
    }
    *(p2++)='\0';
    efact=atoi(p1);

    ptxt=(char *)strchr(p2,'\t');
    if (!ptxt)
    {
     fprintf(stderr,"Error reading grammar file\n");
     releasept(&parsetab,i-1);
     fclose(grmfile);
     exit(1);
    }
    *(ptxt++)='\0';
    pargs=atoi(p2);
    if (ptxt[strlen(ptxt)-1]=='\n')
     ptxt[strlen(ptxt)-1]='\0';

    /*   if (pnum==0)
    {
     fprintf(stderr,"Error reading grammar file\n");
     releasept(&parsetab,i-1);
     fclose(grmfile);
     exit(1);
    }*/

    while(i<pnum)
    {
     parsetab[i].pat=NULL;
     parsetab[i].cyc=0;
     parsetab[i].parmfact=0;
     parsetab[i].equipfact=0;
     parsetab[i++].type=-1;
    }
    parsetab[i].type=pargs;
    parsetab[i].cyc=ptime;
    parsetab[i].parmfact=pfact;
    parsetab[i].equipfact=efact;
    parsetab[i].pat=(char*)malloc(strlen(ptxt)+1);
    strcpy(parsetab[i].pat,ptxt);
    i++;
    fgets(txtbuf,128,grmfile);
   }
   else
   {
    parsetab[i].pat=NULL;
    parsetab[i].cyc=0;
    parsetab[i].parmfact=0;
    parsetab[i].equipfact=0;
    parsetab[i++].type=-1;
   }
  }

  fclose(grmfile);

 vars=0;
 labels=0;
 sprintf(txtbuf,"%s.sym",tname);
 if ((infile=open(txtbuf,O_RDONLY|O_BINARY))!=-1)
 {
  read(infile,&vars,sizeof(vars));
  read(infile,&labels,sizeof(labels));
  for (i=0;i<=labels;i++)
  {
   read(infile,&(labnames[i].addr),sizeof(unsigned short));
   labnames[i].addr=swap16(labnames[i].addr);
  }
  for (i=0;i<vars;i++)
   read(infile,varnames[i],14);
  for (i=0;i<labels;i++)
    read(infile,labnames[i].name,14);
  close(infile);
 }

 sprintf(txtbuf,"%s.tnk",tname);
  if ((infile=open(txtbuf,O_RDONLY|O_BINARY))==-1)
  {
   fprintf(stderr,"Failed to open input file\n");
   releasept(&parsetab,255);
   exit(1);
  }
  sprintf(txtbuf,"%s.src",tname);
  if ((outfile=fopen(txtbuf,"w"))==0)
  {
   fprintf(stderr,"Failed to open output file\n");
   close(infile);
   releasept(&parsetab,255);
   exit(1);
  }
  i=0;
  strcpy(txtbuf,tname);
  txtbuf[0]=toupper(txtbuf[0]);
  fprintf(outfile,"*            %s\n*\n",txtbuf);
  
  i=read(infile,txtbuf,0x80);

  fprintf(outfile,"* Tank Class    : ");
  if (txtbuf[2]<sizeof(tankclass)/sizeof(string))
   fprintf(outfile,"%s\n",tankclass[txtbuf[2]]);
  else
   fprintf(outfile,"unknown (%02X)\n",txtbuf[2]);
  
  fprintf(outfile,"* Fuel Cells    : ");
  if (txtbuf[3]<sizeof(fuelcells)/sizeof(string))
   fprintf(outfile,"%s\n",fuelcells[txtbuf[3]]);
  else
   fprintf(outfile,"unknown (%02X)\n",txtbuf[3]);

  fprintf(outfile,"* Drive System  : ");
  if (txtbuf[4]<sizeof(drivesystem)/sizeof(string))
   fprintf(outfile,"%s\n",drivesystem[txtbuf[4]]);
  else
   fprintf(outfile,"unknown (%02X)\n",txtbuf[4]);
  
  fprintf(outfile,"* Weapon Type   : ");
  if (txtbuf[5]<sizeof(weapontype)/sizeof(string))
   fprintf(outfile,"%s\n",weapontype[txtbuf[5]]);
  else
   fprintf(outfile,"unknown (%02X)\n",txtbuf[5]);

  fprintf(outfile,"* Scanner       : ");
  if (txtbuf[6]<sizeof(scanner)/sizeof(string))
   fprintf(outfile,"%s\n",scanner[txtbuf[6]]);
  else
   fprintf(outfile,"unknown (%02X)\n",txtbuf[6]);

  fprintf(outfile,"* Special Items :\n");
  for (i=7;i<7+sizeof(specialitems)/sizeof(string);i++)
   if (txtbuf[i])
    fprintf(outfile,"*                 %s\n",specialitems[i-7]);

  fprintf(outfile,"\n");
  fprintf(stderr,"%02X %02X\n",txtbuf[0x10]&0xFF,txtbuf[0x11]&0xFF);
  iflen=((unsigned short)((txtbuf[0x11]&0xFF)<<8)|
         (unsigned short)(txtbuf[0x10]&0xFF))-0x80;
  fprintf(stderr,"Code length: %04X\n",iflen);
/*  iflen=filelength(infile)-0x80;*/
  if (!(ifbuf=(unsigned char *)malloc(iflen)))
  {
   fprintf(stderr,"Failed to allocate data buffer\n");
   releasept(&parsetab,255);
   fclose(outfile);
   close(infile);
   exit(1);
  }
  if (read(infile,ifbuf,iflen)<iflen)
  {
   fprintf(stderr,"Failed to read file into buffer\n");
   free(ifbuf);
   releasept(&parsetab,255);
   fclose(outfile);
   close(infile);
   exit(1);
  }
  lind=0;
  maxvar=0;

  for (pass=1;pass<=2;pass++)
  {
   if (pass==2)
   {
    change=1;
    while(change)
    {
     change=0;
     for (i=0;i<lind-1;i++)
      if (lar[i]>lar[i+1])
      {
       change=1;
       lar[i]^=lar[i+1];
       lar[i+1]^=lar[i];
       lar[i]^=lar[i+1];
      }
    }
#ifdef DEBUG
    for (i=0;i<lind;i++)
     printf("%04X\n",lar[i]);
#endif
   }
   i=0;
   while(i<iflen)
   {
    if (pass==2)
     for (j=0;j<lind;j++)
      if (i==lar[j])
      {
       if (labels>0)
        for (k=0;k<labels;k++)
 	 if (labnames[k].addr==i)
  	 {
	  fprintf(outfile,"%s\n",labnames[k].name);
	  k=labels+1;
	 }
      if ((k==labels)||(labels==0))
       fprintf(outfile,"L%03d\n",j);
      j=lind;
     }
    instr=ifbuf[i++];
#ifdef DEBUG
    fprintf(outfile,"instr=%02X  lind=%d  instr len=%d\n",instr,lind,parsetab[instr].type);
#endif
    if (parsetab[instr].type==-1)
    {
     fprintf(stderr,"Error reading Tank file: unknown instruction %02X\n",instr);
     fprintf(outfile,"Unknown instruction @%04X : %02X\n",i-1,instr);
     releasept(&parsetab,255);
     free(ifbuf);
     fclose(outfile);
     close(infile);
     exit(1);
    }
    if (instr!=0)
    {
     if (SECONDPASS(pass))
      fprintf(outfile,"\t");
     k=i;
/*     fprintf(outfile,"%02X:%s\n",instr,parsetab[instr].pat);*/
     for (j=0;j<strlen(parsetab[instr].pat);j++)
      switch(parsetab[instr].pat[j])
      {
       case '#' : if (ifbuf[i]&0x80)
                   if (((ifbuf[i]&0x7F)>=SYSVARSTART)&&
                       ((ifbuf[i]&0x7F)<=SYSVAREND))
                   {
                    if (SECONDPASS(pass))
                     fprintf(outfile,sysvar[(ifbuf[i]&0x7F)-SYSVARSTART]);
                   }
                   else
                   {
                    if (SECONDPASS(pass))
		    {
		     if (maxvar==(vars-1))
		      fprintf(outfile,varnames[ifbuf[i]&0x7F]);
		     else
                      fprintf(outfile,"VAR%d",ifbuf[i]&0x7F);
		    }
		    else
		     if ((ifbuf[i]&0x7F)>maxvar)
		      maxvar=ifbuf[i]&0x7F;
                   }
                  else 
                  {
                   if (SECONDPASS(pass))
                    fprintf(outfile,"%d",ifbuf[i]&0x7F);
                  }
                  i++;
                  break;

       case '%' : if (printable(ifbuf[i]-0x80))
                  {
                   if (SECONDPASS(pass))
                    fprintf(outfile,"'%c'",ifbuf[i]-0x80);
                  }
                  else
                   if (SECONDPASS(pass))
                    fprintf(outfile,"KEYCODE(%02X)",ifbuf[i]);
                  i++;
                  break;
       case '?' : if (ifbuf[i]<6)
                  {
                   if (SECONDPASS(pass))
                    fprintf(outfile,"%s",conds[ifbuf[i]]);
                  }
                  else
                   fprintf(outfile,"<Unknown cond %02X>", ifbuf[i]);
                  i++;
                  break;
       case '!' : ui=(ifbuf[i]<<8)|(ifbuf[i+1]);
                  found=0;
                  for (l=0;l<lind;l++)
                   if (lar[l]==(ui&0x7FFF))
                    found=l+1;
                  if (FIRSTPASS(pass)&&(!found))
                    lar[lind++]=ui&0x7FF;
                  if (SECONDPASS(pass))
		  {
                   if (ifbuf[i]&0x80)
		    fprintf(outfile,"GOSUB ");
                   if (labels>0)
                    for (l=0;l<labels;l++)
                     if (labnames[l].addr==(ui&0x7FF))
                     {
                      fprintf(outfile,"%s",labnames[l].name);
                      l=labels+1;
                     }
		   if ((l==labels)||(labels==0))
                    fprintf(outfile,"L%03d",found-1);
		  }
                  i+=2;
                  break;
       default :  if (SECONDPASS(pass))
                   fprintf(outfile,"%c",parsetab[instr].pat[j]);
                  break;
      }
      if ((i-k)!=parsetab[instr].type)
       fprintf(outfile,"* ?DISTNK:Parameter Count Error\n");
      if (SECONDPASS(pass))
       fprintf(outfile,"\n");
     }
    }
   }
   exit(0);
  }
