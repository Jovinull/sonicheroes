#include "types.h"

/*
 * CRI utility: time comparison. .text 0x4FC4C--0x4FCD4, .rodata
 * 0x1628--0x1630.
 *
 * The UTY_* names come from the PS2 build (CORROBORATED). The PS2 build keeps
 * the time comparison, the word copy/fill pair, the mul-div group and the
 * timer group in four separate places, so they are four units here. That a
 * boundary lies between UTY_CmpTime and UTY_MulDivRound is VERIFIED: each
 * has its own copy of the int-to-double constant, which one unit would share.
 * Where it falls, and the other boundaries, follow the PS2 grouping
 * (HYPOTHESIS). The file names are placeholders; the original ones are
 * UNKNOWN.
 */

s32 UTY_CmpTime(s32 time1, s32 tunit1, s32 time2, s32 tunit2)
{
	return ((f64)time1 * (f64)tunit2 <= (f64)time2 * (f64)tunit1) ? 1 : 0;
}
