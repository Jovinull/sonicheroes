#include "types.h"

/*
 * CRI Sofdec resource unit: .text 0x5160C--0x5163C. The file name is a
 * placeholder; the original one is UNKNOWN.
 *
 * mwPlySwitchToIdle, mwPlySaveRsc and mwPlyRestoreRsc are the PS2 names of
 * the last three functions (the PS2 build has them in the reverse order and
 * also saves scratchpad and DMA state there, which the GameCube build does
 * not). The two empty functions before them have no PS2 counterpart; their
 * names and signatures are UNKNOWN.
 */

extern void ADXM_WaitVsync(void);

void mwPlySwitchToIdle(void)
{
	ADXM_WaitVsync();
}

void mwPlySaveRsc(void) { }

void mwPlyRestoreRsc(void) { }

void fn_17_51610(void) { }

void fn_17_5160C(void) { }
