#include "portab.h"
#include "kbwait.h"
#include "msgbox.h"
#include "msgwait.h"
#include "scrcopy.h"
#include "scrdiss.h"
#include "scrflip.h"

VOID msgwait(line1, line2, line3, line4)
BYTE	*line1;
BYTE	*line2;
BYTE	*line3;
BYTE	*line4;
{
	scrcopy();
	setshow((BYTE) -1);
	msgbox(line1, line2, line3, line4);
	kbwait();
	scrflip();
}
