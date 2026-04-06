/*
 * COMMAND.C - Bootstrap loader for OMEGA.PRG
 *
 * Reconstructed from COMMAND.PRG (Atari ST, TOS)
 * Original compiler: Alcyon C (DRI) with standard startup (CRUNTS1.S)
 *
 * This program prints "Loading...", invalidates memvalid to
 * force a cold reboot, then Pexec's OMEGA.PRG. On return it
 * locks the machine and asks the user to reboot.
 *
 * Build with Alcyon C / DRI assembler:
 *   as68 -l -u CRUNTS1.S
 *   c068 COMMAND.C COMMAND.I COMMAND.1 COMMAND.2 COMMAND.3 -f
 *   as68 -l -u COMMAND.S
 *   lo68 -s -o COMMAND.PRG CRUNTS1.O COMMAND.O
 */

#include <osbind.h>

/* --------------------------------------------------------
 * Global variables (DATA segment)
 * -------------------------------------------------------- */

/* Basepage pointer, set by startup code */
extern long _basepage;

/* End-of-BSS pointer, set by startup code */
extern long _endgbl;

/* --------------------------------------------------------
 * EndExt - return pointer just past end of program's BSS
 * -------------------------------------------------------- */
long EndExt()
{
    return _endgbl;
}

/* --------------------------------------------------------
 * doset - clear memvalid to force cold reboot
 *
 * Called via Supexec, runs in supervisor mode.
 * Address 0x420 is the TOS 'memvalid' system variable.
 * Clearing it invalidates the memory configuration so
 * TOS performs a full cold boot on the next reset.
 * -------------------------------------------------------- */
void doset()
{
    *((long *)0x420L) = 0L;
}

/* --------------------------------------------------------
 * PTPut - output a character via GEMDOS Cconout (trap #1)
 *
 * Converts '\n' to '\r\n' for the console.
 * -------------------------------------------------------- */
void PTPut(ch)
char ch;
{
    if (ch == '\n')
        Cconout('\r');
    Cconout(ch);
}

/* --------------------------------------------------------
 * puts - print a null-terminated string
 * -------------------------------------------------------- */
void puts(sp)
char *sp;
{
    while (*sp)
        PTPut(*sp++);
}

/* --------------------------------------------------------
 * putchar - output a single character (calls PTPut)
 * -------------------------------------------------------- */
void putchar(ch)
char ch;
{
    PTPut(ch);
}

/* --------------------------------------------------------
 * Load - shrink TPA and Pexec the target program
 *
 * Parameters:
 *   endadr   - address just past end of this program + stack
 *   filename - path to the program to execute
 *
 * The recursive call at the top grows the stack to 'endadr'
 * so that Mshrink keeps enough memory for the loader's own
 * stack usage.
 * -------------------------------------------------------- */
void Load(endadr, filename)
long endadr;
char *filename;
{
    long dummy[8];  /* local buffer to grow stack frame */

    /* Grow the stack if SP hasn't reached endadr yet.
     * This ensures Mshrink keeps enough memory for our stack. */
    if ((long)&endadr > endadr)
        Load(endadr, filename);

    /* Release unused TPA memory above our program */
    if (Mshrink(0, _basepage, endadr - _basepage) < 0) {
        puts("Can't free memory\n");
        return;
    }

    /* Load and execute OMEGA.PRG */
    if (Pexec(0, filename, " ", *((long *)(_basepage + 0x2c))) >= 0) {
        /* Child returned successfully - lock the machine */
        puts("\033H\033JPlease re-boot your system.");
        for (;;)
            ;   /* infinite loop - requires hard reboot */
    }

    puts("Unable to exec\n");
}

/* --------------------------------------------------------
 * main - entry point from C startup
 *
 * Prints a loading message, sets up a reset handler that
 * invalidates memvalid, then launches OMEGA.PRG.
 * -------------------------------------------------------- */
void main()
{
    puts("Loading...\n");

    /* Install doset as the reset handler via XBIOS Supexec.
     * Trap #14, function 0x26 = Supexec(doset).
     * This runs doset() in supervisor mode, clearing memvalid. */
    Supexec(doset);

    Load(EndExt() + 0x100L, "OMEGA.PRG");
}
