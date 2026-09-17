/*
 * TOKENS.H - the OCPL parser's token numbers.
 *
 * A word of a program is its index into txtres.c's cmdtab[], which lists
 * the 171 words in sorted order (bsrchcm() searches it).  A token is a word
 * number or a name number with its class in the high byte, TC_ below.  The
 * syntax files use the byte values above the words for the argument kinds
 * and the table's structure, SY_ below.
 */
#ifndef TOKENS_H
#define TOKENS_H

#define W_TAB			0	/* tab */
#define W_PLUS			1	/* + */
#define W_MINUS			2	/* - */
#define W_LT			3	/* < */
#define W_LE			4	/* <= */
#define W_NE			5	/* <> */
#define W_EQ			6	/* = */
#define W_GT			7	/* > */
#define W_GE			8	/* >= */
#define W_A			9	/* A */
#define W_ACTIVE		10	/* ACTIVE */
#define W_ALIGN			11	/* ALIGN */
#define W_ALIGNED		12	/* ALIGNED */
#define W_ALIGNMENT		13	/* ALIGNMENT */
#define W_ALLY			14	/* ALLY */
#define W_ALLYCODE		15	/* ALLYCODE */
#define W_ALLYDIR		16	/* ALLYDIR */
#define W_ALLYDIST		17	/* ALLYDIST */
#define W_ALLYENEMYDIR		18	/* ALLYENEMYDIR */
#define W_ALLYENEMYDIST		19	/* ALLYENEMYDIST */
#define W_ALLYENEMYX		20	/* ALLYENEMYX */
#define W_ALLYENEMYY		21	/* ALLYENEMYY */
#define W_ALLYHQX		22	/* ALLYHQX */
#define W_ALLYHQY		23	/* ALLYHQY */
#define W_ALLYNUM		24	/* ALLYNUM */
#define W_ALLYX			25	/* ALLYX */
#define W_ALLYY			26	/* ALLYY */
#define W_ANGLE			27	/* ANGLE */
#define W_ARE			28	/* ARE */
#define W_ARMOR			29	/* ARMOR */
#define W_ARMORDAMAGE		30	/* ARMORDAMAGE */
#define W_AT			31	/* AT */
#define W_AVAILABLE		32	/* AVAILABLE */
#define W_BACKWARD		33	/* BACKWARD */
#define W_BEEP			34	/* BEEP */
#define W_BEING			35	/* BEING */
#define W_BEYOND		36	/* BEYOND */
#define W_BRANCH		37	/* BRANCH */
#define W_BREAK			38	/* BREAK */
#define W_CLEAR			39	/* CLEAR */
#define W_CLOSEST		40	/* CLOSEST */
#define W_CODE			41	/* CODE */
#define W_COMMLINK		42	/* COMMLINK */
#define W_CONDITIONAL		43	/* CONDITIONAL */
#define W_COORDINATES		44	/* COORDINATES */
#define W_COPY			45	/* COPY */
#define W_COPYCODE		46	/* COPYCODE */
#define W_COPYDIR		47	/* COPYDIR */
#define W_COPYDIST		48	/* COPYDIST */
#define W_COPYENEMYDIR		49	/* COPYENEMYDIR */
#define W_COPYENEMYDIST		50	/* COPYENEMYDIST */
#define W_COPYENEMYX		51	/* COPYENEMYX */
#define W_COPYENEMYY		52	/* COPYENEMYY */
#define W_COPYNUM		53	/* COPYNUM */
#define W_COPYX			54	/* COPYX */
#define W_COPYY			55	/* COPYY */
#define W_DATA			56	/* DATA */
#define W_DEFENSE		57	/* DEFENSE */
#define W_DESTRUCT		58	/* DESTRUCT */
#define W_DETECT		59	/* DETECT */
#define W_DIRECTION		60	/* DIRECTION */
#define W_DISTANCE		61	/* DISTANCE */
#define W_DO			62	/* DO */
#define W_DOWN			63	/* DOWN */
#define W_EMPTY			64	/* EMPTY */
#define W_ENEMY			65	/* ENEMY */
#define W_ENEMYDIST		66	/* ENEMYDIST */
#define W_ENEMYHQDIST		67	/* ENEMYHQDIST */
#define W_ENEMYHQX		68	/* ENEMYHQX */
#define W_ENEMYHQY		69	/* ENEMYHQY */
#define W_ENEMYX		70	/* ENEMYX */
#define W_ENEMYY		71	/* ENEMYY */
#define W_ENTER			72	/* ENTER */
#define W_FACE			73	/* FACE */
#define W_FACING		74	/* FACING */
#define W_FIRE			75	/* FIRE */
#define W_FOR			76	/* FOR */
#define W_FORWARD		77	/* FORWARD */
#define W_FOUND			78	/* FOUND */
#define W_FROM			79	/* FROM */
#define W_FUEL			80	/* FUEL */
#define W_FUELLEVEL		81	/* FUELLEVEL */
#define W_FUNCTIONAL		82	/* FUNCTIONAL */
#define W_GET			83	/* GET */
#define W_GOSUB			84	/* GOSUB */
#define W_GOTO			85	/* GOTO */
#define W_HQ			86	/* HQ */
#define W_IF			87	/* IF */
#define W_INACTIVE		88	/* INACTIVE */
#define W_INCLUDE		89	/* INCLUDE */
#define W_INTDAMAGE		90	/* INTDAMAGE */
#define W_INTERNAL		91	/* INTERNAL */
#define W_IS			92	/* IS */
#define W_JAM			93	/* JAM */
#define W_KEY			94	/* KEY */
#define W_KIT			95	/* KIT */
#define W_KITSLEFT		96	/* KITSLEFT */
#define W_LABEL			97	/* LABEL */
#define W_LAST			98	/* LAST */
#define W_LAUNCH		99	/* LAUNCH */
#define W_LEFT			100	/* LEFT */
#define W_LOCK			101	/* LOCK */
#define W_LOCKED		102	/* LOCKED */
#define W_LOWER			103	/* LOWER */
#define W_MOVE			104	/* MOVE */
#define W_MOVEMENT		105	/* MOVEMENT */
#define W_NOT			106	/* NOT */
#define W_OBJDIST		107	/* OBJDIST */
#define W_OBJECT		108	/* OBJECT */
#define W_OBJTYPE		109	/* OBJTYPE */
#define W_OBJX			110	/* OBJX */
#define W_OBJY			111	/* OBJY */
#define W_OBSTACLEDIST		112	/* OBSTACLEDIST */
#define W_OBSTACLETYPE		113	/* OBSTACLETYPE */
#define W_OBSTACLEX		114	/* OBSTACLEX */
#define W_OBSTACLEY		115	/* OBSTACLEY */
#define W_OBSTRUCTED		116	/* OBSTRUCTED */
#define W_OBSTRUCTION		117	/* OBSTRUCTION */
#define W_OFF			118	/* OFF */
#define W_ON			119	/* ON */
#define W_PRESSED		120	/* PRESSED */
#define W_RAISE			121	/* RAISE */
#define W_RANDOM		122	/* RANDOM */
#define W_RANDOMNUM		123	/* RANDOMNUM */
#define W_RANGE			124	/* RANGE */
#define W_REMAINING		125	/* REMAINING */
#define W_REMOTE		126	/* REMOTE */
#define W_REMOTESLEFT		127	/* REMOTESLEFT */
#define W_REPAIR		128	/* REPAIR */
#define W_RESULT		129	/* RESULT */
#define W_RESUME		130	/* RESUME */
#define W_RETURN		131	/* RETURN */
#define W_RIGHT			132	/* RIGHT */
#define W_ROTATE		133	/* ROTATE */
#define W_SCAN			134	/* SCAN */
#define W_SCANDAMAGE		135	/* SCANDAMAGE */
#define W_SCANDIR		136	/* SCANDIR */
#define W_SCANNED		137	/* SCANNED */
#define W_SCANNER		138	/* SCANNER */
#define W_SEARCH		139	/* SEARCH */
#define W_SELF			140	/* SELF */
#define W_SHIELD		141	/* SHIELD */
#define W_SIGNAL		142	/* SIGNAL */
#define W_SPECIAL		143	/* SPECIAL */
#define W_SWITCH		144	/* SWITCH */
#define W_TANK			145	/* TANK */
#define W_TANKDIR		146	/* TANKDIR */
#define W_TANKNUM		147	/* TANKNUM */
#define W_TANKX			148	/* TANKX */
#define W_TANKY			149	/* TANKY */
#define W_TEAM			150	/* TEAM */
#define W_THE			151	/* THE */
#define W_THEN			152	/* THEN */
#define W_TO			153	/* TO */
#define W_TRANSMIT		154	/* TRANSMIT */
#define W_TREADDAMAGE		155	/* TREADDAMAGE */
#define W_TREADS		156	/* TREADS */
#define W_TURN			157	/* TURN */
#define W_UNAVAILABLE		158	/* UNAVAILABLE */
#define W_UNLOCK		159	/* UNLOCK */
#define W_UNLOCKED		160	/* UNLOCKED */
#define W_UP			161	/* UP */
#define W_USER			162	/* USER */
#define W_VAR			163	/* VAR */
#define W_WAS			164	/* WAS */
#define W_WEAPDAMAGE		165	/* WEAPDAMAGE */
#define W_WEAPON		166	/* WEAPON */
#define W_WITH			167	/* WITH */
#define W_WITHIN		168	/* WITHIN */
#define W_XY			169	/* XY */
#define W_XYDIST		170	/* XYDIST */

