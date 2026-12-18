/*
 * CRI Sofdec concatenated playback (SFCON) for movieD.
 *
 * SFCON keeps the bookkeeping of concatenated playback: the running total of
 * the play time of the files already played, a ring of the total time at each
 * file boundary, and a ring of the total audio samples. The SFD_* and SFCON_*
 * function names are CORROBORATED by the PS2 build symbols and relocations.
 * The layouts are partial views; field names are inferred from use.
 */
#include "types.h"

/* Number of entries of each ring. */
#define SFCON_QUE_NUM 32

/* Conditions (see sfset.c). */
#define SFCON_COND_CONCAT     49
#define SFCON_COND_SYSENDSKIP 56
#define SFCON_COND_VIDENDSKIP 57

/* SFLIB_SetErr codes (invalid handle). */
#define SFCON_ERR_SETCONCATPLAY  0xFF000161
#define SFCON_ERR_GETTIMEPERFILE 0xFF000162

/* Time state of a handle (partial, see sftim.c). */
typedef struct SfconTim {
	u8 unk0[0x108];
	s32 tunit; /* 0x108 (time unit of the file times) */
	u8 unk10C[0x120 - 0x10C];
	s32 contime;                /* 0x120 (total time of the files played) */
	s32 conidx;                 /* 0x124 (last entry of contbl) */
	s32 contbl[SFCON_QUE_NUM];  /* 0x128 (total time at each file end) */
	s32 smplrate;               /* 0x1A8 */
	s32 unk1AC;                 /* 0x1AC */
	s32 smplwp;                 /* 0x1B0 */
	s32 smplrp;                 /* 0x1B4 */
	s32 smplque[SFCON_QUE_NUM]; /* 0x1B8 */
} SfconTim;

/* Sofdec handle (partial). */
typedef struct SfdObj {
	u8 unk0[0xCC0];
	SfconTim tim; /* 0x0CC0 */
} SfdObj;

s32 SFLIB_CheckHn(SfdObj* sfd);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);
void SFLIB_LockCs(void* cs);
void SFLIB_UnlockCs(void* cs);
void SFSET_SetCond(SfdObj* sfd, s32 cond, s32 val);
s32 SFSET_GetCond(SfdObj* sfd, s32 cond);
s32 SFTIM_GetTimeSub(SfdObj* sfd, s32* time, s32* tunit);
s32 UTY_MulDiv(s32 a, s32 b, s32 c);

s32 SFD_SetConcatPlay(SfdObj* sfd);
s32 SFCON_IsEndcodeSkip(SfdObj* sfd);
s32 SFCON_IsSystemEndcodeSkip(SfdObj* sfd);
s32 SFCON_IsVideoEndcodeSkip(SfdObj* sfd);
void SFCON_UpdateConcatTime(SfdObj* sfd, s32 time);
s32 SFCON_WriteTotSmplQue(SfdObj* sfd, s32 smpl, s32 rate);
s32 SFCON_ReadTotSmplQue(SfdObj* sfd, s32* smpl, s32* rate);
s32 SFD_GetTimePerFile(SfdObj* sfd, s32* time, s32* tunit, s32* nfile);

s32 SFD_SetConcatPlay(SfdObj* sfd)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFCON_ERR_SETCONCATPLAY);
	}
	SFSET_SetCond(sfd, SFCON_COND_CONCAT, 1);
	return 0;
}

s32 SFCON_IsEndcodeSkip(SfdObj* sfd)
{
	return SFSET_GetCond(sfd, SFCON_COND_CONCAT) != 0;
}

s32 SFCON_IsSystemEndcodeSkip(SfdObj* sfd)
{
	if (SFSET_GetCond(sfd, SFCON_COND_CONCAT) != 0
	    || SFSET_GetCond(sfd, SFCON_COND_SYSENDSKIP) != 0) {
		return 1;
	}
	return 0;
}

s32 SFCON_IsVideoEndcodeSkip(SfdObj* sfd)
{
	if (SFSET_GetCond(sfd, SFCON_COND_CONCAT) != 0
	    || SFSET_GetCond(sfd, SFCON_COND_VIDENDSKIP) != 0) {
		return 1;
	}
	return 0;
}

void SFCON_UpdateConcatTime(SfdObj* sfd, s32 time)
{
	SfconTim* tim;
	s32 cs;
	s32 idx;

	tim = &sfd->tim;
	SFLIB_LockCs(&cs);
	tim->contime += time;
	idx = tim->conidx;
	idx++;
	tim->contbl[idx % SFCON_QUE_NUM] = tim->contime;
	tim->conidx                      = idx;
	SFLIB_UnlockCs(&cs);
}

s32 SFCON_WriteTotSmplQue(SfdObj* sfd, s32 smpl, s32 rate)
{
	SfconTim* tim;
	s32 cs;
	s32 ret;

	tim = &sfd->tim;
	SFLIB_LockCs(&cs);
	if (tim->smplwp - tim->smplrp >= SFCON_QUE_NUM) {
		ret = 0;
	} else {
		tim->smplrate                             = rate;
		ret                                       = 1;
		tim->smplque[tim->smplwp % SFCON_QUE_NUM] = smpl;
		tim->smplwp++;
	}
	SFLIB_UnlockCs(&cs);
	return ret;
}

s32 SFCON_ReadTotSmplQue(SfdObj* sfd, s32* smpl, s32* rate)
{
	SfconTim* tim;
	s32 cs;
	s32 ret;

	tim = &sfd->tim;
	SFLIB_LockCs(&cs);
	if (tim->smplwp - tim->smplrp <= 0) {
		ret   = 0;
		*smpl = -1;
	} else {
		ret   = 1;
		*rate = tim->smplrate;
		*smpl = tim->smplque[tim->smplrp % SFCON_QUE_NUM];
		tim->smplrp++;
	}
	SFLIB_UnlockCs(&cs);
	return ret;
}

s32 SFD_GetTimePerFile(SfdObj* sfd, s32* time, s32* tunit, s32* nfile)
{
	s32 ret;
	SfconTim* tim;
	s32 ftunit;
	s32 cs;
	s32 idx;
	s32 i;
	s32 ftime;

	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFCON_ERR_GETTIMEPERFILE);
	}
	tim    = &sfd->tim;
	ftunit = tim->tunit;
	*nfile = 0;
	ret    = SFTIM_GetTimeSub(sfd, time, tunit);
	if (tim->contime == 0) {
		return ret;
	}
	if (*tunit == 1) {
		return ret;
	}
	SFLIB_LockCs(&cs);
	idx = tim->conidx;
	for (i = 0; i < SFCON_QUE_NUM; i++, idx--) {
		ftime = UTY_MulDiv(tim->contbl[idx % SFCON_QUE_NUM], *tunit, ftunit);
		if (ftime <= *time) {
			break;
		}
	}
	*nfile = idx;
	*time -= ftime;
	if (*time < 0) {
		*time = 0;
	}
	SFLIB_UnlockCs(&cs);
	return ret;
}
