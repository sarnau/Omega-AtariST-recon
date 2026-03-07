/*************************************************

  Omega Simulator

*************************************************/


#include "defs.h"
boolean (*(functab[]))();

#define SYSVARSTART 49
#define SYSVAREND 106
#ifdef DEBUG
string sysvars[]=
{"ScanDir","SVB2","SVB3","ScanDamage","ObjX","ObjY","ObjDist","ObjType",
"EnemyX","EnemyY","EnemyDist","SVBC","ObstacleX","ObstacleY","ObstacleDist",
"ObstacleType","IntDamage","FuelLevel","TankDir","SVC4","SVC5","TankX",
"TankY","TreadDamage","ArmorDamage","TankNum","SVCB","WeapDamage","AllyX",
"AllyY","AllyDist","AllyDir","AllyEnemyX","AllyEnemyY","AllyEnemyDist",
"AllyEnemyDir","KitsLeft","RemotesLeft","AllyCode","SVD8","XYDist","EnemyHQX",
"EnemyHQY","EnemyHQDist","RandomNum","CopyNum","AllyNum","CopyX","CopyY",
"CopyDist","CopyDir","CopyEnemyX","CopyEnemyY","CopyEnemyDist","CopyEnemyDir",
"CopyCode","AllyHQX","AllyHQY"};

string instrs[]=
{"Resume","Move Tank Forward #","Move Tank Backward #",
"Fire Weapon At Closest Object","Self Destruct","Turn Tank Left #",
"Turn Tank Right #","Turn Tank To #","Turn Tank To # #",
"If Not Being Scanned Then !","Detect Obstruction At #",
"Turn Tank To Face Enemy Hq","Turn Tank To Face Enemy Tank",
"Scan For Enemy Hq","If Treads Functional Then !",
"If Treads Not Functional Then !","If Fuel Remaining Then !",
"If Fuel Empty Then !","If Shield Up Then !","If Shield Down Then !",
"Scan For Closest Object","Rotate Scanner Left #","Rotate Scanner Right #",
"Rotate Scanner To #","Lock Scanner","Unlock Scanner",
"If Scanner Is Locked Then !","If Scanner Is Unlocked Then !",
"If Scanner Functional Then !","If Scanner Not Functional Then !",
"Fire Weapon At Enemy Tank","If Weapon Functional Then !",
"If Weapon Not Functional Then !","Jam","If Being Scanned Then !",
"Launch Remote Scanner","Detect Obstruction At Tank Direction",
"Detect Obstruction At Scanner Direction","Align Tank With Scanner",
"If Movement Is Obstructed Then !","If Movement Is Not Obstructed Then !",
"If Scanner Aligned Then !","If Scanner Not Aligned Then !",
"If Tank Is Facing Enemy Tank Then !",
"If Tank Is Not Facing Enemy Tank Then !","If Remote Available Then !",
"If Remote Unavailable Then !","If Tank Facing Enemy Hq Then !",
"If Tank Not Facing Enemy Hq Then !","Goto !","Gosub !","Return","# = #",
"Fire Weapon At # #","# = # + #","# = # - #","Rotate Scanner To # #",
"Rotate To Face Enemy Tank","Scan For Enemy Tank",
"If Enemy Tank Was Found Then !","If Enemy Tank Was Not Found Then !",
"Switch Off","Copy Data","If Object Found Then !","If # ? # Then !",
"If Enemy Hq Was Found Then !","If # ? # + # Then !","If # ? # - # Then !",
"If Enemy Hq Was Not Found Then !","If Tank Is Facing # # Then !",
"If Object Not Found Then !","If Enemy Tank Is Within Range Then !",
"If Enemy Tank Beyond Range Then !","If Object Is Within Range Then !",
"If Object Is Beyond Range Then !","If Repair Kit Is Available Then !",
"If Repair Kit Is Unavailable Then !","Raise","Lower",
"If Tank Is Not Facing # # then !","Align Scanner","Repair Internal",
"Repair Armor","Repair Treads","Repair Scanner","Repair Weapon",
"Transmit Code # To Team","Switch On","Clear Data","Get Distance To # #",
"Fire Weapon At Tank Direction","Fire Weapon At Scanner Direction",
"Fire Weapon At Obstruction","If Last Key Pressed Then !","If Key = % Then !",
"If Object is Enemy Hq then !","If Object is Ally Hq then !",
"If Obstruction Is Enemy Hq Then !","If Obstruction Is Ally Hq Then !",
"Fire Weapon At Enemy Hq","If Enemy Hq Is Within Range Then !",
"If Enemy Hq Is Beyond Range Then !","If Ally Tank # Is Active Then !",
"If Ally Tank # Is Inactive Then !","Get Random","Get Random To #","Beep",
"Break"};

string conds[]={"=","<>","<",">",">=","<="};

FILE *trcfil;
#endif
/***********  The Hull ***********/
#ifdef DEBUG
string Hull_Class[]={"<none>","Cougar X","Sherman M7","Olympia V",
                     "Bradley M4","Mercury","Centaur","Challenger",
                     "M5 Turtle","Britannia","Bentley"};
#endif		   

char Hull_Weight[]={0,0,1,-1,0,0,-1,1,0,0,-1};

char Hull_Armor[]={0,-1,-1,-1,0,-1,0,1,0,1,1};

boolean Hull_Amph_P[]={no,no,yes,no,no,yes,no,no,yes,yes,yes};

int Hull_Cost[]={0,200,350,500,650,750,825,975,1100,1500,2000};

/***********  The Fuel ***********/
#ifdef DEBUG
string Fuel_Class[]={"<none>","100 units","200 units","300 units",
                     "400 units","500 units","600 units","700 units"};
#endif

int Fuel_Amount[]={0,100,200,300,400,500,600,700};

int Fuel_Cost[]={0,20,60,100,140,180,250,300};

/***********  The Drive ***********/
#ifdef DEBUG
string Drive_Class[]={"<none>","Light","Standard","Heavy","Turbo",
        "Dual-Turbo","Gyro","Flux","Fission","Fusion","Ion"};
#endif

char Drive_Weight[]={0,-1,0,1,0,-1,1,0,-1,0,-1};

char Drive_Speed[]={0,1,2,3,3,3,4,4,4,5,5};

int Drive_Cost[]={0,150,275,400,525,700,900,1200,1500,2000,2500};

/***********  The Weapon ***********/
#ifdef DEBUG
string Weapon_Class[]={"<none>","Piercing","Explosive",
        "High Explosive Anti-Tank","Laser","Turbo Laser","Gauss Gun",
        "Plasma Gun","Nuke"};
#endif

