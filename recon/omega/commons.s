*
* COMMONS.S - OMEGA.PRG's commons, the tail of its bss: 0x38eb2..0x3aff0.
*
* Not a reconstruction of any Origin file: a layout.  OMEGA.PRG's bss is
* each source file's own bss, file by file in link order (0x36488..0x38eb2),
* followed by the commons -- every global that a C file defined without an
* initialiser, which c068 wrote as .comm and link68 allocated (asgncomn)
* after all the modules' own bss.  link68 lays the commons out in the order
* of its hash table, and that order follows from Origin's own names, which
* are lost; so the order cannot be recreated by choosing names.  This module
* lays them out explicitly instead.  It is linked after every other module,
* so its bss is the last, and each global defined here absorbs the .comm of
* the same name in the other objects -- ldiv.s's and lrem.s's
* `comm _ldivr,4' among them.  No other module may define these names.
*
* Why assembly and not a C file compiled with c068 -G:
*  - c068 rounds every definition to a word (WALIGN), but eight of these
*    names sit at odd addresses (cybpart, cybpass, othname, tkteams, strty,
*    strtx, tkranks, simflip);
*  - two addresses carry two of the tree's names each (simcpu/numtank at
*    0x38f90, simstat/stalltm at 0x392aa), and C cannot define an alias.
* Both come from the same cause: the tree names fields inside what were
* single commons in the original.  Every original common had an even size
* (c068 rounded it), and each block below is one plausible such common, with
* its interior names as extra labels:
*    0x38f66  32 bytes  the prototype design: cybname, cybpart, cybspcl,
*                       cybpass (edcmds.c clears the 32 bytes at once)
*    0x38f90 272 bytes  simcpu, the simulation image rdsim.c reads whole;
*                       numtank ... tkranks are its fields
*    0x392aa  48 bytes  simstat, the status record rdstat.c reads whole
*                       (batlset.c's struct sstat); stalltm ... poscol are
*                       its fields
* A lone BYTE takes two bytes here, as its common did.
*
* Bytes no module names: 0x390a8, 0x390b6, 0x390d2, 0x390de, 0x3922e and
* 0x39274, two bytes each.  No object in the tree, C or assembly, refers to
* them.  They are left unlabelled.
*
* Types, as the tree's EXTERN declarations give them, are in the comments.
* butbuf (0x3afd8) is butgetwd.c's name, ldivr (0x390be) Alcyon's.
*
	globl	_simname
	globl	_lastval
	globl	_omapx
	globl	_simrun
	globl	_mapx
	globl	_simstep
	globl	_clipbot
	globl	_sndslot
	globl	_cybname
	globl	_cybpart
	globl	_cybspcl
	globl	_cybpass
	globl	_cliplft
	globl	_butthen
	globl	_ismono
	globl	_edcmd
	globl	_prtkind
	globl	_simcpu
	globl	_numtank
	globl	_numbatl
	globl	_tanknam
	globl	_othname
	globl	_tkteams
	globl	_fldname
	globl	_strty
	globl	_strtx
	globl	_tkranks
	globl	_idleptr
	globl	_symtab
	globl	_butdata
	globl	_pcend
	globl	_mempool
	globl	_butbrch
	globl	_edchg
	globl	_nxtscr
	globl	_ldivr
	globl	_rseed
	globl	_curlist
	globl	_cursel
	globl	_scantbl
	globl	_linewds
	globl	_hdmode
	globl	_mapy
	globl	_dlgbase
	globl	_curtank
	globl	_nbattle
	globl	_savpage
	globl	_currow
	globl	_tlbhdr
	globl	_batlcur
	globl	_clickon
	globl	_synbuf
	globl	_synidx
	globl	_batltot
	globl	_curcol
	globl	_cliptop
	globl	_nsyndat
	globl	_varofs
	globl	_varend
	globl	_planecnt
	globl	_nplanes
	globl	_tnkptr
	globl	_tnkend
	globl	_scrdraw
	globl	_numvar
	globl	_optword
	globl	_simmode
	globl	_butwid
	globl	_syntype
	globl	_synarg
	globl	_titlbuf
	globl	_synptr
	globl	_iscolor
	globl	_cliprgt
	globl	_simstat
	globl	_stalltm
	globl	_tmlive
	globl	_numlive
	globl	_delrow
	globl	_delcol
	globl	_simkey
	globl	_simflip
	globl	_posrow
	globl	_poscol
	globl	_numlbl
	globl	_toffset
	globl	_omapy
	globl	_gCurLbl
	globl	_varpage
	globl	_fldmap
	globl	_varmap
	globl	_drawadr
	globl	_uidfile
	globl	_scralt
	globl	_butbuf
	globl	_pcbase

	bss
_simname:
	ds.b	82		* 0x38eb2  BYTE simname[82]
_lastval:
	ds.b	18		* 0x38f04  BYTE lastval[18]
_omapx:
	ds.b	2		* 0x38f16  WORD omapx
_simrun:
	ds.b	2		* 0x38f18  BYTE simrun
_mapx:
	ds.b	2		* 0x38f1a  WORD mapx
_simstep:
	ds.b	2		* 0x38f1c  BYTE simstep
_clipbot:
	ds.b	2		* 0x38f1e  WORD clipbot
_sndslot:
	ds.b	70		* 0x38f20  SNDSLOT sndslot[5], 14 bytes each

_cybname:
	ds.b	9		* 0x38f66  BYTE cybname[9]
_cybpart:
	ds.b	5		* 0x38f6f  BYTE cybpart[5]
_cybspcl:
	ds.b	9		* 0x38f74  BYTE cybspcl[9]
_cybpass:
	ds.b	9		* 0x38f7d  BYTE cybpass[9]

_cliplft:
	ds.b	2		* 0x38f86  WORD cliplft
_butthen:
	ds.b	2		* 0x38f88  BYTE butthen
_ismono:
	ds.b	2		* 0x38f8a  BYTE ismono
_edcmd:
	ds.b	2		* 0x38f8c  BYTE edcmd
_prtkind:
	ds.b	2		* 0x38f8e  WORD prtkind

_simcpu:			* 0x38f90  BYTE simcpu[272]
_numtank:
	ds.b	2		* 0x38f90  BYTE numtank
_numbatl:
	ds.b	2		* 0x38f92  BYTE numbatl
_tanknam:
	ds.b	9		* 0x38f94  BYTE tanknam[][9], [0] the primary
_othname:
	ds.b	126		* 0x38f9d  BYTE othname[14][9], tanknam[1..14]
_tkteams:
	ds.b	15		* 0x3901b  BYTE tkteams[15]
_fldname:
	ds.b	9		* 0x3902a  BYTE fldname[9]
_strty:
	ds.b	2		* 0x39033  BYTE strty[2]
_strtx:
	ds.b	2		* 0x39035  BYTE strtx[2]
_tkranks:
	ds.b	105		* 0x39037  BYTE tkranks[15][7]

_idleptr:
	ds.b	4		* 0x390a0  LONG idleptr
_symtab:
	ds.b	4		* 0x390a4  BYTE *symtab
	ds.b	2		* 0x390a8  no name
_butdata:
	ds.b	4		* 0x390aa  BYTE *butdata
_pcend:
	ds.b	4		* 0x390ae  BYTE *pcend
_mempool:
	ds.b	4		* 0x390b2  LONG mempool
	ds.b	2		* 0x390b6  no name
_butbrch:
	ds.b	2		* 0x390b8  BYTE butbrch
_edchg:
	ds.b	2		* 0x390ba  BYTE edchg
_nxtscr:
	ds.b	2		* 0x390bc  WORD nxtscr
_ldivr:
	ds.b	4		* 0x390be  LONG ldivr, ldiv's remainder
_rseed:
	ds.b	4		* 0x390c2  LONG rseed
_curlist:
	ds.b	2		* 0x390c6  WORD curlist
_cursel:
	ds.b	2		* 0x390c8  WORD cursel
_scantbl:
	ds.b	4		* 0x390ca  BYTE *scantbl
_linewds:
	ds.b	2		* 0x390ce  UWORD linewds
_hdmode:
	ds.b	2		* 0x390d0  BYTE hdmode
	ds.b	2		* 0x390d2  no name
_mapy:
	ds.b	2		* 0x390d4  WORD mapy
_dlgbase:
	ds.b	4		* 0x390d6  struct dlgitem *dlgbase
_curtank:
	ds.b	2		* 0x390da  BYTE curtank
_nbattle:
	ds.b	2		* 0x390dc  WORD nbattle
	ds.b	2		* 0x390de  no name
_savpage:
	ds.b	2		* 0x390e0  WORD savpage
_currow:
	ds.b	2		* 0x390e2  BYTE currow
_tlbhdr:
	ds.b	80		* 0x390e4  TLBHDR tlbhdr[8], 10 bytes each
_batlcur:
	ds.b	2		* 0x39134  WORD batlcur
_clickon:
	ds.b	2		* 0x39136  BYTE clickon
_synbuf:
	ds.b	4		* 0x39138  UBYTE *synbuf
_synidx:
	ds.b	4		* 0x3913c  WORD *synidx
_batltot:
	ds.b	2		* 0x39140  WORD batltot
_curcol:
	ds.b	2		* 0x39142  BYTE curcol
_cliptop:
	ds.b	2		* 0x39144  WORD cliptop
_nsyndat:
	ds.b	4		* 0x39146  BYTE *nsyndat
_varofs:
	ds.b	2		* 0x3914a  WORD varofs[]
_varend:
	ds.b	222		* 0x3914c  WORD varend[], varofs[1..111]
_planecnt:
	ds.b	2		* 0x3922a  WORD planecnt
_nplanes:
	ds.b	2		* 0x3922c  UWORD nplanes
	ds.b	2		* 0x3922e  no name
_tnkptr:
	ds.b	4		* 0x39230  struct tnkrec *tnkptr[]
_tnkend:
	ds.b	60		* 0x39234  struct tnkrec *tnkend[], tnkptr[1..15]
_scrdraw:
	ds.b	4		* 0x39270  LONG scrdraw
	ds.b	2		* 0x39274  no name
_numvar:
	ds.b	2		* 0x39276  BYTE numvar
_optword:
	ds.b	2		* 0x39278  WORD optword
_simmode:
	ds.b	2		* 0x3927a  WORD simmode
_butwid:
	ds.b	2		* 0x3927c  WORD butwid
_syntype:
	ds.b	2		* 0x3927e  WORD syntype
_synarg:
	ds.b	2		* 0x39280  WORD synarg
_titlbuf:
	ds.b	32		* 0x39282  BYTE titlbuf[32]
_synptr:
	ds.b	4		* 0x392a2  BYTE *synptr
_iscolor:
	ds.b	2		* 0x392a6  BYTE iscolor
_cliprgt:
	ds.b	2		* 0x392a8  WORD cliprgt

_simstat:			* 0x392aa  BYTE simstat[48]
_stalltm:
	ds.b	2		* 0x392aa  WORD stalltm
_tmlive:
	ds.b	6		* 0x392ac  WORD tmlive[3]
_numlive:
	ds.b	2		* 0x392b2  WORD numlive
_delrow:
	ds.b	2		* 0x392b4  WORD delrow
_delcol:
	ds.b	2		* 0x392b6  WORD delcol
_simkey:
	ds.b	1		* 0x392b8  BYTE simkey
_simflip:
	ds.b	1		* 0x392b9  BYTE simflip
_posrow:
	ds.b	16		* 0x392ba  BYTE posrow[16]
_poscol:
	ds.b	16		* 0x392ca  BYTE poscol[16]

_numlbl:
	ds.b	2		* 0x392da  BYTE numlbl
_toffset:
	ds.b	3104		* 0x392dc  LONG toffset[8][97]
_omapy:
	ds.b	2		* 0x39efc  WORD omapy
_gCurLbl:
	ds.b	14		* 0x39efe  BYTE gCurLbl[14]
_varpage:
	ds.b	2		* 0x39f0c  WORD varpage
_fldmap:
	ds.b	4096		* 0x39f0e  BYTE fldmap[64][64]
_varmap:
	ds.b	114		* 0x3af0e  BYTE varmap[114]
_drawadr:
	ds.b	4		* 0x3af80  LONG drawadr
_uidfile:
	ds.b	80		* 0x3af84  BYTE uidfile[80]
_scralt:
	ds.b	4		* 0x3afd4  LONG scralt
_butbuf:
	ds.b	20		* 0x3afd8  BYTE butbuf[20]
_pcbase:
	ds.b	4		* 0x3afec  BYTE *pcbase
