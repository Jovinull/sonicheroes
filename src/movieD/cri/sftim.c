/*
 * CRI Sofdec time manager (SFTIM) for movieD.
 *
 * SFTIM keeps the playback time of a Sofdec handle: the time sources a
 * handle can be clocked by (none, the vertical sync count, user frames, a
 * user time function and an external clock), the time-code conversions, the
 * draw and execute time tests and the start-sample bookkeeping. The SFTIM_*,
 * sftim_*, SFD_* names, SFTIM_prate, sftim_tc2time and the sftim_* variables
 * are CORROBORATED by the PS2 build symbols and relocations. The handle and
 * time-state layouts are partial views; field names are inferred from use.
 *
 * Status: 48 of 63 functions match. Open (source form UNKNOWN):
 * - SFTIM_InitHn: the two 32-entry clearing loops keep a loop guard in
 *   retail; here the guard is folded.
 * - SFD_IsDrawTime, SFTIM_IsGetFrmTimeTunit, SFTIM_IsGetFrmTime: retail
 *   calls SFTIM_IsExecTime; here it is small enough to be inlined.
 * - sftim_IsTakeOffExecTime, sftim_GetTimeExtClock: retail reloads the
 *   field it has just compared.
 * - SFTIM_GetTimeSub, SFD_GetTime: retail keeps &sfd->tim.vstart2 in a
 *   register.
 * - sftim_Tc2Time23D/29D/59D, SFTIM_IsExecTime, SFTIM_VbIn,
 *   sftim_IsAudioStagnant, SFTIM_IsStagnant: instruction order or
 *   register allocation.
 */
#include "types.h"

/* Time value meaning "not determined yet". */
#define SFTIM_NOTIME (-5)

/* SFSET_GetCond conditions read here (meaning inferred from use). */
#define SFTIM_COND_AUDIO     6  /* audio enabled */
#define SFTIM_COND_TIMESRC   15 /* time source: index into timefn */
#define SFTIM_COND_STAGNANT  51 /* stagnation limit, 0 when off */
#define SFTIM_COND_VSYNCTIME 71 /* 1: time counts vertical syncs */

/* Time sources (SFTIM_COND_TIMESRC values). */
#define SFTIM_SRC_NONE   0
#define SFTIM_SRC_VSYNC  1
#define SFTIM_SRC_2      2
#define SFTIM_SRC_UFRM   3
#define SFTIM_SRC_USR    4
#define SFTIM_SRC_EXTCLK 5
#define SFTIM_SRC_NUM    6

/* Handle states (sfd->stat) in which the time advances. */
#define SFTIM_STAT_PLAY  4
#define SFTIM_STAT_PLAY6 6

/* SFLIB_SetErr codes. */
#define SFTIM_ERR_GETTIME        0xFF000121
#define SFTIM_ERR_OUTUSRFRMSYNC  0xFF000122
#define SFTIM_ERR_SETUSRTIMEFN   0xFF000123
#define SFTIM_ERR_SETUSRISSKIPFN 0xFF000124
#define SFTIM_ERR_OUTDISPSYNC    0xFF000125
#define SFTIM_ERR_ISDRAWTIME     0xFF000126
#define SFTIM_ERR_GETTIMEAFTSEEK 0xFF000127
#define SFTIM_ERR_GETNOWTIME     0xFF000128
#define SFTIM_ERR_SETEXTCLOCKFN  0xFF000129
#define SFTIM_ERR_UPDATETIME     0xFF00012A
#define SFTIM_ERR_GETPLAYFPS     0xFF000118
#define SFTIM_ERR_GETFPS         0xFF00011B
#define SFTIM_ERR_TCODE          0xFF000221
#define SFTIM_ERR_STAGNANT       0xFF000222

struct SfdObj;

typedef s32 (*SftimGetTimeFn)(struct SfdObj* sfd, s32* time, s32* tunit);

/* Time with its unit (time / tunit seconds), 0x28 bytes. */
typedef struct SftimTtu {
	s32 unk0[8]; /* 0x00 */
	s32 time;    /* 0x20 */
	s32 tunit;   /* 0x24 */
} SftimTtu;

/* Time code. */
typedef struct SftimTcode {
	s32 prate; /* 0x00 (index into SFTIM_prate) */
	s32 drop;  /* 0x04 (drop-frame time code) */
	s32 hour;  /* 0x08 */
	s32 min;   /* 0x0C */
	s32 sec;   /* 0x10 */
	s32 frm;   /* 0x14 */
	s32 fld;   /* 0x18 */
} SftimTcode;