char Weapon_Speed[]={0,-1,-1,-1,1,1,0,0,-1};
/* (IATWS) */
char Weapon_Damage[][5]={{0,0,0,0,0},{10,8,4,4,4},{15,10,10,10,10},
                        {18,23,15,15,15},{23,28,18,10,10},{28,40,35,15,15},
                        {15,56,15,15,61},{40,23,45,61,61},{61,61,45,45,45}};
/* Divisor - 1/n is the damage modifier when using shield */
char Weapon_Shield_Response[]={4,8,8,8,4,4,2,2,2};

int Weapon_Cost[]={0,175,250,475,675,750,900,1300,1800};

char WallBang_Damage[]={7,9,6,3,3};

/***********  The Scanner ***********/
#ifdef DEBUG
string Scanner_Class[]={"<none>","20 Hm - 30 deg","20 Hm - 45 deg",
                        "20 Hm - 60 deg","35 Hm - 30 deg","35 Hm - 45 deg",
                        "35 Hm - 60 deg","50 Hm - 30 deg","50 Hm - 45 deg",
                        "50 Hm - 60 deg","50 Hm - 90 deg"};
#endif
int Scanner_Range[]={0,20,20,20,35,35,35,50,50,50,50};
int Scanner_Angle[]={0,30,45,60,30,45,60,30,45,60,90};

int Scanner_Cost[]={0,100,150,225,300,375,500,650,750,850,1000};

/***********  Other Things ***********/
#ifdef DEBUG
string Special_Items[]={"Energy Miser","Comm-link","Repair Kit",
           "Scanner Lock","Listener","Jammer","Launcher","Shield",
           "Accelerator"};
#endif
          
int Item_Cost[]={250,325,375,450,500,750,800,1450,1975};

/**************** Field ********************/

byte Object_Types[]={0,1,1,1,1,1,1,1,1,1,0,1,1,1,0,1,1,0,1,1,0,1,1,1,1,1,1,1,
                     1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,0,4,0,
                     0,1,1,1,1,6,6,6,6,5,5,5,5,0,2,2,5,5,5,5,4,1,0,0,3,3,6,5,
                     3,6,6,6,4,1,1,1,6,4,6,0};

field Field;
field WorkField;
unsigned long cycle;

Tank tanklist[8];

int place;


int number_of_tanks;

void Init_Rand()
{
 srand(time(NULL));
}

int Max(int a,int b)
{
 if (a>b) return a;
 else return b;
}

void swap16(word *v)
{
 (*v)=(((*v)&0xFF00)>>8)|(((*v)&0x00FF)<<8);
}

int flen(FILE *f)
{
 int l;
 fseek(f,0,SEEK_END);
 l=ftell(f);
 rewind(f);
 return l;
}

#ifdef DEBUG
void varprint(Tank *t,byte vnum)
{
 vnum&=0x7F;
 if ((vnum>=SYSVARSTART)&&(vnum<=SYSVAREND))
  fprintf(trcfil,sysvars[vnum-SYSVARSTART]);
 else
 {
  if (t->varcnt!=0)
   fprintf(trcfil,t->vars[vnum]);
  else
   fprintf(trcfil,"VAR%02X",vnum);
 }
}

void tankhdr(Tank *t)
{
 fprintf(trcfil,"%s-%d:",t->name,t->mem[SV_TankNum]);
}

#else

void tankhdr(Tank *t)
{
 fprintf(stderr,"%s-%d:",t->name,t->mem[SV_TankNum]);
}
#endif

#ifdef DEBUG
void vardmp(Tank *t, byte v, boolean as)
{
 varprint(t,v&0x7F);
 if (as)
  fprintf(trcfil,":=");
 else 
  fprintf(trcfil,"=");
 fprintf(trcfil,"%d\n",t->mem[v&0x7F]);
}

void mayprintlab(Tank *t,char c1,char c2)
{
 int i;
 if (t->labelcnt!=0)
  for (i=0;i<t->labelcnt;i++)
   if (t->labaddrs[i]==t->PC)
   {
    if (c1!='\0')
     fprintf(trcfil,"%c",c1);
    fprintf(trcfil,t->labels[i]);
    if (c2!='\0')
     fprintf(trcfil,"%c",c2);
   }
}

void tankdmp(Tank *t)
{
 int i;
 fprintf(trcfil,"[%ld]",cycle);
 tankhdr(t);
 fprintf(trcfil,"\n\tPC=%04X",t->PC);
 mayprintlab(t,'(',')');
 fprintf(trcfil,"\n");
 if (t->System_SP<TankStackSize-1)
 {
  fprintf(trcfil,"\tSP=%04X (Stack Retrace: ",t->System_SP);
  for (i=t->System_SP;i<TankStackSize-1;i++)
   fprintf(trcfil,"[%04X]",t->System_Stack[i+1]);
  fprintf(trcfil,")\n");
 }
 for (i=0;i<SYSVAREND;i++)
  if (t->mem[i])
  {
   fprintf(trcfil,"\t");
   vardmp(t,i,FALSE);
  }
}

void labprint(Tank *t,word addr)
{
 int i;
 if (t->labelcnt!=0)
  for (i=0;i<t->labelcnt;i++)
   if (t->labaddrs[i]==addr)
    fprintf(trcfil,"%s",t->labels[i]);
 fprintf(trcfil,"(%04X)",addr);
}

void printinstr(Tank *t)
{
 int i,p=t->PC+0x101;
 byte n;
 word addr;
 char *d;
 mayprintlab(t,'\0','\n');
 fprintf(trcfil,"\t");
 d=&(instrs[t->mem[0x100+t->PC]][0]);
 for (i=0;i<strlen(d);i++)
/*
?       :       cond
%       :       key (0x80+ascii)
!       :       labnum eller 0x8000|labnum => GOSUB labnum
#       :       num eller 0x80|num => VAR<num>
*/
  switch(d[i])
  {
   case '?':fprintf(trcfil,conds[t->mem[p++]]);
            break;
   case '#':if ((n=t->mem[p++])&0x80) 
             varprint(t,n);
            else
             fprintf(trcfil,"%d",n);
            break;
   case '%':fprintf(trcfil,"'%c'",t->mem[p++]-0x80);
            break;
   case '!':if ((addr=(t->mem[p]*256)+t->mem[p+1])&0x8000)
             fprintf(trcfil,"GOSUB ");
            p++;
            labprint(t,addr);
            break;
   default : fprintf(trcfil,"%c",d[i]);
  }
 fprintf(trcfil,"\n");
}
#endif

byte get1(Tank *t)
{
 byte res;
 res=t->mem[0x100+t->PC+t->parmoffs++];
#ifdef DEBUG2
 tankhdr(t);
 fprintf(trcfil,"get1()=%02X\n",res);
#endif
 return res;
}

