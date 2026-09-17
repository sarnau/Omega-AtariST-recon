#include "portab.h"
#include "drwbeg.h"
#include "scrback.h"
#include "scrcopy.h"
#include "scrdiss.h"

VOID drwbeg()
{
	if (scrback()) {
		scrcopy();
		setshow(0);
	}
}