#define NTOKEN			171	/* cmdtab[]'s words; cmdtab[NTOKEN] is 0L */
#define NCMDWORD		104	/* gcmdlst[]: the words that are not variables */

/*
 * Syntax bytes (SYNTAX.DAT, NEW_SYN.DAT, BUTTONS.DAT).  A syntax entry is a
 * run of two-byte pairs: a word or one of these, and what follows it.
 */
#define SY_OPTIONAL		0xab	/* the next word is optional */
#define SY_CONST8		0xac	/* a value below 8, a direction */
#define SY_CONST64		0xad	/* a value below 64, a field coordinate */
#define SY_LABEL		0xaf	/* a label */
#define SY_VARNUM		0xb0	/* a variable or a number */
#define SY_ASSIGN		0xb1	/* a variable that can be assigned */
#define SY_VAR			0xb2	/* a variable */
#define SY_COND			0xb3	/* a comparison, = <> < > >= <= */
#define SY_KEY			0xb4	/* a key */
#define SY_THENLAB		0xb5	/* THEN and a label: BRANCH TO, GOTO, DO */
#define SY_NOMATCH		0xeb	/* psynfnd(): no alternative fits */
#define SY_XYPAIR		0xec	/* an x,y pair of values below 64 */
#define SY_END			0xed	/* the statement may end here */
#define SY_PCODE		0xee	/* the statement is complete: its opcode follows */
#define SY_OPTSKIP		0xfa	/* an optional word; if absent, skip the next pair */

/*
 * Token classes, the high byte of a token.
 */
#define TC_WORD			0x0000	/* a cmdtab word */
#define TC_SYSVAR		0x2000	/* a system variable's word */
#define TC_LABDEF		0x4000	/* a label defined at the start of a line */
#define TC_NAME			0x8000	/* a label or user variable, by symtab entry */
#define TC_VALUE		0xb000	/* a number, or a one-letter name with bit 7 set */

#endif