word get2(Tank *t)
{
 word res;
 res=0x100*(t->mem[0x100+t->PC+t->parmoffs])+
            t->mem[0x100+t->PC+t->parmoffs+1];
 t->parmoffs++;
#ifdef DEBUG2
 tankhdr(t);
 fprintf(trcfil,"get2()=%04X\n",res);
#endif
 return res;
}

byte val(Tank *t,byte v)
{
 byte vres;
 if (!(v&0x80))
 {
#ifdef DEBUG2
  tankhdr(t);
  fprintf(trcfil,"CONST=%d\n",v);
#endif
  return v;
 }
 else
 {
  vres=t->mem[v&0x7F];
#ifdef DEBUG2
  vardmp(t,v,FALSE);
#endif
  return vres;
 }
}

byte uvar(byte vnum)
{
 return vnum|0x80;
}

int calc_dist(int x0,int y0,int x1,int y1)
{
 return Max(abs(x1-x0),abs(y1-y0));
}

boolean readsim(char *simname)
{
 FILE *infile;
 char fname[80];
 byte simbuf[272];
 byte tnkbuf[0x80];
 int tnkcount;
 int i,j,k,n,clen;
 if (!simname)
  return FALSE;
 sprintf(fname,"%s.sim",simname);
 for (n=0;n<strlen(fname);n++)
   fname[n]=tolower(fname[n]);
#ifdef MSDOS
 if (!(infile=fopen(fname,"rb")))
#else
 if (!(infile=fopen(fname,"r")))
#endif
 {
  fprintf(stderr,"Failed to open sim file\n");
  exit(1);
 }
 if ((n=fread(simbuf,1,272,infile))!=272)
 {
  fprintf(stderr,"Error reading sim. File too short (%d).\n",n);
  fclose(infile);
  exit(1);
 }
 fclose(infile);
 tnkcount=simbuf[0];
 fprintf(stderr,"No of tanks:%d\n",tnkcount);
 j=4;
 for (i=0;i<tnkcount;i++)
 {
  fprintf(stderr,"Tank #%d:%s\n",i,&(simbuf[j]));
  sprintf(fname,"%s.tnk",&(simbuf[j]));
 for (n=0;n<strlen(fname);n++)
   fname[n]=tolower(fname[n]);
#ifdef MSDOS
  if (!(infile=fopen(fname,"rb")))
#else
  if (!(infile=fopen(fname,"r")))
#endif
  {
   fprintf(stderr,"Failed to open tank file\n");
   exit(1);
  }
  clen=flen(infile)-0x80;  
  if (fread(tnkbuf,1,0x80,infile)!=0x80)
  {
   fprintf(stderr,"Fatal read error reading tank file\n");
   exit(1);
  }
  
  tanklist[i].mem=(byte *)malloc(clen+0x100);
  fread(tanklist[i].mem+0x100,1,clen,infile);
  fclose(infile);
  
  if (tnkbuf[2]>sizeof(Hull_Cost)/sizeof(string))
  {
   fprintf(stderr,"Illegal hull class\n");
   exit(1);
  }
  else
   tanklist[i].hullclass=tnkbuf[2];
  
  if (tnkbuf[3]>sizeof(Fuel_Cost)/sizeof(string))
  {
   fprintf(stderr,"Illegal fuel class\n");
   exit(1);
  }
  else
   tanklist[i].fuelclass=tnkbuf[3];
  
  if (tnkbuf[4]>sizeof(Drive_Cost)/sizeof(string))
  {
   fprintf(stderr,"Illegal drive class\n");
   exit(1);
  }
  else
   tanklist[i].driveclass=tnkbuf[4];
  
  if (tnkbuf[5]>sizeof(Weapon_Cost)/sizeof(string))
  {
   fprintf(stderr,"Illegal weapon class\n");
   exit(1);
  }
  else
   tanklist[i].weapclass=tnkbuf[5];
  
  if (tnkbuf[6]>sizeof(Scanner_Cost)/sizeof(string))
  {
   fprintf(stderr,"Illegal scanner class\n");
   exit(1);
  }
  else
   tanklist[i].scannerclass=tnkbuf[6];

  tanklist[i].specials=(tnkbuf[7]?SP_ENERGYMISER:0)|
                       (tnkbuf[8]?SP_COMMLINK:0)|
                       (tnkbuf[9]?SP_REPAIRKIT:0)|
                       (tnkbuf[10]?SP_SCANNERLOCK:0)|
                       (tnkbuf[11]?SP_LISTENER:0)|
                       (tnkbuf[12]?SP_JAMMER:0)|
                       (tnkbuf[13]?SP_LAUNCHER:0)|
                       (tnkbuf[14]?SP_SHIELD:0)|
                       (tnkbuf[15]?SP_ACCELERATOR:0);
  
  tanklist[i].name=(string)malloc(strlen(&simbuf[j])+1);
  strcpy(tanklist[i].name,&simbuf[j]);
  tanklist[i].teamnum=0;
#ifdef DEBUG
  tanklist[i].varcnt=0;
  tanklist[i].labelcnt=0;
  sprintf(fname,"%s.sym",&simbuf[j]);
 for (n=0;n<strlen(fname);n++)
   fname[n]=tolower(fname[n]);
  if ((infile=fopen(fname,"rb"))!=NULL)
  {
   fprintf(stderr,"Symbols found...\n");
   fread(&(tanklist[i].varcnt),1,1,infile);
   fread(&(tanklist[i].labelcnt),1,1,infile);
   for (k=0;k<tanklist[i].labelcnt+1;k++)
   {
    fread(&(tanklist[i].labaddrs[k]),1,2,infile);
    swap16(&tanklist[i].labaddrs[k]);
   }
   for (k=0;k<tanklist[i].varcnt;k++)
    fread(tanklist[i].vars[k],1,14,infile);
   for (k=0;k<tanklist[i].labelcnt;k++)
    fread(tanklist[i].labels[k],1,14,infile);
   fclose(infile);
  }
#endif
  j+=1+strlen(&simbuf[j]);
  while((j<272)&&(!simbuf[j]))
   j++;
  if (j==272)
   fprintf(stderr,"Error in sim file\n");
 }
 number_of_tanks=tnkcount;
 fprintf(stderr,"Field name: %s\n",&simbuf[0x9A]);
 sprintf(fname,"%s.fld",&(simbuf[0x9A]));
 for (n=0;n<strlen(fname);n++)
   fname[n]=tolower(fname[n]);
#ifdef MSDOS
 if (!(infile=fopen(fname,"rb")))
#else
 if (!(infile=fopen(fname,"r")))
#endif
 {
  fprintf(stderr,"Failed to open field file\n");
  exit(1);
 }
 for (i=0;i<FIELDHEIGHT;i++)
  if ((n=fread(Field[i],1,FIELDWIDTH,infile))!=FIELDWIDTH)
  {
   fprintf(stderr,"Error reading field data (%d/%d)\n",n,i);
   exit(1);
  }
/* for (i=0;i<FIELDHEIGHT;i++)
 {
  for(j=0;j<FIELDWIDTH;j++)
   if ((n=Object_Types[Field[i][j]])!=0)
    fprintf(stderr,"%01X",n);
   else
    fprintf(stderr," ");
  fprintf(stderr,"\n");
 }*/
 fclose(infile);
 return TRUE;
}

