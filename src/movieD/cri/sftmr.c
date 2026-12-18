/*
 * CRI Sofdec timer statistics (SFTMR) for movieD.
 *
 * The SFTMR_InitTsum and SFTMR_AddTsum names are CORROBORATED by the PS2 build
 * symbols. The bodies are the same as UTY_InitTsum and UTY_AddTsum in
 * utytmr.c; the field names follow that unit.
 */
#include "types.h"

/* Running statistics of timer samples. */
typedef struct SftmrTsum {
	s64 sum; /* 0x00 */
	s64 min; /* 0x08 */
	s64 max; /* 0x10 */
	s32 cnt; /* 0x18 */
} SftmrTsum;

void SFTMR_InitTsum(SftmrTsum* ts)
{
	ts->sum = 0;
	ts->min = 0x7FFFFFFFFFFFFFFF;
	ts->max = 0;
	ts->cnt = 0;
}

void SFTMR_AddTsum(SftmrTsum* ts, s64 tmr)
{
	ts->sum += tmr;
	ts->min = (tmr < ts->min) ? tmr : ts->min;
	ts->max = (tmr > ts->max) ? tmr : ts->max;
	ts->cnt++;
}