/* Time state of a handle (partial), at handle offset 0xCC0. */
typedef struct SftimHn {
	SftimGetTimeFn timefn[SFTIM_SRC_NUM]; /* 0x000 */
	void* isskipfn;                       /* 0x018 */
	SftimTtu ttu1C;                       /* 0x01C */
	SftimTtu ttu44;                       /* 0x044 */
	SftimTtu ttu6C;                       /* 0x06C */
	SftimTtu ttu94;                       /* 0x094 */
	SftimTtu vstart;                      /* 0x0BC (video start time) */
	SftimTtu vstart2;                     /* 0x0E4 */
	s32 sttime;                           /* 0x10C (start time) */
	s32 sttunit;                          /* 0x110 */
	s32 unk114;                           /* 0x114 */
	s32 aspts;                            /* 0x118 (audio start PTS) */
	s32 unk11C;                           /* 0x11C */
	s32 unk120;                           /* 0x120 */
	s32 unk124;                           /* 0x124 */
	s32 unk128[32];                       /* 0x128 */
	s32 unk1A8;                           /* 0x1A8 */
	s32 unk1AC;                           /* 0x1AC */
	s32 unk1B0;                           /* 0x1B0 */
	s32 unk1B4;                           /* 0x1B4 */
	s32 unk1B8[32];                       /* 0x1B8 */
	s32 vtermtime;                        /* 0x238 (video end time) */
	s32 vtermtunit;                       /* 0x23C */
	s32 unk240;                           /* 0x240 */
	s32 unk244;                           /* 0x244 */
	s32 time;                             /* 0x248 (time fixed by the last update) */
	s32 tunit;                            /* 0x24C */
	s32 itime;                            /* 0x250 */
	s32 iintvl;                           /* 0x254 */
	s32 imax;                             /* 0x258 */
	s32 imin;                             /* 0x25C */
	s32 unk260;                           /* 0x260 */
	s32 vbtime;                           /* 0x264 (vertical-sync time) */
	s32 speed;                            /* 0x268 (1000: normal speed) */
	s32 dispcnt;                          /* 0x26C */
	s32 disptime;                         /* 0x270 */
	s32 disptunit;                        /* 0x274 */
	s32 grcnt;                            /* 0x278 */
	f32 grtime;                           /* 0x27C */
	s32 grres;                            /* 0x280 */
	f32 grlast;                           /* 0x284 */
	s32 exectime;                         /* 0x288 */
	s32 vtimebase;                        /* 0x28C */
	SftimGetTimeFn extclkfn;              /* 0x290 */
	s32 extclklast;                       /* 0x294 */
	s32 extclktime;                       /* 0x298 */
	s32 extclktunit;                      /* 0x29C */
} SftimHn;

/* Sofdec handle (partial). */
typedef struct SfdObj {
	u8 unk0[0x44];
	s32 chg;   /* 0x044 */
	s32 stat;  /* 0x048 */
	s32 unk4C; /* 0x04C */
	s32 unk50; /* 0x050 */
	u8 unk54[0x920 - 0x54];
	s32 prate; /* 0x920 (index into SFTIM_prate) */
	u8 unk924[0x94C - 0x924];
	s32 unk94C; /* 0x94C */
	u8 unk950[0x964 - 0x950];
	s32 unk964; /* 0x964 */
	u8 unk968[0x9D8 - 0x968];
	s32 unk9D8; /* 0x9D8 */
	s32 unk9DC; /* 0x9DC */
	u8 unk9E0[0xA50 - 0x9E0];
	s32 unkA50; /* 0xA50 */
	s32 unkA54; /* 0xA54 */
	s32 unkA58; /* 0xA58 */
	u8 unkA5C[0xCC0 - 0xA5C];
	SftimHn tim; /* 0xCC0 */
} SfdObj;

/* SFTIM part of the library work. */
typedef struct SftimLib {
	s32 vbcnt; /* 0x0 */
	s32 unk4;  /* 0x4 */
	s32 vhz;   /* 0x8 (vertical sync rate, 1/1000 Hz) */
} SftimLib;

/* Sofdec library work (partial). */
typedef struct SflibWork {
	u8 unk0[0x1B0];
	SftimLib tim; /* 0x1B0 */
	u8 unk1BC[0x204 - 0x1BC];
	SfdObj* hn[8]; /* 0x204 */
} SflibWork;

typedef void (*SftimTc2TimeFn)(s32 rate, SftimTcode* tc, s32* time, s32* tunit);

s32 SFLIB_CheckHn(SfdObj* sfd);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);
void SFLIB_LockCs(void* cs);
void SFLIB_UnlockCs(void* cs);
s32 SFSET_GetCond(SfdObj* sfd, s32 cond);
void SFSET_SetCond(SfdObj* sfd, s32 cond, s32 val);
s32 UTY_CmpTime(s32 time1, s32 tunit1, s32 time2, s32 tunit2);
s32 UTY_MulDiv(s32 a, s32 b, s32 c);

extern SflibWork SFLIB_libwork;