void Init()
{
 int i,j;
 for (i=0;i<FIELDHEIGHT;i++)
  for (j=0;j<FIELDWIDTH;j++)
   WorkField[i][j]=Field[i][j];
 for (i=0;i<number_of_tanks;i++)
 {
  for (j=0;j<0x100;j++)
   tanklist[i].mem[j]=0;
  tanklist[i].mem[SV_FuelLevel]=Fuel_Amount[tanklist[i].fuelclass]/10;
  tanklist[i].locked=FALSE;
  tanklist[i].lastscannedx=0;
  tanklist[i].lastscannedy=0;
  tanklist[i].enemyfound=FALSE;
  tanklist[i].objectfound=FALSE;
  tanklist[i].shield_up=FALSE;
  tanklist[i].PC=0;
  tanklist[i].parmoffs=1;
  tanklist[i].status=active;
  tanklist[i].waitcnt=0;
  tanklist[i].count=0;
  tanklist[i].place=0;
  tanklist[i].fuelcounter=0;
  tanklist[i].System_SP=TankStackSize-1;
  tanklist[i].mem[SV_TankNum]=i;
  if (tanklist[i].specials&SP_REPAIRKIT)
   tanklist[i].mem[SV_KitsLeft]=4;
  if (tanklist[i].specials&SP_LAUNCHER)
   tanklist[i].mem[SV_RemotesLeft]=4;
  do
  {
   tanklist[i].mem[SV_TankX]=(rand()%FIELDWIDTH);
   tanklist[i].mem[SV_TankY]=(rand()%FIELDHEIGHT);
  } while(Object_Types[Field[tanklist[i].mem[SV_TankY]]
                            [tanklist[i].mem[SV_TankX]]]>=6);
 }
}

void lose(Tank *t,char *why)
{
 tankhdr(t);
#ifdef DEBUG
 fprintf(trcfil,"gone, %s\n",why);
#else
 fprintf(stderr,"gone, %s\n",why);
#endif
 Field[t->mem[SV_TankY]][t->mem[SV_TankX]]=DESTROYEDTANK;
 t->status=inactive;
 t->place=place--;
}

boolean drawfuel(Tank *t,int amount)
{
 int i;
 for (i=0;i<amount;i++)
 {
  t->fuelcounter++;
  if (t->mem[SV_FuelLevel]==0)
  {
   lose(t,"Out of fuel");
   return FALSE;
  }
  else
   if (t->specials&SP_ENERGYMISER)
   {
    if (((t->fuelcounter%53)==0)&&(((t->fuelcounter-53)%106)==0))
     t->mem[SV_FuelLevel]--;
   }
  else
   if ((t->fuelcounter%53)==0)
    t->mem[SV_FuelLevel]--;
 }
 return TRUE;  
}

#ifdef DEBUG
void printstats()
{
 int i;
 for (i=0;i<number_of_tanks;i++)
 {
  if (tanklist[i].status==active)
   tanklist[i].place=place--;
  fprintf(trcfil,"[%s]",(tanklist[i].status==active)?"Active":"Destroyed");
  tankdmp(&tanklist[i]);
  fprintf(trcfil,"(Place:%d)\n",tanklist[i].place);
 }
}
#else
void printstats()
{
 int i;
 for (i=0;i<number_of_tanks;i++)
 {
  if (tanklist[i].status==active)
   tanklist[i].place=place--;
  fprintf(stdout,"%s\t%d\n",tanklist[i].name,tanklist[i].place);
 }
}
#endif

void destroy(Tank *t)
{
 lose(t,"Self Destruct");
}

int getdir(int x0,int y0,int x1,int y1)
{
 double tjo;
 tjo=atan2((y0-y1),(x1-x0));
/* fprintf(trcfil,"atan2(%d,%d)=%f\n",(y0-y1),x1-x0,tjo);*/
 tjo=M_PI_2-tjo;
/* fprintf(trcfil,"atan2(%d,%d)=%f\n",(y0-y1),x1-x0,tjo);*/
 if (tjo<0)
  tjo+=2*M_PI;
/* fprintf(trcfil,"atan2(%d,%d)=%f\n",(y0-y1),x1-x0,tjo);*/
 tjo=8*tjo/(2*M_PI)+0.5;
/* fprintf(trcfil,"atan2(%d,%d)=%f\n",(y0-y1),x1-x0,tjo);*/
 return (int)(tjo)%8;
}

void fail(Tank *t,char *why)
{
 tankhdr(t);
#ifdef DEBUG
 fprintf(trcfil,"Malfunction, %s\n",why);
#else
 fprintf(stderr,"Malfunction, %s\n",why);
#endif
 exit(1);
}

void next(int waittime, byte instrlen, Tank *t)
{
 if (!t)
  return;
 t->waitcnt=waittime;
 t->PC+=instrlen;
 return;
}

void repeat(int waittime, int count, byte instrlen, Tank *t)
{
 if (!t)
  return;
 if (t->count==0)
  next(waittime,instrlen,t);
 t->count=count;
 next(waittime,0,t);
}

boolean can_fire(Tank *t)
{
 if ((t->shield_up)||(t->mem[SV_WeapDamage]==100))
  return FALSE;
 else
  return TRUE;
}

int move_cycles(Tank *t)
{
 if (t)
  return(7*(9-Drive_Speed[t->driveclass])+
         5*Hull_Weight[t->hullclass]+
         3*Drive_Weight[t->driveclass]);
 else
  return (0);
}

int fire_cycles(Tank *t)
{
 return (40+10*Weapon_Speed[t->weapclass]);
}

