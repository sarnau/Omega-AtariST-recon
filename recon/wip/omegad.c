#include "portab.h"

EXTERN VOID sysinit();			/* 0x156ba */
EXTERN VOID ldfont();			/* 0x29120 */
EXTERN BYTE *alloc();			/* 0x2f940 */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN VOID grpinit();			/* 0x15e06 */
EXTERN VOID dlginit();			/* 0x0d168 */
EXTERN VOID opening();			/* 0x28da8 */
EXTERN VOID Tsetmap();			/* 0x15fe6 */
EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID TPallette();			/* 0x17a80 */
EXTERN VOID sndload();			/* 0x283aa */
EXTERN VOID fileproc();			/* 0x2cc86 */
EXTERN BOOLEAN fileio_read_disk_config();	/* 0x2cf84 */
EXTERN VOID Tmouse();			/* 0x17970 */
EXTERN VOID edbinit();			/* 0x0fd58 */
EXTERN VOID fsinit();			/* 0x144a2 */
EXTERN VOID moudraw();			/* 0x2b886 */
EXTERN WORD login();			/* 0x14396 */
EXTERN WORD mainscr();			/* 0x1ddba */
EXTERN WORD evlscr();			/* 0x0514a */
EXTERN WORD simset();			/* 0x24baa */
EXTERN WORD teamsel();			/* 0x25e32 */
EXTERN WORD dsgscr();			/* 0x08c82 */
EXTERN WORD chasscr();			/* 0x0a08a */
EXTERN WORD editscr();			/* 0x0fb94 */
EXTERN WORD terscr();			/* 0x00ba6 */
EXTERN WORD simscr();			/* 0x05162 */
EXTERN WORD posset();			/* 0x17b0c */
EXTERN WORD btlscr();			/* 0x08000 */
EXTERN WORD dupscr();			/* 0x0e21c */
EXTERN WORD authscr();			/* 0x005fe */
EXTERN WORD vrfyscr();			/* 0x0061a */
EXTERN WORD tstscr();			/* 0x05132 */
EXTERN WORD promo();			/* 0x1f682 */
EXTERN VOID edbdone();			/* 0x0feee */
EXTERN VOID fsterm();			/* 0x144e6 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID sndfree();			/* 0x20024 */
EXTERN VOID dlgterm();			/* 0x0d186 */
EXTERN VOID grpterm();			/* 0x15e20 */
EXTERN VOID systerm();			/* 0x15706 */
EXTERN VOID Pterm();			/* 0x2f72c */

EXTERN LONG mempool;			/* 0x390b2 */

EXTERN BYTE alwmap[];			/* 0x357e2 */
EXTERN BYTE tmapa[];			/* 0x357f2 */

WORD main(argc, argv)
WORD argc;
BYTE *argv[];
{
	WORD nxt;
	WORD prev;
	WORD cur;

	sysinit(argc, argv);
	ldfont(0, "omega");
	if ((mempool = alloc(15376)) == 0)
		Error("Out of memory for BigBuff");
	grpinit(79);
	dlginit();
	opening();
	Tsetmap(alwmap);
	TLoad(0, "always", 0);
	TPallette(0, 0, 0);
	Tsetmap(tmapa);
	TLoad(0, "iobox", 5);
	sndload();
	fileproc(1, "disk.cfg", 0, fileio_read_disk_config);
	Tmouse(0, 1);
	edbinit(5120, 5120, 5120, 15);
	fsinit();
	moudraw();
	prev = cur = 1;
	while (cur != 20) {
		switch (cur) {
		case 1:
			nxt = login(prev);
			break;
		case 2:
		default:
			nxt = mainscr(prev);
			break;
		case 3:
			nxt = evlscr(prev);
			break;
		case 4:
			nxt = simset(prev);
			break;
		case 6:
			nxt = teamsel(prev);
			break;
		case 7:
			nxt = dsgscr(prev);
			break;
		case 8:
			nxt = chasscr(prev);
			break;
		case 9:
			nxt = editscr(prev);
			break;
		case 12:
			nxt = terscr(prev);
			break;
		case 13:
			nxt = simscr(prev);
			break;
		case 5:
			nxt = posset(prev);
			break;
		case 14:
			nxt = btlscr(prev);
			break;
		case 15:
			nxt = dupscr(prev);
			break;
		case 10:
			nxt = authscr(prev);
			break;
		case 16:
			nxt = vrfyscr(prev);
			break;
		case 11:
			nxt = tstscr(prev);
			break;
		case 17:
			nxt = promo(prev);
			break;
		}
		prev = cur;
		cur = nxt;
	}
	edbdone();
	fsterm();
	Tfree(5);
	Tfree(0);
	sndfree();
	dlgterm();
	grpterm();
	systerm();
	Pterm(0);
}

BYTE *clrtab[] = {
	"None",
	"STANDARD",
	"CONFIDENTIAL",
	"SENSITIVE",
	"RESTRICTED",
	"CLASSIFIED",
	"PRIVILEGED",
	"SECRET",
	"TOP SECRET",
	"EYES ONLY",
	"OMEGA"
};
struct {
	BYTE ur_clr;
	BYTE ur_name[9];
	BYTE ur_pass[10];
} usrrec = {10, "Fred"};
BYTE alwmap[] = {0x00, 0x01, 0x11, 0x11, 0x01, 0x10, 0x11, 0x00, 0x00, 0x10, 0x11, 0x00, 0x10, 0x10, 0x11, 0x01};
BYTE tmapa[] = {0x00, 0x01, 0x11, 0x11, 0x01, 0x10, 0x10, 0x10, 0x00, 0x10, 0x11, 0x00, 0x10, 0x10, 0x1e, 0x01};
BYTE tmapb[] = {0x00, 0x01, 0x13, 0x15, 0x01, 0x12, 0x14, 0x16, 0x1b, 0x1c, 0x17, 0x1d, 0x18, 0x1a, 0x19, 0x01};
BYTE credmap[] = {0x00, 0x01, 0x11, 0x00, 0x00, 0x01, 0x00, 0x11, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10};
BYTE splmap[] = {0x00, 0x01, 0x11, 0x11, 0x01, 0x10, 0x10, 0x00, 0x11, 0x01, 0x01, 0x11, 0x10, 0x10, 0x11, 0x10};
BYTE drvnum = 0;