void SFTIM_Init(SftimLib* lib, s32 vhz);
void SFTIM_Finish(SftimLib* lib);
void SFTIM_InitHn(SfdObj* sfd, SftimHn* tim);
void SFTIM_InitTtu(SftimTtu* ttu, s32 time);
void SFTIM_InitTcode(SftimTcode* tc);
void SFTIM_UpdateItime(SftimHn* tim, s32 time);
s32 SFTIM_GetNextItime(SftimHn* tim, s32 time);
void SFTIM_VbIn(void);
void sftim_HnVbIn(SfdObj* sfd);
void sftim_CntupHnVbIn(SfdObj* sfd);
s32 sftim_IsTimeIncre(SfdObj* sfd);
s32 sftim_IsVbinStIncre(SfdObj* sfd, SftimHn* tim);
void sftim_ResetVtimeTmr(SfdObj* sfd, SftimHn* tim);
void sftim_GetVtimeTmr(SfdObj* sfd, SftimHn* tim, s32* time, s32* tunit);
s32 SFTIM_IsStagnant(SfdObj* sfd);
s32 sftim_IsAudioStagnant(SfdObj* sfd);
s32 SFTIM_GetAudioStartSample(SftimHn* tim, s32 rate);
s32 SFTIM_GetVideoStartSample(SftimHn* tim, s32 rate, s32* flag);
void SFTIM_SetStartTime(SftimHn* tim, s32 time, s32 tunit);
s32 SFD_GetTime(SfdObj* sfd, s32* time, s32* tunit);
s32 SFTIM_GetTimeSub(SfdObj* sfd, s32* time, s32* tunit);
s32 SFD_GetTimeAfterSeek(SfdObj* sfd, s32* time, s32* tunit);
s32 sfdtim_GetTimeAfterSeek(SfdObj* sfd, s32* time, s32* tunit);
s32 SFTIM_GetTime(SfdObj* sfd, s32* time, s32* tunit);
s32 SFD_GetNowTime(SfdObj* sfd, s32* time, s32* tunit);
s32 SFTIM_GetNowTime(SfdObj* sfd, s32* time, s32* tunit);
s32 sftim_GetTimeNone(SfdObj* sfd, s32* time, s32* tunit);
s32 sftim_GetTimeVsync(SfdObj* sfd, s32* time, s32* tunit);
s32 sftim_GetTimeUfrm(SfdObj* sfd, s32* time, s32* tunit);
s32 sftim_GetTimeExtClock(SfdObj* sfd, s32* time, s32* tunit);
s32 SFTIM_ChkRegularTime(SfdObj* sfd, s32* time, s32* tunit);
s32 SFD_OutUsrFrmSync(SfdObj* sfd);
s32 SFD_SetUsrIsSkipFn(SfdObj* sfd, void* fn);
s32 SFD_CmpTime(s32 time1, s32 tunit1, s32 time2, s32 tunit2);
s32 SFD_SetUsrTimeFn(SfdObj* sfd, SftimGetTimeFn fn);
s32 SFD_SetExtClockFn(SfdObj* sfd, SftimGetTimeFn fn);
s32 SFD_UpdateTime(SfdObj* sfd);
void sftim_UpdateTime(SfdObj* sfd);
void SFTIM_SetTimeFn(SfdObj* sfd, SftimGetTimeFn fn, s32 src);
void SFTIM_Tc2Time(SftimTcode* tc, s32* time, s32* tunit);
void sftim_Tc2TimeN(s32 rate, SftimTcode* tc, s32* time, s32* tunit);
void sftim_Tc2Time23N(s32 rate, SftimTcode* tc, s32* time, s32* tunit);
void sftim_Tc2Time29N(s32 rate, SftimTcode* tc, s32* time, s32* tunit);
void sftim_Tc2Time59N(s32 rate, SftimTcode* tc, s32* time, s32* tunit);
void sftim_Tc2Time23D(s32 rate, SftimTcode* tc, s32* time, s32* tunit);
void sftim_Tc2Time29D(s32 rate, SftimTcode* tc, s32* time, s32* tunit);
void sftim_Tc2Time59D(s32 rate, SftimTcode* tc, s32* time, s32* tunit);
void SFTIM_Pause(SfdObj* sfd, s32 sw);
void sftim_AddHnVbIn(SfdObj* sfd, s32 time, s32 tunit);
void sftim_AddExtClock(SfdObj* sfd, s32 time, s32 tunit);
void SFTIM_GetTimeOneFrmVideo(SfdObj* sfd, s32* time, s32* tunit);
s32 SFD_GetFps(SfdObj* sfd, s32* fps);
s32 SFD_GetPlayFps(SfdObj* sfd, s32* fps);
s32 SFTIM_IsGetFrmTime(SfdObj* sfd, SftimTtu* ttu);
s32 SFTIM_IsGetFrmTimeTunit(SfdObj* sfd, s32 time, s32 tunit);
s32 SFD_OutDispSync(SfdObj* sfd, s32 time, s32 tunit);
s32 SFD_IsDrawTime(SfdObj* sfd, s32 time, s32 tunit, s32* draw);
void SFTIM_IsExecTime(SfdObj* sfd, s32 time, s32 tunit, s32* exec, s32 ofs);
void sftim_IsTakeOffExecTime(SfdObj* sfd, s32 time, s32 tunit, s32* exec);
void sftim_IsGrExecTime(SfdObj* sfd, s32* exec, f32 ftime, f32 fnow);
s32 SFTIM_IsVideoTerm(SfdObj* sfd);
void SFTIM_SetSpeed(SfdObj* sfd, s32 speed);
s32 SFTIM_GetSpeed(SfdObj* sfd);

/* Picture rates (1/1000 Hz) by picture-rate code. */
const s32 SFTIM_prate[9] = { 1, 23976, 24000, 25000, 29970, 30000, 50000, 59940, 60000 };

/* Time-code conversions by picture-rate code: non-drop, drop. */
static const SftimTc2TimeFn sftim_tc2time[9][2] = {
	{ NULL, NULL },
	{ sftim_Tc2Time23N, sftim_Tc2Time23D },
	{ sftim_Tc2TimeN, sftim_Tc2TimeN },
	{ sftim_Tc2TimeN, sftim_Tc2TimeN },
	{ sftim_Tc2Time29N, sftim_Tc2Time29D },
	{ sftim_Tc2TimeN, sftim_Tc2TimeN },
	{ sftim_Tc2TimeN, sftim_Tc2TimeN },
	{ sftim_Tc2Time59N, sftim_Tc2Time59D },
	{ sftim_Tc2TimeN, sftim_Tc2TimeN },
};