int damage(Tank *t1, Tank *t2)
{
 int d;
 word dvar;
 int i;
 for (i=0;i<5;i++)
 {
  if (t1)
   d=Weapon_Damage[t1->weapclass][i];
  else
   d=WallBang_Damage[i];
  switch (Hull_Armor[t2->hullclass])
  {
   case 0 : d/=2;               /* Yes, Strong is half as good as */
   case 1 : d/=2;       /* Average! */
  }
  if (t2->shield_up)
   if (t1)
    d/=Weapon_Shield_Response[t1->weapclass];
   else
    d/=2;
  dvar=SV_NotUsed;
  switch (i)
  {
   case 0:dvar=SV_IntDamage;break;
   case 1:dvar=SV_ArmorDamage;break;
   case 2:dvar=SV_TreadDamage;break;
   case 3:dvar=SV_WeapDamage;break;
   case 4:dvar=SV_ScanDamage;break;
  }
  d=Max((rand()%d)+1,100-(t2->mem[dvar]));
  t2->mem[dvar]+=d;
 }
 if (t2->mem[SV_IntDamage]==100)
 {
  lose(t2,"Tank Damaged");
  return (FALSE);
 }
 else
  return (TRUE);
}

void scanner(Tank *t,int forwhat,int dir)
{
}

boolean f_Align(int instr,Tank *t)
{
 if (instr==0x26)
 {
  if (drawfuel(t,1))
  {
   t->mem[SV_TankDir]=t->mem[SV_ScanDir];
   next(16,1,t);
  }
  return TRUE;
 }
 else if (instr==0x50)
 {
  if (drawfuel(t,1))
  { 
   t->mem[SV_ScanDir]=t->mem[SV_TankDir];
   next(16,1,t);
  }
  return TRUE;
 }
 else
 {
  fail(t,"PC Haywire");
  return FALSE;
 }
}

boolean f_assign(int instr,Tank *t)
{
 byte d2,d,l;
 int s;
 switch(instr)
 {
  case 0x34 : d=get1(t);s=val(t,get1(t));l=3;break;
  case 0x36 : d=get1(t);s=val(t,get1(t))+val(t,get1(t));l=4;break;
  case 0x37 : d=get1(t);s=val(t,get1(t))-val(t,get1(t));l=4;break;
  default   : fail(t,"PC Haywire"); return FALSE;
 }
 if (s<0)
  s=0;
 if (s>100)
  s=100;
 if (!(d&0x80))
 {
  fail(t,"Tried to assign value to a const");
  return FALSE;
 }
 else
 {
  t->mem[d&0x7F]=s;
#ifdef DEBUG2
  vardmp(t,d,TRUE);
#endif
 }
 next(0,l,t);
 return TRUE;
}

boolean f_Beep(int instr,Tank *t)
{
 putchar(7);
 next(0,1,t);
 return TRUE;
}

boolean f_Break(int instr,Tank *t)
{
#ifdef DEBUG
 fprintf(trcfil,"################## Break : ");
 tankhdr(t);
 fprintf(trcfil," #################\n");
#endif
 t->PC++;
#ifdef DEBUG
 fprintf(trcfil,"___________________\n");
 printinstr(t);
 fprintf(trcfil,"___________________\n");
#endif
 if (t->shield_up)
  drawfuel(t,1);
 return functab[t->mem[0x100+t->PC]](t->mem[0x100+t->PC],t);
}

boolean f_Clear(int instr,Tank *t)
{
 fail(t,"Unimplemented Instruction");
 return FALSE;
}

boolean f_Copy(int instr,Tank *t)
{
 fail(t,"Unimplemented Instruction");
 return FALSE;
}

boolean f_Detect(int instr,Tank *t)
{
 fail(t,"Unimplemented Instruction");
 return FALSE;
}

boolean f_Fire(int instr,Tank *t)
{
 int l;
 drawfuel(t,2);
 switch(instr)
 {
  case 0x03: l=1; /*Fire Weapon At Closest Object*/
             break;
  case 0x1E: l=1; /*Fire Weapon At Enemy Tank*/
             break;
  case 0x35: l=3; /*Fire Weapon At # #*/
             break;
  case 0x5A: l=1; /*Fire Weapon At Tank Direction*/
             break;
  case 0x5B: l=1; /*Fire Weapon At Scanner Direction*/
             break;
  case 0x5C: l=1; /*Fire Weapon At Obstruction*/
             break;
  case 0x63: l=1; /*Fire Weapon At Enemy Hq*/
             break;
  default: fail(t,"Something very wrong");
           return FALSE;
 }
 next(fire_cycles(t),l,t);
 return TRUE;
}

boolean f_Get(int instr,Tank *t)
{
 int v1,l;
 byte randmax;
 if (instr==0x59)
 {
  v1=calc_dist(t->mem[SV_TankX],t->mem[SV_TankY],
                val(t,get1(t)),val(t,get1(t)));
  t->mem[SV_XYDist]=v1;
  next(0,3,t);  
  return TRUE;
 }
 else if ((instr==0x68)||(instr==0x69))
 {
  if (instr==0x68)
  {
   randmax=100;
   l=1;
  }
  else
  {
   randmax=val(t,get1(t));
   l=2;
  }
  t->mem[SV_RandomNum]=rand()%(randmax+1);
  next(0,l,t);
  return TRUE;
 }
 else
 {
  fail(t,"PC Haywire");
  return FALSE;
 }
}

boolean f_Gosub(int instr,Tank *t)
{
 t->System_Stack[(t->System_SP)--]=t->PC+3;
 t->PC=get2(t);
 next(0,0,t);
 return TRUE;
}

boolean f_Goto(int instr,Tank *t)
{
 t->PC=get2(t);
 next(0,0,t);
 return TRUE;
}

