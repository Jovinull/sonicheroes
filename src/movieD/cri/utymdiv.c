#include "types.h"
#include "MSL_C/math.h"

/*
 * CRI utility: a*b/c with 64-bit or double intermediate. .text
 * 0x4FE10--0x4FF74, .rodata 0x1630--0x1640. A zero divisor gives the
 * saturated value with the sign of a*b. fn_17_4FE6C has no reference in this
 * module and its PS2 name is UNKNOWN.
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

s32 UTY_MulDivRound(s32 a, s32 b, s32 c)
{
	if (c == 0) {
		return ((a ^ b) >= 0) ? 0x7FFFFFFF : 0x80000000;
	}
	return floor(0.5 + (f64)a * (f64)b / (f64)c);
}

s32 fn_17_4FE6C(s32 a, s32 b, s32 c)
{
	s32 ret;

	if (c == 0) {
		if ((a ^ b) >= 0) {
			ret = 0x7FFFFFFF;
		} else {
			ret = 0x80000000;
		}
	} else {
		ret = (s64)a * b / c;
	}
	return ret;
}

s32 UTY_MulDiv(s32 a, s32 b, s32 c)
{
	if (c == 0) {
		return ((a ^ b) >= 0) ? 0x7FFFFFFF : 0x80000000;
	}
	return (s64)a * b / c;
}
