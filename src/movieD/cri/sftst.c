/*
 * CRI Sofdec time-stamp tester (SFTST) for movieD.
 *
 * SFTST compares the master time, a helper time and the output time of the
 * Sofdec player and adjusts the output time from a moving average of their
 * difference. The SFTST_*, sftst_* and SFDEB_InitTst names and the debug
 * output variables are CORROBORATED by the PS2 build symbols; the structure
 * field names are inferred from the debug output header written by
 * sftst_DebInit. Times are 64-bit counts with a 64-bit unit (counts per
 * second).
 *
 * Built with GC/1.3.2r: plain 1.3.2 addresses the unit's double constants
 * and format string from one .rodata base register, which retail does not.
 *
 * Status: 17 of 18 functions match. SFTST_Calc differs in register
 * allocation only: the absolute value of the difference keeps an extra copy
 * of the high word, and the inlined sftst_DebWrite assigns its saved
 * registers in another order.
 */
#include "types.h"
#include "MSL_C/stdio.h"
#include "MSL_C/string.h"

/* Number of history entries (0xF0 bytes). */
#define SFTST_HIST_MAX 60

#define SFTST_MAX(a, b) ((a) > (b) ? (a) : (b))
#define SFTST_MIN(a, b) ((a) < (b) ? (a) : (b))
/* Output time predicted from the helper time since the last adjustment. */
#define SFTST_OTIME(tst, mt, ht)                                                                   \
	(((tst)->htime_base == -1)                                                                     \
	        ? 0                                                                                    \
	        : (tst)->otime_base + (mt)->unit * ((ht)->time - (tst)->htime_base) / (ht)->unit)
#define SFTST_ABS(a) ((a) < 0 ? -(a) : (a))

typedef struct SftstTime {
	s64 time; /* 0x0 */
	s64 unit; /* 0x8 */
} SftstTime;

typedef struct SfTst {
	s32 tstflg;               /* 0x000 */
	s32 pastat;               /* 0x004 */
	s32 adjmode;              /* 0x008 */
	s32 adjflg;               /* 0x00C */
	s32 movave_range;         /* 0x010 */
	s32 hist_idx;             /* 0x014 */
	s32 hist[SFTST_HIST_MAX]; /* 0x018 */
	SftstTime mtime;          /* 0x108 master time */
	SftstTime htime;          /* 0x118 helper time */
	SftstTime otime;          /* 0x128 output time */
	SftstTime tolerance;      /* 0x138 */
	SftstTime excesserr;      /* 0x148 */
	SftstTime adjstart;       /* 0x158 */
	SftstTime adjpoff;        /* 0x168 */
	s64 htime_base;           /* 0x178 */
	s64 otime_base;           /* 0x180 */
	s64 mt_max;               /* 0x188 */
	s32 adj_limit;            /* 0x190 */
	s32 adj_front;            /* 0x194 */
	s32 adj_rear;             /* 0x198 */
	s32 resethist;            /* 0x19C */
	s32 excesserr_cnt;        /* 0x1A0 */
	s32 movave_1st;           /* 0x1A4 */
	s32 movave_2nd;           /* 0x1A8 */
	s32 diff_l_max;           /* 0x1AC */
	s32 diff_l_min;           /* 0x1B0 */
	s32 diff_a_max;           /* 0x1B4 */
	s32 diff_a_min;           /* 0x1B8 */
} SfTst;                      /* size 0x1C0 */

void SFTST_Create(SfTst* tst);
void sftst_ResetHist(SfTst* tst);
void SFTST_SetTstFlg(SfTst* tst, s32 flg);
void SFTST_SetTolerance(SfTst* tst, SftstTime* time);
void SFTST_SetExcessErr(SfTst* tst, SftstTime* time);
void SFTST_SetAdjStart(SfTst* tst, SftstTime* time);
void SFTST_SetAdjPoff(SfTst* tst, SftstTime* time);
void SFTST_SetMovaveRange(SfTst* tst, s32 range);
void SFTST_Pause(SfTst* tst, s32 sw);
void SFTST_SetAdjFlg(SfTst* tst, s32 flg);
void SFTST_GoNextFrame(SfTst* tst, SftstTime* time);
void SFTST_Calc(SfTst* tst, SftstTime* mtime, SftstTime* htime, SftstTime* otime);
s32 sftst_UpdateMovAve(SfTst* tst, s32 diff);
void sftst_ModifyHist(SfTst* tst, s32 diff);
s32 sftst_CalcMovAve(SfTst* tst);
void SFDEB_InitTst(char* buf, s32 siz);
void sftst_DebInit(void);
void sftst_DebWrite(SfTst* tst);

/* Owned by the SFD/ADXT unit. */
extern s32 sfadxt_stat;

SfTst* sftst_last;
char* sftst_debout_write;
char* sftst_debout_round;
char* sftst_debout_buf;
s32 sftst_debout_siz;