boolean f_If(int instr,Tank *t)
{
 boolean inv=FALSE,cond;
 int i,l=3;
 char v1,v2,c;
 word addr;
 switch(instr)
 {
  case 0x0F: inv=TRUE;  /*If Treads Not Functional Then !*/
  case 0x0E:  /*If Treads Functional Then !*/
          cond=(t->mem[SV_TreadDamage]<100)?TRUE:FALSE;
          break;

  case 0x1D: inv=TRUE; /*If Scanner Not Functional Then !*/
  case 0x1C:  /*If Scanner Functional Then !*/
          cond=(t->mem[SV_ScanDamage]<100)?TRUE:FALSE;
          break;

  case 0x20: inv=TRUE; /*If Weapon Not Functional Then !*/
  case 0x1F:  /*If Weapon Functional Then !*/
          cond=(t->mem[SV_WeapDamage]<100)?TRUE:FALSE;
          break;

  case 0x11: inv=TRUE;  /*If Fuel Empty Then !*/
  case 0x10:  /*If Fuel Remaining Then !*/
          cond=(t->mem[SV_FuelLevel]>0)?TRUE:FALSE;
          break;

  case 0x13: inv=TRUE;  /*If Shield Down Then !*/
  case 0x12:  /*If Shield Up Then !*/
          cond=t->shield_up;
          break;

  case 0x1B: inv=TRUE; /*If Scanner Is Unlocked Then !*/
  case 0x1A:  /*If Scanner Is Locked Then !*/
          cond=t->locked;
          break;

  case 0x09: inv=TRUE;  /*If Not Being Scanned Then !*/
  case 0x22:  /*If Being Scanned Then !*/
          cond=FALSE;
          for (i=0;i<number_of_tanks;i++)
           if ((tanklist[i].status==active)&&(tanklist[i].locked)&&
               (tanklist[i].lastscannedx==t->mem[SV_TankX])&&
               (tanklist[i].lastscannedy==t->mem[SV_TankY]))
            cond=TRUE;
          break;

  case 0x28: inv=TRUE;  /*If Movement Is Not Obstructed Then !*/
  case 0x27:  /*If Movement Is Obstructed Then !*/
          cond=(t->obstruction>0)?TRUE:FALSE;
          break;

  case 0x2A: inv=TRUE;  /*If Scanner Not Aligned Then !*/
  case 0x29:  /*If Scanner Aligned Then !*/
          cond=(t->mem[SV_ScanDir]==t->mem[SV_TankDir])?TRUE:FALSE;
          break;

  case 0x2C: inv=TRUE;  /*If Tank Is Not Facing Enemy Tank Then !*/
  case 0x2B:  /*If Tank Is Facing Enemy Tank Then !*/
          cond=(t->mem[SV_TankDir]==getdir(t->mem[SV_TankX],t->mem[SV_TankY],
                                           t->mem[SV_EnemyX],t->mem[SV_EnemyY]))?
                TRUE:FALSE;
          break;

  case 0x2E: inv=TRUE; /*If Remote Unavailable Then !*/
  case 0x2D:  /*If Remote Available Then !*/
          cond=(t->mem[SV_RemotesLeft]>0)?TRUE:FALSE;
          break;

  case 0x30: inv=TRUE; /*If Tank Not Facing Enemy Hq Then !*/
  case 0x2F:  /*If Tank Facing Enemy Hq Then !*/
          cond=(t->mem[SV_TankDir]==getdir(t->mem[SV_TankX],t->mem[SV_TankY],
                                           t->mem[SV_EnemyHQX],t->mem[SV_EnemyHQY]))?
                TRUE:FALSE;
          break;

  case 0x3C: inv=TRUE;  /*If Enemy Tank Was Not Found Then !*/
  case 0x3B:  /*If Enemy Tank Was Found Then !*/
          cond=t->enemyfound;
          break;

  case 0x44: inv=TRUE;  /*If Enemy Hq Was Not Found Then !*/
  case 0x41:  /*If Enemy Hq Was Found Then !*/
          fail(t,"Unimplemented Instruction");return FALSE;
          break;

  case 0x46: inv=TRUE;  /*If Object Not Found Then !*/
  case 0x3F:  /*If Object Found Then !*/
          cond=t->objectfound;
          break;

  case 0x48: inv=TRUE;  /*If Enemy Tank Beyond Range Then !*/
  case 0x47:  /*If Enemy Tank Is Within Range Then !*/
          cond=(calc_dist(t->mem[SV_TankX],t->mem[SV_TankY],
                          t->mem[SV_EnemyX],t->mem[SV_EnemyY])<=4)?TRUE:FALSE;
          break;

  case 0x4A: inv=TRUE;  /*If Object Is Beyond Range Then !*/
  case 0x49:  /*If Object Is Within Range Then !*/
          cond=(calc_dist(t->mem[SV_TankX],t->mem[SV_TankY],
                          t->mem[SV_ObjX],t->mem[SV_ObjY])<=4)?TRUE:FALSE;
          break;

  case 0x4C: inv=TRUE;  /*If Repair Kit Is Unavailable Then !*/
  case 0x4B:  /*If Repair Kit Is Available Then !*/
          cond=(t->mem[SV_KitsLeft]>0)?TRUE:FALSE;
          break;

  case 0x65: inv=TRUE;  /*If Enemy Hq Is Beyond Range Then !*/
  case 0x64:  /*If Enemy Hq Is Within Range Then !*/
          cond=(calc_dist(t->mem[SV_TankX],t->mem[SV_TankY],
                          t->mem[SV_EnemyHQX],t->mem[SV_EnemyHQY])<=4)?TRUE:FALSE;
          break;

  case 0x67: inv=TRUE; /*If Ally Tank # Is Inactive Then !*/
  case 0x66:  /*If Ally Tank # Is Active Then !*/
          l=4;
          fail(t,"Unimplemented Instruction");return FALSE;
          break;

  case 0x5F:  /*If Object is Enemy Hq then !*/
          fail(t,"Unimplemented Instruction");return FALSE;
          break;

  case 0x60:  /*If Object is Ally Hq then !*/
          fail(t,"Unimplemented Instruction");return FALSE;
          break;

  case 0x61:  /*If Obstruction Is Enemy Hq Then !*/
          fail(t,"Unimplemented Instruction");return FALSE;
          break;

  case 0x62:  /*If Obstruction Is Ally Hq Then !*/
          fail(t,"Unimplemented Instruction");return FALSE;
          break;

  case 0x5D:  /*If Last Key Pressed Then !*/
          fail(t,"Unimplemented Instruction");return FALSE;
          break;

  case 0x5E:  /*If Key = % Then !*/
          l=4;
          fail(t,"Unimplemented Instruction");return FALSE;
          break;

  case 0x4F: inv=TRUE;  /*If Tank Is Not Facing # # then !*/
  case 0x45:  /*If Tank Is Facing # # Then !*/
          l=5;
          cond=(t->mem[SV_TankDir]==getdir(t->mem[SV_TankX],t->mem[SV_TankY],
                                           val(t,get1(t)),val(t,get1(t))))?
                TRUE:FALSE;
          break;

  case 0x40:  /*If # ? # Then !*/
          v1=val(t,get1(t));
          c=get1(t);
#ifdef DEBUG2
          tankhdr(t);
          fprintf(trcfil,"%s\n",conds[c]);
#endif
          v2=val(t,get1(t));
          switch (c)
          {
            case 0:cond=(v1==v2)?TRUE:FALSE;break;
            case 1:cond=(v1!=v2)?TRUE:FALSE;break;
            case 2:cond=(v1<v2)?TRUE:FALSE;break;
            case 3:cond=(v1>v2)?TRUE:FALSE;break;
            case 4:cond=(v1>=v2)?TRUE:FALSE;break;
            case 5:cond=(v1<=v2)?TRUE:FALSE;break;
            default : fail(t,"Illegal conditional");
          }
          l=6;
          break;

  case 0x42:  /*If # ? # + # Then !*/
          v1=val(t,get1(t));
          c=get1(t);
#ifdef DEBUG2
          tankhdr(t);
          fprintf(trcfil,"%s\n",conds[c]);
#endif 
          v2=val(t,get1(t))+val(t,get1(t));
          if (v2>100) v2=100;
          switch (c)
          {
            case 0:cond=(v1==v2)?TRUE:FALSE;break;
            case 1:cond=(v1!=v2)?TRUE:FALSE;break;
            case 2:cond=(v1<v2)?TRUE:FALSE;break;
            case 3:cond=(v1>v2)?TRUE:FALSE;break;
            case 4:cond=(v1>=v2)?TRUE:FALSE;break;
            case 5:cond=(v1<=v2)?TRUE:FALSE;break;
            default : fail(t,"Illegal conditional");
          }
          l=7;
          break;

  case 0x43:  /*If # ? # - # Then !*/
          v1=val(t,get1(t));
          c=get1(t);
#ifdef DEBUG2
          tankhdr(t);
          fprintf(trcfil,"%s\n",conds[c]);
#endif
          v2=val(t,get1(t))-val(t,get1(t));
          if (v2<0) v2=0;
          switch (c)
          {
            case 0:cond=(v1==v2)?TRUE:FALSE;break;
            case 1:cond=(v1!=v2)?TRUE:FALSE;break;
            case 2:cond=(v1<v2)?TRUE:FALSE;break;
            case 3:cond=(v1>v2)?TRUE:FALSE;break;
            case 4:cond=(v1>=v2)?TRUE:FALSE;break;
            case 5:cond=(v1<=v2)?TRUE:FALSE;break;
            default : fail(t,"Illegal conditional");
          }
          l=7;
          break;
  default: fail(t,"Unimplemented Instruction");return FALSE;
 }
 addr=get2(t);
 if (inv)
  cond=cond?FALSE:TRUE;
 if (cond)
 {
  if (addr&0x8000)
  {
   addr&=0x7FFF;
   t->System_Stack[(t->System_SP)--]=t->PC+l;
   t->PC=addr;
   next(0,0,t);
  }
  else
  {
   t->PC=addr;
   next(0,0,t);
  }
 }
 else
  next(0,l,t);
 return TRUE;
}

