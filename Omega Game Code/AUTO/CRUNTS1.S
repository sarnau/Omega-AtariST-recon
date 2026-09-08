*
* CRUNTS1.S - C Runtime Startup used by OMEGA.PRG and COMMAND.PRG
*
* Reconstructed from COMMAND.PRG (Atari ST), which still carries its
* DRI-format symbol table.  The same startup appears byte-for-byte at the
* head of OMEGA.PRG (only the data addresses differ after relocation).
*
* Toolchain: Alcyon C (Digital Research, Atari ST Developer's Kit) with the
* optimize (c368) peephole pass, as68, link68/lo68.  See ../COMPILER.md for
* the evidence.
*
* NOTE: this is NOT the developer kit's stock apstart.s.  Origin wrote their
* own startup: it clears BSS (apstart.s does not), and it does NOT call
* Mshrink and does NOT build argc/argv (apstart.s does call Mshrink).
*
* What it does:
*   1. Saves the basepage pointer to __PSPVal
*   2. Clears BSS and records its end in __endgbl
*   3. Reads the command-line length byte at basepage+$80
*   4. Calls __main(char *cmdtail, int len)
*      -- in COMMAND.PRG, __main ignores both arguments and just calls _main()
*   5. Falls into dead code (see the comment at .exit below); real programs
*      terminate via Pterm (GEMDOS $4C)
*

        .globl  __start
        .globl  __main
        .globl  __PSPVal
        .globl  __endgbl
        .globl  _trap
        .globl  _trap13
        .globl  _trap14
        .globl  __initar

*---------------------------------------------------------------
* _start: Entry point. TOS passes basepage pointer on stack.
*---------------------------------------------------------------
__start:
        movea.l 4(SP),A0        * A0 = basepage pointer
        move.l  A0,__PSPVal     * save basepage globally
        movea.l $18(A0),A1      * A1 = p_bbase (BSS start)
        move.l  $1C(A0),D0      * D0 = p_blen (BSS length)
        asr.l   #1,D0           * convert to word count
        beq.w   .nobss          * skip if no BSS
        subq.l  #1,D0           * adjust for dbf loop
.clrbss:
        clr.w   (A1)+           * clear a word of BSS
        dbf     D0,.clrbss
.nobss:
        move.l  A1,__endgbl     * save end-of-BSS pointer

        * Parse command line from basepage+$80
        lea     $80(A0),A2      * A2 = p_cmdlin
        move.b  (A2)+,D0        * D0 = command line length byte
        andi.w  #$FF,D0         * zero-extend to word
        move.w  D0,-(SP)        * push length as an int (16-bit)
        move.l  A2,-(SP)        * push pointer to the command tail
        suba.l  A6,A6           * null frame pointer
        jsr     __main          * __main(char *cmdtail, int len)

*---------------------------------------------------------------
* .exit: DEAD CODE.
*
* __main never returns; programs exit through Pterm (GEMDOS $4C).
* "moveq #0,D0 / trap #2" is the CP/M-68K BDOS "system reset" convention
* inherited from DRI's runtime -- on TOS, trap #2 is AES/VDI, so this would
* not terminate cleanly.  The following "unlk A6" with A6 = 0 confirms the
* sequence is unreachable.  Kept here because it is present in the binary.
*---------------------------------------------------------------
.exit:
        moveq   #0,D0
        trap    #2

        unlk    A6
        rts

*---------------------------------------------------------------
* _trap: GEMDOS trap #1 wrapper
*
* Same (non-reentrant) idiom as the developer kit's own osbind.o, which
* names its entries _gemdos/_bios/_xbios and its global "saveret".
*
* Pops return address, issues trap #1, restores return address.
* Caller pushes function number and parameters on stack before
* calling, e.g.: move.w #$4A,-(SP) / jsr _trap
*---------------------------------------------------------------
_trap:
        move.l  (SP)+,_save_ssp
        trap    #1
        move.l  _save_ssp,-(SP)
        rts

*---------------------------------------------------------------
* _trap13: BIOS trap #13 wrapper
*---------------------------------------------------------------
_trap13:
        move.l  (SP)+,_save_ssp
        trap    #13
        move.l  _save_ssp,-(SP)
        rts

*---------------------------------------------------------------
* _trap14: XBIOS trap #14 wrapper
*---------------------------------------------------------------
_trap14:
        move.l  (SP)+,_save_ssp
        trap    #14
        move.l  _save_ssp,-(SP)
        rts

*---------------------------------------------------------------
* __initar: empty stub (a bare RTS).
*
* In COMMAND.PRG this symbol sits at $EA, between _main ($A6) and _Load
* ($EC) -- i.e. inside the C module, not in this assembly file.  It is kept
* here only so this file assembles standalone.  If you reconstruct it on the
* C side as "__initar() {}", delete it here to avoid a duplicate symbol.
*---------------------------------------------------------------
__initar:
        rts

*---------------------------------------------------------------
* DATA segment
*
* Layout confirmed against both binaries: _save_ssp at data+0,
* __PSPVal at data+4, __endgbl at data+8.
*---------------------------------------------------------------
        .data

_save_ssp:
        .dc.l   0               * saved return address for trap wrappers
__PSPVal:
        .dc.l   0               * basepage pointer
__endgbl:
        .dc.l   0               * end of BSS pointer

        .end