s32 sftim_as_pts;
s32 sftim_a_sample;
s32 sftim_v_time;
s32 sftim_v_sample;

void SFTIM_Init(SftimLib* lib, s32 vhz)
{
	lib->vbcnt = 0;
	lib->unk4  = 0;
	lib->vhz   = vhz;
}

void SFTIM_Finish(SftimLib* lib) { }

void SFTIM_InitHn(SfdObj* sfd, SftimHn* tim)
{
	s32 i;

	SFTIM_SetTimeFn(sfd, sftim_GetTimeNone, SFTIM_SRC_NONE);
	SFTIM_SetTimeFn(sfd, sftim_GetTimeVsync, SFTIM_SRC_VSYNC);
	SFTIM_SetTimeFn(sfd, NULL, SFTIM_SRC_2);
	SFTIM_SetTimeFn(sfd, sftim_GetTimeUfrm, SFTIM_SRC_UFRM);
	SFTIM_SetTimeFn(sfd, NULL, SFTIM_SRC_USR);
	SFTIM_SetTimeFn(sfd, sftim_GetTimeExtClock, SFTIM_SRC_EXTCLK);
	tim->isskipfn = NULL;
	SFTIM_InitTtu(&tim->ttu94, 0);
	SFTIM_InitTtu(&tim->ttu1C, 0x7FFFFFFF);
	SFTIM_InitTtu(&tim->ttu44, -1);
	SFTIM_InitTtu(&tim->ttu6C, -1);
	SFTIM_InitTtu(&tim->vstart, -1);
	SFTIM_InitTtu(&tim->vstart2, 0x7FFFFFFF);
	tim->sttime  = 0;
	tim->sttunit = 0;
	tim->unk114  = -1;
	tim->aspts   = -1;
	tim->unk11C  = 0;
	tim->unk120  = 0;
	tim->unk124  = 0;
	for (i = 0; i < 32; i++) {
		tim->unk128[i] = 0;
	}
	tim->unk1A8 = 1;
	tim->unk1AC = 0;
	tim->unk1B0 = 0;
	tim->unk1B4 = 0;
	for (i = 0; i < 32; i++) {
		tim->unk1B8[i] = 0;
	}
	tim->vtermtime   = SFTIM_NOTIME;
	tim->vtermtunit  = 1;
	tim->unk240      = SFTIM_NOTIME;
	tim->unk244      = 1;
	tim->time        = SFTIM_NOTIME;
	tim->tunit       = 1;
	tim->itime       = SFTIM_NOTIME;
	tim->iintvl      = 0x7FFFFFFF;
	tim->imax        = 0;
	tim->imin        = 0x7FFFFFFF;
	tim->unk260      = 0;
	tim->vbtime      = 0;
	tim->speed       = 1000;
	tim->dispcnt     = 0;
	tim->disptime    = 0;
	tim->disptunit   = 1;
	tim->grcnt       = 100;
	tim->grtime      = -1.0f;
	tim->grres       = 0;
	tim->grlast      = -1.0f;
	tim->exectime    = -1;
	tim->vtimebase   = tim->vbtime;
	tim->extclkfn    = NULL;
	tim->extclklast  = SFTIM_NOTIME;
	tim->extclktime  = 0;
	tim->extclktunit = 1;
}

void SFTIM_InitTtu(SftimTtu* ttu, s32 time)
{
	ttu->unk0[0] = 0;
	ttu->unk0[1] = 0;
	ttu->unk0[2] = 0;
	ttu->unk0[3] = 0;
	ttu->unk0[4] = 0;
	ttu->unk0[5] = 0;
	ttu->unk0[6] = 0;
	ttu->unk0[7] = 0;
	ttu->time    = time;
	ttu->tunit   = 1;
}

void SFTIM_InitTcode(SftimTcode* tc)
{
	tc->prate = 0;
	tc->drop  = 0;
	tc->hour  = 0;
	tc->min   = 0;
	tc->sec   = 0;
	tc->frm   = 0;
	tc->fld   = 0;
}

void SFTIM_UpdateItime(SftimHn* tim, s32 time)
{
	s32 intvl;
	s32 d;

	if (tim->itime == SFTIM_NOTIME) {
		tim->itime = time;
		return;
	}
	intvl = time - tim->itime;
	if (intvl == 0) {
		return;
	}
	tim->itime = time;
	tim->imax  = (tim->imax > intvl) ? tim->imax : intvl;
	tim->imin  = (tim->imin < intvl) ? tim->imin : intvl;
	if (tim->iintvl == 0x7FFFFFFF) {
		tim->iintvl = intvl;
		return;
	}
	if (tim->iintvl <= intvl) {
		tim->iintvl = intvl;
		return;
	}
	d = (tim->iintvl - intvl) / 8;
	if (d != 0) {
		tim->iintvl = tim->iintvl - d;
	} else {
		tim->iintvl = intvl;
	}
}

s32 SFTIM_GetNextItime(SftimHn* tim, s32 time)
{
	s32 next;
	s32 last;
	s32 ret;

	next = tim->itime + tim->iintvl;
	last = tim->itime + tim->imax;
	if (time < next) {
		ret = next;
	} else if (time < last) {
		ret = last;
	} else {
		ret = 0x7FFFFFFF;
	}
	return ret;
}