boolean f_Jam(int instr,Tank *t)
{
 int i;
 for (i=0;i<number_of_tanks;i++)
  if ((tanklist[i].locked)&&
      (tanklist[i].lastscannedx==t->mem[SV_TankX])&&
      (tanklist[i].lastscannedy==t->mem[SV_TankY]))
   tanklist[i].locked=FALSE;
 next(8,1,t);
 return TRUE; 
}

boolean f_Launch(int instr,Tank *t)
{
 fail(t,"Unimplemented Instruction");
 next(15,1,0);
 return FALSE;
}

boolean f_Lock(int instr,Tank *t)
{
 t->locked=TRUE;
 next(5,1,t);
 return TRUE;
}

boolean f_Lower(int instr,Tank *t)
{
 if ((t->specials&SP_SHIELD)&&(t->shield_up))
 {
  t->shield_up=FALSE;
  next(5,1,t);
  return TRUE;
 }
 else
 {
  next(0,1,t);
  return TRUE;
 }
}

boolean f_Move(int instr,Tank *t)
{
 int i,l,newx,newy;
 drawfuel(t,2);
 for (i=0;i<number_of_tanks;i++)
  if ((tanklist[i].locked)&&
      (tanklist[i].lastscannedx==t->mem[SV_TankX])&&
      (tanklist[i].lastscannedy==t->mem[SV_TankY]))
  {
   tanklist[i].lastscannedx=newx;
   tanklist[i].lastscannedy=newy;
   tanklist[i].mem[SV_EnemyX]=newx;
   tanklist[i].mem[SV_EnemyY]=newy;
  }
 t->obstruction=0;
 next(move_cycles(t),2,t);
 return TRUE;
}

boolean f_Raise(int instr,Tank *t)
{
 if ((t->specials&SP_SHIELD)&&(!(t->shield_up)))
 {
  t->shield_up=TRUE;
  next(10,1,t);
  return TRUE;
 }
 else
 {
  next(0,1,t);
  return TRUE;
 }
}

boolean f_Repair(int instr,Tank *t)
{
 int dvar;
 switch (instr)
 {
  case 0x51: dvar=SV_IntDamage;break;
  case 0x52: dvar=SV_ArmorDamage;break;
  case 0x53: dvar=SV_TreadDamage;break;
  case 0x54: dvar=SV_ScanDamage;break;
  case 0x55: dvar=SV_WeapDamage;break;
  default :   fail(t,"PC Haywire"); return FALSE;
 }
 if (dvar)
 {
  byte rep_amount=Max((rand()%31)+5,t->mem[dvar]);
  t->mem[dvar]-=rep_amount;
  next(60,1,t);
  return TRUE;
 }
 else
 {
  fail(t,"PC Haywire");
  return FALSE;
 }
}

boolean f_Return(int instr,Tank *t)
{
 if (t->System_SP==(TankStackSize-1))
  t->PC=0;
 else
  t->PC=t->System_Stack[++(t->System_SP)];
 next(0,0,t);
 return TRUE;
}

boolean f_Rotate(int instr,Tank *t)
{
 int l;
 int newdir;
 if (drawfuel(t,1))
 {
  switch(instr)
  {
   case 0x15:newdir=(t->mem[SV_ScanDir]+8-val(t,get1(t)))%8;
             l=2;
             break;
   case 0x16:newdir=(t->mem[SV_ScanDir]+val(t,get1(t)))%8;
             l=2;
             break;
   case 0x17:newdir=val(t,get1(t));
             l=2;
             break;
   case 0x38:
#ifdef DEBUG2
             vardmp(t,SV_TankX,FALSE);
             vardmp(t,SV_TankY,FALSE);
#endif
             newdir=getdir(t->mem[SV_TankX],t->mem[SV_TankY],
                           val(t,get1(t)),val(t,get1(t)));
             l=3;
             break;
   case 0x39:newdir=getdir(t->mem[SV_TankX],t->mem[SV_TankY],
                          t->mem[SV_EnemyX],t->mem[SV_EnemyY]);
             l=1;
             break;
   default   : fail(t,"PC Haywire"); return FALSE;
  }
  t->mem[SV_ScanDir]=newdir;
#ifdef DEBUG2
  vardmp(t,SV_ScanDir,TRUE);
#endif
  next(16,l,t);
 }
 return TRUE;
}

boolean f_Scan(int instr,Tank *t)
{
 drawfuel(t,1);
 fail(t,"Unimplemented Instruction");
 next(16,1,t);
 return FALSE;
}

boolean f_SelfDestruct(int instr,Tank *t)
{
 destroy(t);
 return FALSE;
}

