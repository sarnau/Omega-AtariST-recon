# 1 "command.c"
 
 
 
 
 
 
  
 
extern long _PSPVal;			  
extern long _endgbl;			  
 
long EndExt() 
{ 
	return (_endgbl); 
} 
 
_main() 
{ 
	main(); 
} 
 
doset() 
{ 
	*((long *)0x420L) = 0L; 
} 
 
main() 
{ 
	puts("Loading...\n"); 
	trap14(38, doset); 
	Load(EndExt() + 0x100L, "OMEGA.PRG"); 
} 
 
_initar() 
{ 
} 
 
Load(endadr, filename) 
long endadr; 
char *filename; 
{ 
	if ((long)&endadr > endadr) 
		Load(endadr, filename); 
	if (trap(74, 0, _PSPVal, endadr - _PSPVal) < 0L) { 
		puts("Can't free memory\n"); 
		return (0); 
	} 
	if (trap(75, 0, filename, " ", ((long *)_PSPVal)[11]) < 0L) { 
		puts("Unable to exec\n"); 
		return (0); 
	} 
	puts("\033H\033JPlease re-boot your system."); 
	for (;;) 
		; 
	trap(76, 0); 
} 
 
PTPut(ch) 
char ch; 
{ 
	if (ch == '\n') 
		trap(2, '\r'); 
	trap(2, ch); 
} 
 
puts(sp) 
char *sp; 
{ 
	while (*sp) { 
		PTPut(*sp); 
		sp++; 
	} 
} 
 
putchar(ch) 
char ch; 
{ 
	PTPut(ch); 
} 