void SFTIM_VbIn(void)
{
	SfdObj** hn;
	s32 i;

	SFLIB_libwork.tim.vbcnt++;
	hn = SFLIB_libwork.hn;
	for (i = 0; i < 8; i++, hn++) {
		if (*hn != NULL) {
			sftim_HnVbIn(*hn);
		}
	}
}

void sftim_HnVbIn(SfdObj* sfd)
{
	sftim_CntupHnVbIn(sfd);
	if (SFSET_GetCond(sfd, SFTIM_COND_VSYNCTIME) == 1) {
		sftim_UpdateTime(sfd);
	}
}

void sftim_CntupHnVbIn(SfdObj* sfd)
{
	if (sftim_IsTimeIncre(sfd)) {
		sfd->tim.vbtime += sfd->tim.speed;
	}
	if (sftim_IsVbinStIncre(sfd, &sfd->tim)) {
		sfd->tim.exectime += sfd->tim.speed;
	}
}

s32 sftim_IsTimeIncre(SfdObj* sfd)
{
	if (sfd->stat != SFTIM_STAT_PLAY) {
		return 0;
	}
	if (sfd->unk50 != 0) {
		return 0;
	}
	if (sfd->unk964 != 0) {
		return 0;
	}
	return 1;
}

s32 sftim_IsVbinStIncre(SfdObj* sfd, SftimHn* tim)
{
	if (tim->exectime == -1) {
		return 0;
	}
	if (sfd->unk4C != SFTIM_STAT_PLAY) {
		return 0;
	}
	return 1;
}

void sftim_ResetVtimeTmr(SfdObj* sfd, SftimHn* tim)
{
	if (SFSET_GetCond(sfd, SFTIM_COND_VSYNCTIME) == 1) {
		tim->vtimebase = tim->vbtime;
	} else {
		tim->vtimebase = tim->extclktime;
	}
}

void sftim_GetVtimeTmr(SfdObj* sfd, SftimHn* tim, s32* time, s32* tunit)
{
	SflibWork* lib = &SFLIB_libwork;

	if (SFSET_GetCond(sfd, SFTIM_COND_VSYNCTIME) == 1) {
		*time  = tim->vbtime - tim->vtimebase;
		*tunit = lib->tim.vhz;
	} else {
		*time  = tim->extclktime - tim->vtimebase;
		*tunit = tim->extclktunit;
	}
}

s32 SFTIM_IsStagnant(SfdObj* sfd)
{
	if (sftim_IsAudioStagnant(sfd)) {
		SFLIB_SetErr(sfd, SFTIM_ERR_STAGNANT);
		return 1;
	}
	return 0;
}

s32 sftim_IsAudioStagnant(SfdObj* sfd)
{
	s32 lim;
	s32 time;
	s32 tunit;

	if (SFSET_GetCond(sfd, SFTIM_COND_AUDIO) == 0) {
		return 0;
	}
	lim = SFSET_GetCond(sfd, SFTIM_COND_STAGNANT);
	if (lim == 0) {
		return 0;
	}
	sftim_GetVtimeTmr(sfd, &sfd->tim, &time, &tunit);
	if (time / tunit > lim) {
		return 1;
	}
	return 0;
}

s32 SFTIM_GetAudioStartSample(SftimHn* tim, s32 rate)
{
	s32 sample;

	if (tim->aspts < 0) {
		return -1;
	}
	sample         = UTY_MulDiv(tim->aspts, rate, 90000 / 4);
	sftim_as_pts   = tim->aspts;
	sftim_a_sample = sample;
	return sample;
}

s32 SFTIM_GetVideoStartSample(SftimHn* tim, s32 rate, s32* flag)
{
	s32 time;
	s32 tunit;
	s32 sample;

	*flag = tim->vstart2.unk0[0];
	if (*flag != 0) {
		time  = tim->vstart2.time;
		tunit = tim->vstart2.tunit;
	} else if (tim->vstart.time >= 0) {
		time  = tim->vstart.time;
		tunit = tim->vstart.tunit;
	} else {
		return -1;
	}
	sample         = UTY_MulDiv(time, rate, tunit);
	sftim_v_time   = time;
	sftim_v_sample = sample;
	return sample;
}

void SFTIM_SetStartTime(SftimHn* tim, s32 time, s32 tunit)
{
	tim->sttime  = time;
	tim->sttunit = tunit;
}

s32 SFD_GetTime(SfdObj* sfd, s32* time, s32* tunit)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFTIM_ERR_GETTIME);
	}
	return SFTIM_GetTimeSub(sfd, time, tunit);
}

s32 SFTIM_GetTimeSub(SfdObj* sfd, s32* time, s32* tunit)
{
	SftimTtu* ttu;
	s32 ret;

	ttu = &sfd->tim.vstart2;
	ret = SFTIM_GetTime(sfd, time, tunit);
	if (*tunit == 1) {
		return ret;
	}
	if (*tunit == sfd->tim.sttunit) {
		*time += sfd->tim.sttime;
	} else if (ttu->unk0[0] != 0) {
		*time += UTY_MulDiv(ttu->time, *tunit, ttu->tunit);
	}
	return ret;
}

