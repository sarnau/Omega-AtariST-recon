*
* CRUNTS1.S - C Runtime Startup for Alcyon C / DRI
*
* Reconstructed from COMMAND.PRG (Atari ST)
* This is the standard DRI C startup (_start) that:
*   1. Saves the basepage pointer
*   2. Clears BSS
*   3. Parses the command line length byte
*   4. Calls __main(argc, argv) which calls _main()
*   5. Exits via Pterm0 (trap #2)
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

        * Parse command line from basepage+0x80
        lea     $80(A0),A2      * A2 = p_cmdlin
        move.b  (A2)+,D0        * D0 = command line length byte
        andi.w  #$FF,D0         * zero-extend to word
        move.w  D0,-(SP)        * push argc (length as count)
        move.l  A2,-(SP)        * push argv (pointer to cmd string)
        suba.l  A6,A6           * clear frame pointer
        jsr     __main          * call __main(argc, argv)

        * Exit to TOS
        moveq   #0,D0
        trap    #2              * Pterm0 - terminate process

        unlk    A6              * (never reached)
        rts

*---------------------------------------------------------------
* _trap: GEMDOS trap #1 wrapper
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
* __initar: Dummy initializer array terminator (RTS only)
*---------------------------------------------------------------
__initar:
        rts

*---------------------------------------------------------------
* DATA segment
*---------------------------------------------------------------
        .data

_save_ssp:
        .dc.l   0               * saved return address for trap wrappers
__PSPVal:
        .dc.l   0               * basepage pointer
__endgbl:
        .dc.l   0               * end of BSS pointer

        .end