void SFTST_Create(SfTst* tst)
{
	memset(tst, 0, sizeof(SfTst));
	tst->tstflg       = 1;
	tst->pastat       = 0;
	tst->adjmode      = 0;
	tst->adjflg       = 1;
	tst->movave_range = 10;
	sftst_ResetHist(tst);
	tst->mtime.time     = 0;
	tst->mtime.unit     = 1;
	tst->htime.time     = 0;
	tst->htime.unit     = 1;
	tst->otime.time     = 0;
	tst->otime.unit     = 1;
	tst->tolerance.time = 16683;
	tst->tolerance.unit = 1000000;
	tst->excesserr.time = 200000;
	tst->excesserr.unit = 1000000;
	tst->adjstart.time  = -16683;
	tst->adjstart.unit  = 1000000;
	tst->adjpoff.time   = -16683;
	tst->adjpoff.unit   = 1000000;
	tst->htime_base     = -1;
	tst->otime_base     = 0;
	tst->mt_max         = 0;
	tst->adj_limit      = 0;
	tst->adj_front      = 0;
	tst->adj_rear       = 0;
	tst->resethist      = 0;
	tst->excesserr_cnt  = 0;
	tst->movave_1st     = 0;
	tst->movave_2nd     = 0;
	tst->diff_l_max     = 0;
	tst->diff_l_min     = 0;
	tst->diff_a_max     = 0;
	tst->diff_a_min     = 0;
	sftst_DebInit();
}

void sftst_ResetHist(SfTst* tst)
{
	memset(tst->hist, 0, sizeof(tst->hist));
	tst->hist_idx = 0;
	tst->resethist++;
}

void SFTST_SetTstFlg(SfTst* tst, s32 flg)
{
	tst->tstflg = flg;
}

void SFTST_SetTolerance(SfTst* tst, SftstTime* time)
{
	tst->tolerance = *time;
}

void SFTST_SetExcessErr(SfTst* tst, SftstTime* time)
{
	tst->excesserr = *time;
}

void SFTST_SetAdjStart(SfTst* tst, SftstTime* time)
{
	tst->adjstart = *time;
}

void SFTST_SetAdjPoff(SfTst* tst, SftstTime* time)
{
	tst->adjpoff = *time;
}

void SFTST_SetMovaveRange(SfTst* tst, s32 range)
{
	if (range > 0) {
		tst->movave_range = range;
	}
}

void SFTST_Pause(SfTst* tst, s32 sw)
{
	tst->pastat = sw;
}

void SFTST_SetAdjFlg(SfTst* tst, s32 flg)
{
	tst->adjflg = flg;
}

void SFTST_GoNextFrame(SfTst* tst, SftstTime* time)
{
	if (tst->adjflg == 0) {
		tst->otime.time += tst->otime.unit * time->time / time->unit;
	}
}

void SFTST_Calc(SfTst* tst, SftstTime* mtime, SftstTime* htime, SftstTime* otime)
{
	s64 diff;
	s64 ptime;
	s64 err;
	s64 adiff;
	s64 ave;
	s64 ofs;
	s64 adj;
	s64 tol;
	s32 dt;

	if (htime->unit == 1 || tst->tstflg == 0) {
		*otime = *mtime;
		return;
	}
	mtime->time = SFTST_MAX(tst->mt_max, mtime->time);
	if (tst->pastat == 1) {
		tst->adjmode = 0;
	} else if (tst->adjmode == 0) {
		if (mtime->time > tst->mt_max) {
			tst->adjmode = 1;
			if (tst->htime_base == -1) {
				ofs = mtime->unit * tst->adjstart.time / tst->adjstart.unit;
			} else {
				ofs = mtime->unit * tst->adjpoff.time / tst->adjpoff.unit;
			}
			tst->htime_base = htime->time;
			tst->otime_base = mtime->time + ofs;
			sftst_ResetHist(tst);
		} else if (tst->adjflg == 0) {
			tst->adjmode = 1;
		}
	}
	tst->mt_max = SFTST_MAX(tst->mt_max, mtime->time);
	ptime       = SFTST_OTIME(tst, mtime, htime);
	if (tst->adjmode == 0) {
		if (ptime > tst->mt_max) {
			if (tst->adjflg != 0) {
				tst->htime_base = htime->time;
				tst->otime_base = tst->mt_max;
			} else {
				tst->htime_base = htime->time;
				tst->otime_base = tst->otime.time;
			}
			tst->adj_limit++;
		}
	} else if (tst->adjflg == 1) {
		diff  = mtime->time - ptime;
		adiff = diff;
		if (adiff < 0) {
			adiff = -adiff;
		}
		err = mtime->unit * tst->excesserr.time / tst->excesserr.unit;
		if (adiff > err) {
			tst->htime_base = htime->time;
			tst->otime_base = mtime->time;
			sftst_ResetHist(tst);
			tst->excesserr_cnt++;
		} else {
			ave = sftst_UpdateMovAve(tst, diff);
			tol = mtime->unit * tst->tolerance.time / tst->tolerance.unit;
			if (SFTST_ABS(ave) > tol) {
				if (ave > tol) {
					adj = ave * 2 / tol - 1;
					tst->adj_front += (s32)adj;
				} else {
					adj = ave * 2 / tol + 1;
					tst->adj_rear += (s32)-adj;
				}
				tst->htime_base = htime->time;
				ofs             = adj * tol / 2;
				tst->otime_base = ptime + ofs;
				sftst_ModifyHist(tst, ofs);
			}
		}
	}
	otime->time = SFTST_OTIME(tst, mtime, htime);
	otime->unit = mtime->unit;
	if (otime->time < tst->otime.time) {
		*otime = tst->otime;
	}
	tst->mtime = *mtime;
	tst->htime = *htime;
	tst->otime = *otime;
	dt         = mtime->time - otime->time;
	if (tst->adjmode == 0) {
		tst->diff_l_max = SFTST_MAX(tst->diff_l_max, dt);
		tst->diff_l_min = SFTST_MIN(tst->diff_l_min, dt);
	} else {
		tst->diff_a_max = SFTST_MAX(tst->diff_a_max, dt);
		tst->diff_a_min = SFTST_MIN(tst->diff_a_min, dt);
	}
	sftst_last = tst;
	sftst_DebWrite(tst);
}