s32 SFD_GetTimeAfterSeek(SfdObj* sfd, s32* time, s32* tunit)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFTIM_ERR_GETTIMEAFTSEEK);
	}
	return SFTIM_GetTime(sfd, time, tunit);
}

s32 sfdtim_GetTimeAfterSeek(SfdObj* sfd, s32* time, s32* tunit)
{
	return SFTIM_GetTime(sfd, time, tunit);
}

s32 SFTIM_GetTime(SfdObj* sfd, s32* time, s32* tunit)
{
	s32 ret;

	if (sfd->tim.time == SFTIM_NOTIME) {
		ret = SFTIM_GetNowTime(sfd, time, tunit);
	} else {
		*time  = sfd->tim.time;
		ret    = 0;
		*tunit = sfd->tim.tunit;
	}
	return ret;
}

s32 SFD_GetNowTime(SfdObj* sfd, s32* time, s32* tunit)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFTIM_ERR_GETNOWTIME);
	}
	return SFTIM_GetNowTime(sfd, time, tunit);
}

s32 SFTIM_GetNowTime(SfdObj* sfd, s32* time, s32* tunit)
{
	s32 cs;
	SftimGetTimeFn fn;
	s32 ret;

	SFLIB_LockCs(&cs);
	fn = sfd->tim.timefn[SFSET_GetCond(sfd, SFTIM_COND_TIMESRC)];
	if (fn == NULL) {
		fn = sftim_GetTimeNone;
	}
	ret = fn(sfd, time, tunit);
	SFLIB_UnlockCs(&cs);
	return ret;
}

s32 sftim_GetTimeNone(SfdObj* sfd, s32* time, s32* tunit)
{
	if (SFTIM_ChkRegularTime(sfd, time, tunit) == 0) {
		return 0;
	}
	*time  = -2;
	*tunit = 1;
	return 0;
}

s32 sftim_GetTimeVsync(SfdObj* sfd, s32* time, s32* tunit)
{
	if (SFTIM_ChkRegularTime(sfd, time, tunit) == 0) {
		return 0;
	}
	*time  = sfd->tim.vbtime;
	*tunit = SFLIB_libwork.tim.vhz;
	return 0;
}

s32 sftim_GetTimeUfrm(SfdObj* sfd, s32* time, s32* tunit)
{
	if (SFTIM_ChkRegularTime(sfd, time, tunit) == 0) {
		return 0;
	}
	return 0;
}

s32 sftim_GetTimeExtClock(SfdObj* sfd, s32* time, s32* tunit)
{
	s32 ctime;
	s32 ctunit;
	s32 ret;

	if (SFTIM_ChkRegularTime(sfd, time, tunit) == 0) {
		return 0;
	}
	if (sfd->tim.extclkfn == NULL) {
		*time  = -2;
		*tunit = 1;
		return 0;
	}
	ret = sfd->tim.extclkfn(sfd, &ctime, &ctunit);
	if (sftim_IsTimeIncre(sfd) && sfd->tim.extclklast != SFTIM_NOTIME) {
		sfd->tim.extclktime += ctime - sfd->tim.extclklast;
	}
	sfd->tim.extclklast  = ctime;
	sfd->tim.extclktunit = ctunit;
	*time                = sfd->tim.extclktime;
	*tunit               = sfd->tim.extclktunit;
	return ret;
}

s32 SFTIM_ChkRegularTime(SfdObj* sfd, s32* time, s32* tunit)
{
	if (sfd->stat != SFTIM_STAT_PLAY && sfd->stat != -SFTIM_STAT_PLAY
	    && sfd->stat != SFTIM_STAT_PLAY6 && sfd->stat != -SFTIM_STAT_PLAY6) {
		*time  = -1;
		*tunit = 1;
		return 0;
	}
	return 1;
}

s32 SFD_OutUsrFrmSync(SfdObj* sfd)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFTIM_ERR_OUTUSRFRMSYNC);
	}
	sfd->tim.unk260++;
	sfd->chg = 1;
	return 0;
}

s32 SFD_SetUsrIsSkipFn(SfdObj* sfd, void* fn)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFTIM_ERR_SETUSRISSKIPFN);
	}
	sfd->tim.isskipfn = fn;
	return 0;
}

s32 SFD_CmpTime(s32 time1, s32 tunit1, s32 time2, s32 tunit2)
{
	return UTY_CmpTime(time1, tunit1, time2, tunit2);
}

s32 SFD_SetUsrTimeFn(SfdObj* sfd, SftimGetTimeFn fn)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFTIM_ERR_SETUSRTIMEFN);
	}
	SFTIM_SetTimeFn(sfd, fn, SFTIM_SRC_USR);
	SFSET_SetCond(sfd, SFTIM_COND_TIMESRC, SFTIM_SRC_USR);
	return 0;
}

s32 SFD_SetExtClockFn(SfdObj* sfd, SftimGetTimeFn fn)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFTIM_ERR_SETEXTCLOCKFN);
	}
	if (fn != NULL) {
		sfd->tim.extclkfn = fn;
		SFSET_SetCond(sfd, SFTIM_COND_TIMESRC, SFTIM_SRC_EXTCLK);
		SFSET_SetCond(sfd, SFTIM_COND_VSYNCTIME, 0);
	} else {
		SFSET_SetCond(sfd, SFTIM_COND_VSYNCTIME, 1);
		SFSET_SetCond(sfd, SFTIM_COND_TIMESRC, SFTIM_SRC_VSYNC);
		sfd->tim.extclkfn = NULL;
	}
	return 0;
}

