*
* INITAR.S - the initializer-array hook.
*
* In the original this is a bare rts at $ea, between _main and _Load.  No C
* function compiles to that: c168 always emits a frame, so an empty function
* comes out as link/unlk/rts.  It is therefore hand-written, and being its own
* module is also what places it between the two C modules.
*
	.globl	__initar

	.text
__initar:
	rts

	.end
