#include "types.h"

/*
 * CRI utility: time-base timer and running sums. .text 0x4FF74--0x5023C,
 * .bss 0x1B838--0x1B848. The timer functions are in the reverse of the PS2
 * order, as in the other CRI units of this module.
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

/* Running statistics of timer samples (UTY_InitTsum, UTY_AddTsum). */
typedef struct UtyTsum {
	s64 sum; /* 0x00 */
	s64 min; /* 0x08 */
	s64 max; /* 0x10 */
	s32 cnt; /* 0x18 */
} UtyTsum;

/* Bus clock in Hz, kept by the boot ROM in the OS globals area. */
#define UTY_BUS_CLOCK (*(u32*)0x800000F8)

static s64 uty_tmr_unit;
static s32 uty_tmr_init;
static s32 uty_tmr_mode;

void UTY_InitTmr(s32 mode)
{
	if (uty_tmr_init == 0 || uty_tmr_mode != mode) {
		uty_tmr_init = 1;
		uty_tmr_mode = mode;
		if (mode == -1) {
			uty_tmr_unit = 1;
		} else {
			uty_tmr_unit = UTY_BUS_CLOCK / 4;
		}
	}
}

s64 UTY_GetTmr(void)
{
	register u32 hi;
	register u32 lo;
	register u32 hi2;

	if (uty_tmr_unit == 1) {
		return 0;
	}
	// clang-format off
	asm {
	retry:
		mftb    hi, 269
		mftb    lo, 268
		mftb    hi2, 269
		cmpw    hi2, hi
		bne     retry
	}
	// clang-format on
	return ((s64)hi << 32) | lo;
}

void UTY_SetTmrUnit(s64 unit)
{
	uty_tmr_unit = unit;
}

s64 UTY_GetTmrUnit(void)
{
	return uty_tmr_unit;
}

s64 UTY_TmrToUsec(s64 tmr)
{
	return tmr * 1000000 / uty_tmr_unit;
}

s64 UTY_TmrToMsec(s64 tmr)
{
	return tmr * 1000 / uty_tmr_unit;
}

s64 UTY_TmrToSec(s64 tmr)
{
	return tmr / uty_tmr_unit;
}

void UTY_InitTsum(UtyTsum* ts)
{
	ts->sum = 0;
	ts->min = 0x7FFFFFFFFFFFFFFF;
	ts->max = 0;
	ts->cnt = 0;
}

void UTY_AddTsum(UtyTsum* ts, s64 tmr)
{
	ts->sum += tmr;
	ts->min = (tmr < ts->min) ? tmr : ts->min;
	ts->max = (tmr > ts->max) ? tmr : ts->max;
	ts->cnt++;
}