s32 SFD_UpdateTime(SfdObj* sfd)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFTIM_ERR_UPDATETIME);
	}
	if (SFSET_GetCond(sfd, SFTIM_COND_VSYNCTIME) == 1) {
		return 0;
	}
	sftim_UpdateTime(sfd);
	return 0;
}

void sftim_UpdateTime(SfdObj* sfd)
{
	s32 time;
	s32 tunit;

	SFTIM_GetNowTime(sfd, &time, &tunit);
	if (sfd->tim.time != time || sfd->tim.tunit != tunit) {
		sftim_ResetVtimeTmr(sfd, &sfd->tim);
		sfd->tim.time  = time;
		sfd->tim.tunit = tunit;
	}
	sfd->chg = 1;
}

void SFTIM_SetTimeFn(SfdObj* sfd, SftimGetTimeFn fn, s32 src)
{
	sfd->tim.timefn[src] = fn;
}

void SFTIM_Tc2Time(SftimTcode* tc, s32* time, s32* tunit)
{
	SftimTc2TimeFn fn;
	s32 rate;

	rate = SFTIM_prate[tc->prate];
	fn   = sftim_tc2time[tc->prate][tc->drop];
	if (fn == NULL) {
		SFLIB_SetErr(NULL, SFTIM_ERR_TCODE);
		*time  = 0;
		*tunit = 1;
		return;
	}
	fn(rate, tc, time, tunit);
}

void sftim_Tc2TimeN(s32 rate, SftimTcode* tc, s32* time, s32* tunit)
{
	s32 sec;

	sec    = tc->min * 60 + tc->hour * 3600 + tc->sec;
	*time  = (tc->frm + tc->fld) * 1000 + sec * rate;
	*tunit = rate;
}

void sftim_Tc2Time23N(s32 rate, SftimTcode* tc, s32* time, s32* tunit)
{
	*time
	    = (tc->frm + tc->fld) * 1000 + (tc->min * 1440000 + tc->hour * 86400000 + tc->sec * 24000);
	*tunit = 24000;
	*tunit = rate;
}

void sftim_Tc2Time29N(s32 rate, SftimTcode* tc, s32* time, s32* tunit)
{
	*time
	    = (tc->frm + tc->fld) * 1000 + (tc->min * 1800000 + tc->hour * 108000000 + tc->sec * 30000);
	*tunit = 30000;
	*tunit = rate;
}

void sftim_Tc2Time59N(s32 rate, SftimTcode* tc, s32* time, s32* tunit)
{
	*time
	    = (tc->frm + tc->fld) * 1000 + (tc->min * 3600000 + tc->hour * 216000000 + tc->sec * 60000);
	*tunit = 60000;
	*tunit = rate;
}

void sftim_Tc2Time23D(s32 rate, SftimTcode* tc, s32* time, s32* tunit)
{
	*time
	    = (tc->frm
	          + (tc->hour * 86292 + (tc->min * 1438 + (tc->min / 10) * 2 + tc->sec * 24) + tc->fld))
	    * 1000;
	*tunit = rate;
}

void sftim_Tc2Time29D(s32 rate, SftimTcode* tc, s32* time, s32* tunit)
{
	*time = (tc->frm
	            + (tc->hour * 107892 + (tc->min * 1798 + (tc->min / 10) * 2 + tc->sec * 30)
	                + tc->fld))
	    * 1000;
	*tunit = rate;
}

void sftim_Tc2Time59D(s32 rate, SftimTcode* tc, s32* time, s32* tunit)
{
	*time = (tc->frm
	            + (tc->hour * 215892 + (tc->min * 3598 + (tc->min / 10) * 2 + tc->sec * 60)
	                + tc->fld))
	    * 1000;
	*tunit = rate;
}

void SFTIM_Pause(SfdObj* sfd, s32 sw)
{
	s32 time;
	s32 tunit;

	switch (sw) {
		case 0:
		case 1:
			break;
		case 2:
			SFTIM_GetTimeOneFrmVideo(sfd, &time, &tunit);
			sftim_AddHnVbIn(sfd, time, tunit);
			sftim_AddExtClock(sfd, time, tunit);
			break;
	}
}

void sftim_AddHnVbIn(SfdObj* sfd, s32 time, s32 tunit)
{
	s32 add;

	add = UTY_MulDiv(SFLIB_libwork.tim.vhz, time, tunit);
	sfd->tim.vbtime += add;
	sfd->tim.exectime += add;
}

void sftim_AddExtClock(SfdObj* sfd, s32 time, s32 tunit)
{
	sfd->tim.extclktime += UTY_MulDiv(sfd->tim.extclktunit, time, tunit);
}

void SFTIM_GetTimeOneFrmVideo(SfdObj* sfd, s32* time, s32* tunit)
{
	s32 prate;

	prate = sfd->prate;
	if (prate == 0) {
		*time  = 0;
		*tunit = 29970;
		return;
	}
	*time  = 1000;
	*tunit = SFTIM_prate[prate];
}