boolean f_Switch(int instr,Tank *t)
{
 fail(t,"Unimplemented Instruction");
 next(1,1,t);
 return FALSE;
}

boolean f_Transmit(int instr,Tank *t)
{
 fail(t,"Unimplemented Instruction");
 next(1,1,t);
 return FALSE;
}

boolean f_Turn(int instr,Tank *t)
{
 int newdir=-1;
 int x,y,l;
 if (drawfuel(t,1))
 {
  switch(instr)
  {
   case 0x08:x=val(t,get1(t));y=val(t,get1(t));l=3;break;
   case 0x0B:x=t->mem[SV_EnemyHQX];y=t->mem[SV_EnemyHQY];l=1;break;
   case 0x0C:x=t->mem[SV_EnemyX];y=t->mem[SV_EnemyY];l=1;break;
   case 0x05:newdir=(t->mem[SV_TankDir]+8-val(t,get1(t)))%8;l=2;break;
   case 0x06:newdir=(t->mem[SV_TankDir]+val(t,get1(t)))%8;l=2;break;
   case 0x07:newdir=val(t,get1(t))%8;l=2;break;
   default :   fail(t,"PC Haywire"); return FALSE;
  }
  if (newdir==-1)
  {
#ifdef DEBUG2
   vardmp(t,SV_TankX,FALSE);
   vardmp(t,SV_TankY,FALSE);
#endif
   newdir=getdir(t->mem[SV_TankX],t->mem[SV_TankY],x,y);
  }
  t->mem[SV_TankDir]=newdir;
#ifdef DEBUG2
  vardmp(t,SV_TankDir,FALSE);
#endif
  next(16,l,t);
 }
 return TRUE;
}

boolean f_Unlock(int instr,Tank *t)
{
 t->locked=FALSE;
 next(5,1,t);
 return TRUE;
}

boolean (*(functab[]))()=
{
f_Return,f_Move,f_Move,f_Fire,f_SelfDestruct,f_Turn,
f_Turn,f_Turn,f_Turn,f_If,f_Detect,f_Turn,f_Turn,f_Scan,
f_If,f_If,f_If,f_If,f_If,f_If,f_Scan,f_Rotate,f_Rotate,f_Rotate,
f_Lock,f_Unlock,f_If,f_If,f_If,f_If,f_Fire,f_If,f_If,f_Jam,
f_If,f_Launch,f_Detect,f_Detect,f_Align,f_If,f_If,f_If,f_If,f_If,
f_If,f_If,f_If,f_If,f_If,f_Goto,f_Gosub,f_Return,f_assign,f_Fire,
f_assign,f_assign,f_Rotate,f_Rotate,f_Scan,f_If,f_If,f_Switch,f_Copy,
f_If,f_If,f_If,f_If,f_If,f_If,f_If,f_If,f_If,f_If,f_If,f_If,f_If,f_If,
f_Raise,f_Lower,f_If,f_Align,f_Repair,f_Repair,f_Repair,f_Repair,f_Repair,
f_Transmit,f_Switch,f_Clear,f_Get,f_Fire,f_Fire,f_Fire,f_If,f_If,f_If,
f_If,f_If,f_If,f_Fire,f_If,f_If,f_If,f_If,f_Get,f_Get,f_Beep,f_Break
};

void dosim()
{
 int i,actives=number_of_tanks;
 cycle=0;
 while(actives>1)
 {
#ifdef DEBUG
  fprintf(trcfil,"\nCurrent Cycle: %ld\n",cycle);
#ifndef TRCSTDERR
#ifndef SILENT
  fprintf(stderr,"*****Current Cycle: %ld\n",cycle);
#endif
#endif
#endif
  cycle++;
  for (i=0;i<number_of_tanks;i++)
   if (tanklist[i].status==active)
    if (tanklist[i].waitcnt)
      {
#ifdef DEBUG
	fprintf(trcfil,"[%ld]",cycle);
	tankhdr(&(tanklist[i]));
	fprintf(trcfil,"\tWaittime left: %d\n",tanklist[i].waitcnt);
#endif
	tanklist[i].waitcnt--;
      }
    else
    {
#ifdef DEBUG
     tankdmp(&tanklist[i]);
#endif
     tanklist[i].parmoffs=1;
#ifdef DEBUG
     fprintf(trcfil,"___________________\n");
     printinstr(&tanklist[i]);
     fprintf(trcfil,"___________________\n");
#endif
     if (tanklist[i].shield_up)
      drawfuel(&tanklist[i],1);
     functab[tanklist[i].mem[0x100+tanklist[i].PC]]
        (tanklist[i].mem[0x100+tanklist[i].PC],&tanklist[i]);
     if (tanklist[i].status==inactive)
      actives--;
     else
      if ((tanklist[i].waitcnt)&&(tanklist[i].specials&SP_ACCELERATOR))
       tanklist[i].waitcnt-=5;
    }
  if (actives>1)
   for (i=0;i<number_of_tanks;i++)
    if ((tanklist[i].status==active)&&
        (!tanklist[i].waitcnt)&&
        (tanklist[i].specials&SP_ACCELERATOR))
     {
#ifdef DEBUG
      fprintf(trcfil,"**(Second cycle for accelerator)\n");
      tankdmp(&tanklist[i]);
#endif     
      tanklist[i].parmoffs=1;
#ifdef DEBUG
      fprintf(trcfil,"___________________\n");
      printinstr(&tanklist[i]);
      fprintf(trcfil,"___________________\n");
#endif
     if (tanklist[i].shield_up)
      drawfuel(&tanklist[i],1);
      functab[tanklist[i].mem[0x100+tanklist[i].PC]]
         (tanklist[i].mem[0x100+tanklist[i].PC],&tanklist[i]);
      if (tanklist[i].status==inactive)
       actives--;
      else
       if ((tanklist[i].waitcnt)&&(tanklist[i].specials&SP_ACCELERATOR))
        tanklist[i].waitcnt-=5;
     }
 }
}

void main(int argc,char *argv[])
{
 int n,i;
#ifdef DEBUG
#ifndef TRCSTDERR
 trcfil=fopen("sim.trc","w");
#else
 trcfil=stderr;
#endif
#endif
 if (argc!=3)
 {
  fprintf(stderr,"Usage: SIM # <name>\n");
  exit(1);
 }
 sscanf(argv[1],"%d",&n);
 if (n<=0)
 {
  fprintf(stderr,"Illegal battle count %s\n",argv[1]);
  exit(1);
 }
 if (!readsim(argv[2]))
 {
  fprintf(stderr,"Failed to read simulation data\n");
  exit(1);
 }
 Init_Rand();
 for (i=0;i<n;i++)
 {
  place=number_of_tanks;
  Init();
  dosim();
  printstats();
 }
}