s32 sftst_UpdateMovAve(SfTst* tst, s32 diff)
{
	tst->hist[tst->hist_idx++ % tst->movave_range] = diff;
	return tst->movave_2nd = tst->movave_1st = sftst_CalcMovAve(tst);
}

void sftst_ModifyHist(SfTst* tst, s32 diff)
{
	s32 i;

	for (i = 0; i < tst->movave_range; i++) {
		tst->hist[i] -= diff;
	}
	tst->movave_2nd = sftst_CalcMovAve(tst);
}

s32 sftst_CalcMovAve(SfTst* tst)
{
	s32 i;
	s32 sum;

	sum = 0;
	for (i = 0; i < tst->movave_range; i++) {
		sum += tst->hist[i];
	}
	return sum / tst->movave_range;
}

void SFDEB_InitTst(char* buf, s32 siz)
{
	sftst_debout_buf = buf;
	sftst_debout_siz = siz;
}

void sftst_DebInit(void)
{
	char str[]
	    = "tst, help_time_sec, help_time_msec, help_time_64, help_time, mt_max, master_time, "
	      "out_time,  mt_ot, mtmax_ot,  diff_l_max, diff_l_min, diff_a_max, tst->diff_a_min, "
	      "pastat, adjmode, resethist, excesserr, adj_limit, adj_front, adj_rear,  movave_1st, "
	      "movave_2nd,  adxt_stat \n\n";

	if (sftst_debout_buf != NULL) {
		memset(sftst_debout_buf, 0, sftst_debout_siz);
		sftst_debout_write = sftst_debout_buf;
		strcpy(sftst_debout_write, str);
		sftst_debout_write += strlen(str);
		sftst_debout_round = sftst_debout_write;
	}
}

void sftst_DebWrite(SfTst* tst)
{
	char str[256];
	f64 msec;
	s32 len;

	if (sftst_debout_buf != NULL) {
		msec = (f64)tst->htime.time / (f64)tst->htime.unit * 1000.0 + 0.5;
		len  = sprintf(str,
		    "%08X, %d, %d, %08X%08X, %d, %d, %d, %d,   %d, %d,   %d, %d, %d, %d,   %d, %d,   %d, "
		    "%d, %d, %d, %d,   %d, %d,   %d \n",
		    tst, (s32)(tst->htime.time / tst->htime.unit),
		    ((f64)(s32)msec > msec) ? (s32)msec - 1 : (s32)msec, (s32)(tst->htime.time >> 32),
		    (s32)tst->htime.time, (s32)(tst->htime.time & 0x7FFFFFFF), (s32)tst->mt_max,
		    (s32)tst->mtime.time, (s32)tst->otime.time, (s32)(tst->mtime.time - tst->otime.time),
		    (s32)(tst->mt_max - tst->otime.time), tst->diff_l_max, tst->diff_l_min, tst->diff_a_max,
		    tst->diff_a_min, tst->pastat, tst->adjmode, tst->resethist, tst->excesserr_cnt,
		    tst->adj_limit, tst->adj_front, tst->adj_rear, tst->movave_1st, tst->movave_2nd,
		    sfadxt_stat);
		strcpy(sftst_debout_write, str);
		sftst_debout_write += len;
		if (sftst_debout_write >= sftst_debout_buf + sftst_debout_siz - 0x400) {
			sftst_debout_write = sftst_debout_round;
		}
	}
}