s32 SFD_GetFps(SfdObj* sfd, s32* fps)
{
	*fps = -1;
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFTIM_ERR_GETFPS);
	}
	if (sfd->prate == 0) {
		return 0;
	}
	*fps = SFTIM_prate[sfd->prate];
	return 0;
}

s32 SFD_GetPlayFps(SfdObj* sfd, s32* fps)
{
	*fps = -1;
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFTIM_ERR_GETPLAYFPS);
	}
	if (sfd->prate == 0) {
		return 0;
	}
	*fps = UTY_MulDiv(SFTIM_prate[sfd->prate], sfd->tim.speed, 1000);
	return 0;
}

s32 SFTIM_IsGetFrmTime(SfdObj* sfd, SftimTtu* ttu)
{
	if (ttu == NULL) {
		return 0;
	}
	return SFTIM_IsGetFrmTimeTunit(sfd, ttu->unk0[5], ttu->unk0[6]);
}

s32 SFTIM_IsGetFrmTimeTunit(SfdObj* sfd, s32 time, s32 tunit)
{
	s32 exec;

	if (sfd->unk9D8 != 0) {
		return 1;
	}
	SFTIM_IsExecTime(sfd, time, tunit, &exec, sfd->unkA50);
	return exec;
}

s32 SFD_OutDispSync(SfdObj* sfd, s32 time, s32 tunit)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFTIM_ERR_OUTDISPSYNC);
	}
	sfd->tim.dispcnt++;
	sfd->tim.disptime  = time;
	sfd->tim.disptunit = tunit;
	sfd->chg           = 1;
	return 0;
}

s32 SFD_IsDrawTime(SfdObj* sfd, s32 time, s32 tunit, s32* draw)
{
	*draw = 0;
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFTIM_ERR_ISDRAWTIME);
	}
	if (sfd->unk9D8 == 0) {
		*draw = 1;
		return 0;
	}
	if (sfd->unk4C != SFTIM_STAT_PLAY) {
		*draw = 0;
		return 0;
	}
	SFTIM_IsExecTime(sfd, time, tunit, draw, sfd->unkA54);
	return 0;
}

void SFTIM_IsExecTime(SfdObj* sfd, s32 time, s32 tunit, s32* exec, s32 ofs)
{
	SflibWork* lib = &SFLIB_libwork;
	s32 ntime;
	s32 ntunit;
	f32 ftime;
	f32 fnow;

	SFTIM_GetTime(sfd, &ntime, &ntunit);
	if (ntunit == 1) {
		if (ntime == -2) {
			*exec = 1;
			return;
		}
		sftim_IsTakeOffExecTime(sfd, time, tunit, exec);
		return;
	}
	ntime += ntunit * ofs / lib->tim.vhz;
	ftime = 10000.0f * time / tunit;
	fnow  = 10000.0f * ntime / ntunit;
	if (sfd->unk9DC != 1) {
		sftim_IsGrExecTime(sfd, exec, ftime, fnow);
		return;
	}
	if (ftime <= fnow) {
		*exec = 1;
		return;
	}
	*exec = 0;
}

void sftim_IsTakeOffExecTime(SfdObj* sfd, s32 time, s32 tunit, s32* exec)
{
	SflibWork* lib = &SFLIB_libwork;

	if (sfd->tim.exectime < 0) {
		sfd->tim.exectime = 0;
		*exec             = 1;
		return;
	}
	if (UTY_CmpTime(time, tunit, sfd->tim.exectime, lib->tim.vhz) != 0) {
		*exec = 1;
		return;
	}
	*exec = 0;
}

void sftim_IsGrExecTime(SfdObj* sfd, s32* exec, f32 ftime, f32 fnow)
{
	f32 tol;

	tol = sfd->unkA58;
	if (fnow + tol < ftime) {
		*exec = 0;
		return;
	}
	if (fnow - tol >= ftime) {
		*exec = 1;
		if (sfd->tim.grlast != ftime && sfd->tim.grtime != ftime) {
			sfd->tim.grtime = ftime;
			sfd->tim.grcnt++;
		}
		return;
	}
	if (sfd->tim.grcnt
	    <= ((SFLIB_libwork.tim.vhz == 59940 && sfd->prate <= 2 && sfd->tim.speed == 1000) ? 1
	                                                                                      : 0)) {
		*exec = sfd->tim.grres;
	} else if (fnow < ftime) {
		*exec = 0;
	} else {
		*exec = 1;
	}
	sfd->tim.grcnt  = 0;
	sfd->tim.grres  = *exec;
	sfd->tim.grlast = ftime;
}

s32 SFTIM_IsVideoTerm(SfdObj* sfd)
{
	s32 etime;
	s32 etunit;
	s32 time;
	s32 tunit;

	etime  = sfd->tim.vtermtime;
	etunit = sfd->tim.vtermtunit;
	if (sfd->unk94C == 0) {
		return 1;
	}
	if (etime == SFTIM_NOTIME) {
		return 0;
	}
	SFTIM_GetTime(sfd, &time, &tunit);
	etime += etunit * 2000 / 59940;
	if (UTY_CmpTime(etime, etunit, time, tunit) != 0) {
		return 1;
	}
	return 0;
}

void SFTIM_SetSpeed(SfdObj* sfd, s32 speed)
{
	sfd->tim.speed = speed;
}

s32 SFTIM_GetSpeed(SfdObj* sfd)
{
	return sfd->tim.speed;
}
