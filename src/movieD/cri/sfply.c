/*
 * CRI Sofdec playback control (SFPLY) for movieD.
 *
 * SFPLY creates, starts, stops and destroys Sofdec handles, runs the per-handle
 * server state machine (stop, prepare, standby, play) and keeps the library
 * default conditions. The SFD_*, SFPLY_* and sfply_* names, the callee names
 * and the SFPLY_cond_dfl table name are CORROBORATED by the PS2 build symbols
 * and relocations. The handle layout is a partial view; field names are
 * inferred from use.
 *
 * Status: 54 of 63 functions match. The open differences come from the
 * compiler's automatic inlining and are UNKNOWN in source form:
 * - sfply_InitHn and sfply_StatPrep are inlined here but called in the
 *   retail build (into SFD_Create and sfply_ExecOne). Their inline cost has to
 *   be higher than this source gives; adding dead statements reproduces the
 *   retail calls, so the original is assumed to carry more source than its
 *   code shows. Because sfply_InitHn is inlined into sfply_ResetHn, that
 *   function is in turn too large to be inlined into SFPLY_Stop, which changes
 *   SFPLY_Stop, SFD_Stop and SFD_Destroy as well.
 * - SFD_ExecServer: retail keeps the handle table base in a second register
 *   for the inlined SFPLY_DecideSvrStat.
 * - sfply_StatPlay: retail tests the request state against 5 before 6.
 * - sfply_EnoughAiData: epilogue scheduling; the form that matches it
 *   standalone breaks its inlined copies in sfply_IsBpaOff and sfply_ChkBpa.
 */
#include "types.h"
#include "cri/sj.h"

/* Number of conditions. */
#define SFPLY_COND_NUM 100

/* Number of handles the library tracks. */
#define SFPLY_HN_NUM 8

/* Handle states (names HYPOTHESIS, from the sfply_Stat* handlers). */
#define SFPLY_STAT_STOP 1
#define SFPLY_STAT_PREP 2
#define SFPLY_STAT_STBY 3
#define SFPLY_STAT_PLAY 4
#define SFPLY_STAT_FIN  6

/* Conditions read here (meaning inferred from use). */
#define SFPLY_COND_VPLAY    5  /* video stream present */
#define SFPLY_COND_APLAY    6  /* audio stream present */
#define SFPLY_COND_SUPPLY   8  /* data supplied through the write pointer */
#define SFPLY_COND_STSYNC   14 /* wait for synchronous start */
#define SFPLY_COND_SYNCMODE 15 /* synchronisation mode */
#define SFPLY_COND_ETIME    20 /* end time */
#define SFPLY_COND_ETUNIT   21 /* end time unit */
#define SFPLY_COND_ETRG     25 /* end trigger */
#define SFPLY_COND_DECPICCB 36 /* decoded-picture callback */
#define SFPLY_COND_SKPPICCB 37 /* skipped-picture callback */
#define SFPLY_COND_STSYNCNF 45 /* frames needed before a synchronous start */
#define SFPLY_COND_STANDBY  47 /* start through SFPL2_Standby */
#define SFPLY_COND_STAGTIME 54 /* auto stop time (ms) */
#define SFPLY_COND_BPA      67 /* buffer pause enable */
#define SFPLY_COND_BPAON    68 /* buffer pause on margin */
#define SFPLY_COND_BPAOFF   69 /* buffer pause off margin */
#define SFPLY_COND_BPAVDAT  70 /* video data size that ends a buffer pause */

/* Value of the SFPLY_cond_dfl check word. */
#define SFPLY_COND_DFL_CHK 0x5A5A5A5A

/* SFLIB_SetErr codes. */
#define SFPLY_ERR_DESTROY   0xFF000131
#define SFPLY_ERR_START     0xFF000132
#define SFPLY_ERR_STOP      0xFF000133
#define SFPLY_ERR_GETWPTR   0xFF000134
#define SFPLY_ERR_ADDWPTR   0xFF000135
#define SFPLY_ERR_GETFRM    0xFF000136
#define SFPLY_ERR_RELFRM    0xFF000137
#define SFPLY_ERR_EXECONE   0xFF000138
#define SFPLY_ERR_SETSUPPLY 0xFF000139
#define SFPLY_ERR_CONDDFL   0xFF000201
#define SFPLY_ERR_INITHN    0xFF000202
#define SFPLY_ERR_CREPARA   0xFF000203

/* Creation parameters (0x44 bytes, see MwsfcreSfdPrm in mwsfcre.c). */
typedef struct SfplyCrePara {
	u32 unk0;      /* 0x00 */
	u32 buf;       /* 0x04 */
	u8 unk8[0x34]; /* 0x08 */
	u32 work;      /* 0x3C */
	u32 worksize;  /* 0x40 */
} SfplyCrePara;

/* Movie information (16 words). */
typedef struct SfplyMvInf {
	s32 prm[16];
} SfplyMvInf;

/* Playback information (16 words). */
typedef struct SfplyPlyInf {
	s32 ndecpic;  /* 0x00 (decoded pictures) */
	s32 nskppic;  /* 0x04 (skipped pictures) */
	s32 unk8;     /* 0x08 */
	s32 unkC;     /* 0x0C */
	s32 unk10;    /* 0x10 */
	s32 frmflg;   /* 0x14 (a frame is held through SFD_GetFrm) */
	s32 bpa;      /* 0x18 (buffer pause active) */
	s32 nbpa;     /* 0x1C (buffer pauses so far) */
	s32 unk20;    /* 0x20 (checked before a video buffer pause) */
	s32 unk24;    /* 0x24 */
	s32 unk28[6]; /* 0x28 */
} SfplyPlyInf;

/* Running statistics of timer samples (see sftmr.c), 0x20 bytes. */
typedef struct SfplyTsum {
	s64 sum; /* 0x00 */
	s64 min; /* 0x08 */
	s64 max; /* 0x10 */
	s32 cnt; /* 0x18 */
} SfplyTsum;

/* Timer information. */
typedef struct SfplyTmrInf {
	SfplyTsum tsum[5]; /* 0x00 */
	SfplyTsum svr;     /* 0xA0 (server time) */
} SfplyTmrInf;

/* Time state (partial, see SftimHn in sftim.c), 0x480 bytes. */
typedef struct SfplyTim {
	u8 unk0[0x240];
	s32 unk240; /* 0x240 (time) */
	s32 unk244; /* 0x244 (time unit) */
	u8 unk248[0x26C - 0x248];
	s32 dispcnt; /* 0x26C */
	u8 unk270[0x288 - 0x270];
	s32 exectime; /* 0x288 */
	u8 unk28C[0x480 - 0x28C];
} SfplyTim;

/* Transfer buffer (partial), 0x74 bytes. */
typedef struct SfplyBuf {
	u8 unk0[0x4];
	CriStream* sj; /* 0x04 */
	u8 unk8[0x4];
	s32 size; /* 0x0C */
	u8 unk10[0x64];
} SfplyBuf;

/* Transfer module state (partial), 0x44 bytes. */
typedef struct SfplyTrn {
	u8 unk0[0x10];
	s32 ibuf;       /* 0x10 (input buffer) */
	s32 obuf;       /* 0x14 (output buffer) */
	u8 unk18[0x2C]; /* 0x18 */
} SfplyTrn;

/* Sofdec handle (partial), 0x29D8 bytes. */
typedef struct SfdObj {
	SfplyCrePara cpara; /* 0x0000 */
	s32 svrreq;         /* 0x0044 (server run requested) */
	s32 stat;           /* 0x0048 */
	s32 reqstat;        /* 0x004C */
	s32 pause;          /* 0x0050 */
	s32 unk54;          /* 0x0054 */
	u8 unk58[0x78 - 0x58];
	u8 fhd[0x90C - 0x78];        /* 0x0078 (Sofdec header, see sfsee.c) */
	SfplyMvInf mvinf;            /* 0x090C */
	SfplyPlyInf plyinf;          /* 0x094C */
	u8 errinf[0x9A0 - 0x98C];    /* 0x098C */
	s32 cond[SFPLY_COND_NUM];    /* 0x09A0 */
	s32 usrcond[SFPLY_COND_NUM]; /* 0x0B30 */
	SfplyTim tim;                /* 0x0CC0 */
	u8 bufhn[0x10];              /* 0x1140 */
	SfplyBuf buf[8];             /* 0x1150 */
	u8 unk14F0[0x1AA0 - 0x14F0];
	SfplyTrn trn[9]; /* 0x1AA0 */
	u8 unk1D04[0x2908 - 0x1D04];
	u8 see[0x10];       /* 0x2908 */
	SfplyTmrInf tmrinf; /* 0x2918 */
} SfdObj;

/* Sofdec library work (partial). */
typedef struct SflibWork {
	s32 cond[SFPLY_COND_NUM]; /* 0x000 (defaults for new handles) */
	u8 unk190[0x198 - 0x190];
	s32 svrstat; /* 0x198 */
	u8 unk19C[0x1FC - 0x19C];
	s32 resetflg; /* 0x1FC */
	u8 unk200[0x204 - 0x200];
	SfdObj* hn[SFPLY_HN_NUM]; /* 0x204 */
} SflibWork;

typedef void (*SfplyPicCb)(SfdObj* sfd, s32 arg, SfplyPlyInf* plyinf);

extern SflibWork SFLIB_libwork;

s32 SFLIB_CheckHn(SfdObj* sfd);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);
void SFLIB_InitErrInf(void* errinf);
void SFLIB_LockCs(void* cs);
void SFLIB_UnlockCs(void* cs);
void MEM_Copy(void* dst, const void* src, s32 n);
void UTY_MemsetDword(void* dst, s32 val, u32 n);
s64 UTY_GetTmr(void);
s32 UTY_CmpTime(s32 time1, s32 tunit1, s32 time2, s32 tunit2);
s32 UTY_MulDiv(s32 a, s32 b, s32 c);
void SFTMR_InitTsum(SfplyTsum* ts);
void SFTMR_AddTsum(SfplyTsum* ts, s64 tmr);
void SFHDS_InitFhd(void* fhd);
void SFHDS_FinishFhd(void* fhd);
s32 SFBUF_InitHn(SfdObj* sfd, void* bufhn, SfplyCrePara* cpara);
void SFBUF_DestroySj(SfdObj* sfd);
s32 SFBUF_SetSupplySj(SfdObj* sfd, void* supply);
void SFBUF_SetTermFlg(SfdObj* sfd, s32 bufno, s32 flg);
s32 SFBUF_GetTermFlg(SfdObj* sfd, s32 bufno);
s32 SFBUF_GetWTot(SfdObj* sfd, s32 bufno);
s32 SFBUF_GetRTot(SfdObj* sfd, s32 bufno);
s32 SFBUF_RingGetDataSiz(SfdObj* sfd, s32 bufno);
void SFTIM_InitHn(SfdObj* sfd, SfplyTim* tim);
void SFTIM_VbIn(void);
s32 SFTIM_GetTime(SfdObj* sfd, s32* time, s32* tunit);
s32 SFTIM_GetTimeSub(SfdObj* sfd, s32* time, s32* tunit);
s32 SFTIM_IsStagnant(SfdObj* sfd);
s32 SFD_CmpTime(s32 time1, s32 tunit1, s32 time2, s32 tunit2);
s32 SFTRN_InitHn(SfdObj* sfd, SfplyTrn* trn, SfplyCrePara* cpara, s32 arg3);
s32 SFTRN_CallTrSetup(SfdObj* sfd, s32 no);
s32 SFTRN_CallTrtTrif(SfdObj* sfd, s32 trno, s32 no, s32 arg1, s32 arg2);
s32 SFTRN_GetPrepFlg(SfdObj* sfd, s32 trno);
s32 SFTRN_GetTermFlg(SfdObj* sfd, s32 trno);
s32 SFTRN_IsSetup(SfdObj* sfd, s32 trno);
void SFSEE_InitHn(void* see);
void SFSEE_ExecServer(SfdObj* sfd);
void SFSEE_FixAvPlay(SfdObj* sfd, s32 vplay, s32 aplay);
s32 SFSET_GetCond(SfdObj* sfd, s32 cond);
void SFSET_SetCond(SfdObj* sfd, s32 cond, s32 val);
s32 SFPL2_Standby(SfdObj* sfd);
s32 SFPL2_Pause(SfdObj* sfd, s32 sw);

void SFPLY_Init(void);
void sfply_ChkCondDfl(void);
void SFD_VbIn(void);
void SFD_VbOut(void);
s32 SFD_IsHnSvrWait(SfdObj* sfd);
s32 SFD_IsSvrWait(void);
s32 SFD_ExecOne(SfdObj* sfd);
s32 SFD_ExecServer(void);
void sfply_ExecOne(SfdObj* sfd);
void sfply_ExecOneSub(SfdObj* sfd);
s32 sfply_TrExecServer(SfdObj* sfd);
s32 sfply_StatStop(SfdObj* sfd);
s32 sfply_StatPrep(SfdObj* sfd);
s32 sfply_IsPrepEnd(SfdObj* sfd);
void sfply_AdjustPrepEnd(SfdObj* sfd);
void sfply_FixAvPlay(SfdObj* sfd);
void sfply_AdjustSyncMode(SfdObj* sfd);
void sfply_AdjustEtrg(SfdObj* sfd);
s32 sfply_StatStby(SfdObj* sfd);
s32 sfply_StatPlay(SfdObj* sfd);
s32 sfply_StatFin(SfdObj* sfd);
s32 sfply_IsStartSync(SfdObj* sfd);
s32 sfply_ChkBpa(SfdObj* sfd);
s32 sfply_IsBpaOn(SfdObj* sfd);
s32 sfply_IsBpaOff(SfdObj* sfd);
s32 sfply_IsAnyoneTerm(SfdObj* sfd);
s32 sfply_EnoughViData(SfdObj* sfd);
s32 sfply_EnoughAiData(SfdObj* sfd);
s32 sfply_ChkFin(SfdObj* sfd);
s32 sfply_IsEtime(SfdObj* sfd);
s32 sfply_IsEtrg(SfdObj* sfd);
s32 sfply_IsStagnant(SfdObj* sfd);
s32 sfply_IsPlayTimeAutoStop(SfdObj* sfd);
s32 sfply_Fin(SfdObj* sfd);
s32 SFPLY_DecideSvrStat(void);
SfdObj* SFD_Create(SfplyCrePara* cpara, s32 arg1);
s32 sfply_ChkCrePara(SfplyCrePara* cpara);
s32 sfply_SearchFreeHn(void);
SfdObj* sfply_InitHn(SfplyCrePara* cpara, s32 arg1);
void sfply_InitMvInf(SfplyMvInf* mvinf);
void sfply_InitPlyInf(SfplyPlyInf* plyinf);
void sfply_InitTmrInf(SfplyTmrInf* tmrinf);
void SFPLY_AddDecPic(SfdObj* sfd, s32 n, s32 arg);
void SFPLY_AddSkipPic(SfdObj* sfd, s32 n, s32 arg);
s32 sfply_TrCreate(SfdObj* sfd);
void SFD_Destroy(SfdObj* sfd);
s32 sfply_TrDestroy(SfdObj* sfd);
s32 SFD_Start(SfdObj* sfd);
s32 sfply_Start(SfdObj* sfd);
s32 sfply_TrStart(SfdObj* sfd);
s32 SFD_Stop(SfdObj* sfd);
s32 SFPLY_Stop(SfdObj* sfd);
void SFPLY_SetResetFlg(s32 flg);
s32 SFPLY_GetResetFlg(void);
s32 sfply_TrStop(SfdObj* sfd);
s32 sfply_ResetHn(SfdObj* sfd);
s32 SFD_GetWritePtr(SfdObj* sfd, s32* wpinf);
s32 SFD_AddWritePtr(SfdObj* sfd, s32 len1, s32 len2);
s32 SFD_TermSupply(SfdObj* sfd);
s32 SFPLY_IsTermSupply(SfdObj* sfd);
void SFD_GetFrm(SfdObj* sfd, void** frm);
void SFD_RelFrm(SfdObj* sfd, void* frm);
void SFD_SetSupplySj(SfdObj* sfd, void* supply);

/* Library default conditions. The word after the 100 conditions is UNKNOWN;
 * entry 73 is a check word that SFPLY_Init verifies. */
/* clang-format off */
const s32 SFPLY_cond_dfl[SFPLY_COND_NUM + 1] = {
	1, 1, 1, 1, 1, 1, 1, 0, 0, 0,
	0, 0, 1, 1, 0, 1, 0, 1, -3, 1,
	-4, 1, 0, 3, 0x1000, 0, 1, 60, 1, -1,
	-1, 0, 0, 0, 0, 0, 0, 0, 1, 0,
	-30000, -14000, 8000, 59940, 4000, 4000, 41, 0, 0, 0,
	0, 5, 0, 5, 0x022291E0, 0, 0, 0, 0x7FFFFFFF, 0,
	0, 1, 10, 16683, 200000, -16683, -16683, 1, 66732, 133464,
	512000, 1, 1, SFPLY_COND_DFL_CHK
};
/* clang-format on */

void SFPLY_Init(void)
{
	sfply_ChkCondDfl();
}

void sfply_ChkCondDfl(void)
{
	if (SFPLY_cond_dfl[73] != SFPLY_COND_DFL_CHK) {
		SFLIB_SetErr(NULL, SFPLY_ERR_CONDDFL);
	}
}

void SFD_VbIn(void)
{
	SFTIM_VbIn();
}

void SFD_VbOut(void) { }

s32 SFD_IsHnSvrWait(SfdObj* sfd)
{
	if ((u32)(sfd->stat - SFPLY_STAT_STOP) > SFPLY_STAT_PLAY - SFPLY_STAT_STOP) {
		return 1;
	}
	if (sfd->svrreq != 0) {
		return 0;
	}
	return 1;
}

s32 SFD_IsSvrWait(void)
{
	SfdObj** hn;
	s32 i;
	SfdObj* sfd;

	hn = SFLIB_libwork.hn;
	for (i = 0; i < SFPLY_HN_NUM; i++) {
		sfd = hn[i];
		if (sfd != NULL && SFD_IsHnSvrWait(sfd) == 0) {
			return 0;
		}
	}
	return 1;
}

s32 SFD_ExecOne(SfdObj* sfd)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFPLY_ERR_EXECONE);
	}
	sfd->svrreq = 1;
	sfply_ExecOne(sfd);
	return 0;
}

s32 SFD_ExecServer(void)
{
	s32 i;
	SfdObj** hn;

	hn = SFLIB_libwork.hn;
	for (i = 0; i < SFPLY_HN_NUM; i++) {
		if (hn[i] != NULL) {
			sfply_ExecOne(hn[i]);
		}
	}
	return SFPLY_DecideSvrStat();
}

void sfply_ExecOne(SfdObj* sfd)
{
	s32 stat;
	s64 tmr;

	stat = sfd->stat;
	if (stat < SFPLY_STAT_STOP || stat > SFPLY_STAT_PLAY) {
		return;
	}
	if (sfd->svrreq == 0) {
		return;
	}
	sfd->svrreq = 0;
	tmr         = UTY_GetTmr();
	if (stat == SFPLY_STAT_PREP || stat == SFPLY_STAT_STBY || stat == SFPLY_STAT_PLAY) {
		sfply_ExecOneSub(sfd);
	}
	stat = sfd->stat;
	switch (stat) {
		case SFPLY_STAT_STOP:
			stat = sfply_StatStop(sfd);
			break;
		case SFPLY_STAT_PREP:
			stat = sfply_StatPrep(sfd);
			break;
		case SFPLY_STAT_STBY:
			stat = sfply_StatStby(sfd);
			break;
		case SFPLY_STAT_PLAY:
			stat = sfply_StatPlay(sfd);
			break;
		case SFPLY_STAT_FIN:
			stat = sfply_StatFin(sfd);
			break;
	}
	sfd->stat = stat;
	SFTMR_AddTsum(&sfd->tmrinf.svr, UTY_GetTmr() - tmr);
}

void sfply_ExecOneSub(SfdObj* sfd)
{
	sfply_TrExecServer(sfd);
	SFSEE_ExecServer(sfd);
}

s32 sfply_TrExecServer(SfdObj* sfd)
{
	return SFTRN_CallTrSetup(sfd, 2);
}

s32 sfply_StatStop(SfdObj* sfd)
{
	s32 stat;

	stat = sfd->stat;
	switch (sfd->reqstat) {
		case SFPLY_STAT_PREP:
		case SFPLY_STAT_STBY:
		case SFPLY_STAT_PLAY:
		case SFPLY_STAT_FIN:
			stat = SFPLY_STAT_PREP;
			break;
		case 5:
			break;
	}
	return stat;
}

s32 sfply_StatPrep(SfdObj* sfd)
{
	s32 reqstat;
	s32 stat;

	stat    = sfd->stat;
	reqstat = sfd->reqstat;
	if (sfply_IsPrepEnd(sfd) == 0) {
		return stat;
	}
	sfply_AdjustPrepEnd(sfd);
	switch (reqstat) {
		case SFPLY_STAT_PREP:
			stat = SFPLY_STAT_PREP;
			break;
		case SFPLY_STAT_STBY:
			stat = SFPLY_STAT_STBY;
			break;
		case SFPLY_STAT_PLAY:
		case SFPLY_STAT_FIN:
			if (sfply_IsStartSync(sfd) != 0) {
				SFTRN_CallTrtTrif(sfd, 7, 6, 0, 0);
				stat = SFPLY_STAT_PLAY;
			} else {
				stat = SFPLY_STAT_STBY;
			}
			break;
	}
	return stat;
}

s32 sfply_IsPrepEnd(SfdObj* sfd)
{
	s32 vend;
	s32 aend;

	if (SFSET_GetCond(sfd, SFPLY_COND_VPLAY) == 0) {
		vend = 1;
	} else {
		vend = SFTRN_GetPrepFlg(sfd, 6);
		vend |= SFTRN_GetTermFlg(sfd, 6);
	}
	if (SFSET_GetCond(sfd, SFPLY_COND_APLAY) == 0) {
		aend = 1;
	} else {
		aend = SFTRN_GetPrepFlg(sfd, 7);
		aend |= SFTRN_GetTermFlg(sfd, 7);
	}
	if (vend == 0 || aend == 0) {
		return 0;
	}
	return 1;
}

void sfply_AdjustPrepEnd(SfdObj* sfd)
{
	sfply_FixAvPlay(sfd);
	sfply_AdjustSyncMode(sfd);
	sfply_AdjustEtrg(sfd);
}

void sfply_FixAvPlay(SfdObj* sfd)
{
	if (sfd->cond[SFPLY_COND_VPLAY] == 1 && SFBUF_GetWTot(sfd, 1) == 0
	    && SFBUF_GetRTot(sfd, 1) == 0) {
		sfd->cond[SFPLY_COND_VPLAY] = 0;
	}
	if (sfd->cond[SFPLY_COND_APLAY] == 1 && SFBUF_GetWTot(sfd, 2) == 0
	    && SFBUF_GetRTot(sfd, 2) == 0) {
		sfd->cond[SFPLY_COND_APLAY] = 0;
	}
	SFSEE_FixAvPlay(sfd, sfd->cond[SFPLY_COND_VPLAY], sfd->cond[SFPLY_COND_APLAY]);
}

void sfply_AdjustSyncMode(SfdObj* sfd)
{
	if (sfd->cond[SFPLY_COND_APLAY] == 0 && sfd->cond[SFPLY_COND_SYNCMODE] == 2) {
		SFSET_SetCond(sfd, SFPLY_COND_SYNCMODE, 1);
	}
	if (sfd->cond[SFPLY_COND_VPLAY] == 0 && sfd->cond[SFPLY_COND_SYNCMODE] == 1) {
		SFSET_SetCond(sfd, SFPLY_COND_SYNCMODE, 2);
	}
}

void sfply_AdjustEtrg(SfdObj* sfd)
{
	s32 flg;
	s32 etrg;

	flg = 0;
	if (sfd->cond[SFPLY_COND_APLAY] == 1) {
		flg |= 1;
	}
	if (sfd->cond[SFPLY_COND_VPLAY] == 1) {
		flg |= 2;
	}
	switch (flg) {
		case 1:
			etrg = 1;
			break;
		case 2:
			etrg = 2;
			break;
		case 3:
			etrg = SFSET_GetCond(sfd, SFPLY_COND_ETRG);
			break;
		default:
			etrg = 3;
			break;
	}
	SFSET_SetCond(sfd, SFPLY_COND_ETRG, etrg);
}

s32 sfply_StatStby(SfdObj* sfd)
{
	s32 stat;

	stat = sfd->stat;
	switch (sfd->reqstat) {
		case SFPLY_STAT_PREP:
			stat = SFPLY_STAT_PREP;
			break;
		case SFPLY_STAT_STBY:
			stat = SFPLY_STAT_STBY;
			break;
		case SFPLY_STAT_PLAY:
		case SFPLY_STAT_FIN:
			if (sfply_IsStartSync(sfd) != 0) {
				SFTRN_CallTrtTrif(sfd, 7, 6, 0, 0);
				stat = SFPLY_STAT_PLAY;
			}
			break;
	}
	return stat;
}

s32 sfply_StatPlay(SfdObj* sfd)
{
	s32 stat;

	if (sfply_ChkFin(sfd) != 0) {
		return sfd->stat;
	}
	if (sfply_ChkBpa(sfd) != 0) {
		return sfd->stat;
	}
	stat = sfd->stat;
	switch (sfd->reqstat) {
		case 5:
			break;
		case SFPLY_STAT_FIN:
			stat = SFPLY_STAT_FIN;
			break;
	}
	return stat;
}

s32 sfply_StatFin(SfdObj* sfd)
{
	return sfd->stat;
}

s32 sfply_IsStartSync(SfdObj* sfd)
{
	if (sfd->cond[SFPLY_COND_STSYNC] == 0) {
		return 1;
	}
	if (sfd->cond[SFPLY_COND_VPLAY] == 0) {
		return 1;
	}
	if (sfd->tim.dispcnt != 0) {
		return 1;
	}
	if (sfd->tim.exectime >= sfd->cond[SFPLY_COND_STSYNCNF]) {
		return 1;
	}
	if (sfply_IsEtrg(sfd) != 0) {
		return 1;
	}
	return 0;
}

s32 sfply_ChkBpa(SfdObj* sfd)
{
	u8 cs[4];
	s32 ret;

	SFLIB_LockCs(cs);
	ret = 0;
	if (sfd->plyinf.bpa == 0) {
		if (sfply_IsBpaOn(sfd) != 0) {
			sfd->plyinf.bpa = 1;
			sfd->plyinf.nbpa++;
			ret = SFPL2_Pause(sfd, 1);
		}
	} else {
		if (sfply_IsBpaOff(sfd) != 0) {
			sfd->plyinf.bpa = 0;
			ret             = SFPL2_Pause(sfd, 0);
		}
	}
	SFLIB_UnlockCs(cs);
	return ret;
}

s32 sfply_IsBpaOn(SfdObj* sfd)
{
	s32 time;
	s32 tunit;
	s32 btime;
	s32 btunit;

	if (SFSET_GetCond(sfd, SFPLY_COND_BPA) == 0) {
		return 0;
	}
	if (SFSET_GetCond(sfd, SFPLY_COND_SYNCMODE) == 0) {
		return 0;
	}
	if (sfd->pause != 0) {
		return 0;
	}
	if (sfd->stat != SFPLY_STAT_PLAY) {
		return 0;
	}
	if (sfply_IsAnyoneTerm(sfd) != 0) {
		return 0;
	}
	if (SFSET_GetCond(sfd, SFPLY_COND_VPLAY) == 1 && sfd->plyinf.unk20 == 0) {
		return 0;
	}
	if (SFSET_GetCond(sfd, SFPLY_COND_APLAY) == 1 && SFBUF_RingGetDataSiz(sfd, 2) > 0) {
		return 0;
	}
	if (SFTRN_IsSetup(sfd, 1) != 0 && SFBUF_RingGetDataSiz(sfd, 0) > 0) {
		return 0;
	}
	if (SFSET_GetCond(sfd, SFPLY_COND_VPLAY) == 1 && sfply_EnoughViData(sfd) != 0) {
		return 0;
	}
	SFTIM_GetTime(sfd, &time, &tunit);
	btime  = sfd->tim.unk240;
	btunit = sfd->tim.unk244;
	btime -= UTY_MulDiv(SFSET_GetCond(sfd, SFPLY_COND_BPAON), btunit, 1000000);
	if (time <= 0 || btime <= 0) {
		return 0;
	}
	if (SFD_CmpTime(time, tunit, btime, btunit) == 0) {
		return 1;
	}
	return 0;
}

s32 sfply_IsBpaOff(SfdObj* sfd)
{
	s32 time;
	s32 tunit;
	s32 btime;
	s32 btunit;

	if (sfply_IsAnyoneTerm(sfd) != 0) {
		return 1;
	}
	if (SFSET_GetCond(sfd, SFPLY_COND_VPLAY) == 1 && sfply_EnoughViData(sfd) != 0) {
		return 1;
	}
	if (SFSET_GetCond(sfd, SFPLY_COND_APLAY) == 1 && sfply_EnoughAiData(sfd) != 0) {
		return 1;
	}
	SFTIM_GetTime(sfd, &time, &tunit);
	btime  = sfd->tim.unk240;
	btunit = sfd->tim.unk244;
	btime -= UTY_MulDiv(SFSET_GetCond(sfd, SFPLY_COND_BPAOFF), btunit, 1000000);
	if (SFD_CmpTime(time, tunit, btime, btunit) != 0) {
		return 1;
	}
	return 0;
}

s32 sfply_IsAnyoneTerm(SfdObj* sfd)
{
	s32 i;

	if (SFSET_GetCond(sfd, SFPLY_COND_VPLAY) != 0 && SFTRN_GetTermFlg(sfd, 6) != 0) {
		return 1;
	}
	if (SFSET_GetCond(sfd, SFPLY_COND_APLAY) != 0 && SFTRN_GetTermFlg(sfd, 7) != 0) {
		return 1;
	}
	for (i = 0; i < 8; i++) {
		if (SFBUF_GetTermFlg(sfd, i) != 0) {
			return 1;
		}
	}
	return 0;
}

s32 sfply_EnoughViData(SfdObj* sfd)
{
	SfplyBuf* buf;
	s32 n;

	buf = &sfd->buf[sfd->trn[2].ibuf];
	n   = buf->sj->vtbl->get(buf->sj, 1);
	if (n >= buf->size * 80 / 100 || n >= SFSET_GetCond(sfd, SFPLY_COND_BPAVDAT)) {
		return 1;
	}
	return 0;
}

s32 sfply_EnoughAiData(SfdObj* sfd)
{
	SfplyBuf* buf;
	s32 n;

	buf = &sfd->buf[sfd->trn[3].ibuf];
	n   = buf->sj->vtbl->get(buf->sj, 1);
	return n >= buf->size * 80 / 100;
}

s32 sfply_ChkFin(SfdObj* sfd)
{
	if (sfply_IsEtime(sfd) != 0 || sfply_IsEtrg(sfd) != 0 || sfply_IsStagnant(sfd) != 0
	    || sfply_IsPlayTimeAutoStop(sfd) != 0) {
		return sfply_Fin(sfd);
	}
	return 0;
}

s32 sfply_IsEtime(SfdObj* sfd)
{
	s32 etime;
	s32 etunit;
	s32 time;
	s32 tunit;

	etime  = sfd->cond[SFPLY_COND_ETIME];
	etunit = sfd->cond[SFPLY_COND_ETUNIT];
	if (etime == -4) {
		return 0;
	}
	SFTIM_GetTime(sfd, &time, &tunit);
	if (time < 0) {
		return 0;
	}
	if (UTY_CmpTime(time, tunit, etime, etunit) != 0) {
		return 0;
	}
	return 1;
}

s32 sfply_IsEtrg(SfdObj* sfd)
{
	s32 vterm;
	s32 aterm;
	s32 ret;

	if (sfd->cond[SFPLY_COND_APLAY] == 0 && sfd->cond[SFPLY_COND_VPLAY] == 0) {
		return 1;
	}
	ret   = 0;
	vterm = SFTRN_GetTermFlg(sfd, 6);
	aterm = SFTRN_GetTermFlg(sfd, 7);
	switch (SFSET_GetCond(sfd, SFPLY_COND_ETRG)) {
		case 1:
			ret = aterm;
			break;
		case 2:
			ret = vterm;
			break;
		case 3:
			ret = aterm | vterm;
			break;
		case 0:
			ret = aterm & vterm;
			break;
	}
	return ret;
}

s32 sfply_IsStagnant(SfdObj* sfd)
{
	if (sfd->stat != SFPLY_STAT_PLAY || sfd->pause == 1 || sfd->plyinf.bpa == 1) {
		return 0;
	}
	if (SFTIM_IsStagnant(sfd) != 0) {
		return 1;
	}
	return 0;
}

s32 sfply_IsPlayTimeAutoStop(SfdObj* sfd)
{
	s32 time;
	s32 tunit;

	if (sfd->stat != SFPLY_STAT_PLAY || sfd->pause == 1 || sfd->plyinf.bpa == 1) {
		return 0;
	}
	if (SFTIM_GetTimeSub(sfd, &time, &tunit) != 0) {
		return 0;
	}
	if (time < 0) {
		return 0;
	}
	if (SFD_CmpTime(SFSET_GetCond(sfd, SFPLY_COND_STAGTIME), 1000, time, tunit) != 0) {
		return 1;
	}
	return 0;
}

s32 sfply_Fin(SfdObj* sfd)
{
	s32 ret;

	ret = sfply_TrStop(sfd);
	if (ret != 0) {
		return ret;
	}
	sfd->reqstat = SFPLY_STAT_FIN;
	return 0;
}

s32 SFPLY_DecideSvrStat(void)
{
	u8 cs[4];
	s32 cnt[3];
	s32 i;
	s32 stat;
	s32 idx;
	s32 fin;
	s32 svrstat;
	SfdObj* sfd;
	SfdObj** hn;

	SFLIB_LockCs(cs);
	cnt[0] = 0;
	cnt[1] = 0;
	cnt[2] = 0;
	hn     = SFLIB_libwork.hn;
	for (i = 0; i < SFPLY_HN_NUM; i++) {
		sfd = hn[i];
		if (sfd != NULL) {
			stat = sfd->stat;
			if (stat == 0) {
				idx = 0;
			} else {
				fin = (stat == SFPLY_STAT_FIN || stat < 0);
				idx = 1;
				if (fin) {
					idx = 2;
				}
			}
			cnt[idx]++;
		}
	}
	if (cnt[1] != 0) {
		svrstat = 1;
	} else if (cnt[2] != 0) {
		svrstat = 2;
	} else {
		svrstat = 0;
	}
	SFLIB_libwork.svrstat = svrstat;
	SFLIB_UnlockCs(cs);
	return svrstat;
}

SfdObj* SFD_Create(SfplyCrePara* cpara, s32 arg1)
{
	s32 no;
	SfdObj* sfd;

	if (sfply_ChkCrePara(cpara) != 0) {
		SFLIB_SetErr(NULL, SFPLY_ERR_CREPARA);
		return NULL;
	}
	no = sfply_SearchFreeHn();
	if (no == -1) {
		return NULL;
	}
	sfd                  = sfply_InitHn(cpara, arg1);
	SFLIB_libwork.hn[no] = sfd;
	return sfd;
}

s32 sfply_ChkCrePara(SfplyCrePara* cpara)
{
	if (cpara->buf == 0) {
		return -1;
	}
	if (cpara->worksize < sizeof(SfdObj) + 0x20) {
		return -1;
	}
	return 0;
}

s32 sfply_SearchFreeHn(void)
{
	SfdObj** hn;
	s32 i;

	hn = SFLIB_libwork.hn;
	for (i = 0; i < SFPLY_HN_NUM; i++) {
		if (hn[i] == NULL) {
			return i;
		}
	}
	return -1;
}

SfdObj* sfply_InitHn(SfplyCrePara* cpara, s32 arg1)
{
	u32 work;
	SfdObj* sfd;

	work = cpara->work;
	UTY_MemsetDword((void*)work, 0, cpara->worksize >> 2);
	sfd          = (SfdObj*)((work + 0x1F) & ~0x1F);
	sfd->reqstat = 0;
	sfd->stat    = 0;
	cpara->buf   = (cpara->buf + 0x1F) & ~0x1F;
	sfd->cpara   = *cpara;
	sfd->svrreq  = 1;
	sfd->pause   = 0;
	sfd->unk54   = 0;
	SFHDS_InitFhd(sfd->fhd);
	sfply_InitMvInf(&sfd->mvinf);
	sfply_InitPlyInf(&sfd->plyinf);
	sfply_InitTmrInf(&sfd->tmrinf);
	SFLIB_InitErrInf(sfd->errinf);
	MEM_Copy(sfd->cond, SFLIB_libwork.cond, sizeof(sfd->cond));
	MEM_Copy(sfd->usrcond, SFLIB_libwork.cond, sizeof(sfd->usrcond));
	SFTIM_InitHn(sfd, &sfd->tim);
	if (SFBUF_InitHn(sfd, sfd->bufhn, cpara) != 0) {
		return NULL;
	}
	SFTRN_InitHn(sfd, sfd->trn, cpara, arg1);
	SFSEE_InitHn(sfd->see);
	if (sfply_TrCreate(sfd) != 0) {
		return NULL;
	}
	sfd->reqstat = SFPLY_STAT_STOP;
	sfd->stat    = SFPLY_STAT_STOP;
	return sfd;
}

void sfply_InitMvInf(SfplyMvInf* mvinf)
{
	UTY_MemsetDword(mvinf, 0, sizeof(SfplyMvInf) / 4);
	mvinf->prm[0]  = 0;
	mvinf->prm[1]  = 0;
	mvinf->prm[2]  = 0;
	mvinf->prm[3]  = 0;
	mvinf->prm[4]  = 0;
	mvinf->prm[5]  = 0;
	mvinf->prm[6]  = 0;
	mvinf->prm[7]  = 1;
	mvinf->prm[8]  = 0;
	mvinf->prm[9]  = -1;
	mvinf->prm[10] = -1;
	mvinf->prm[11] = -1;
}

void sfply_InitPlyInf(SfplyPlyInf* plyinf)
{
	UTY_MemsetDword(plyinf, 0, sizeof(SfplyPlyInf) / 4);
	plyinf->ndecpic = 0;
	plyinf->nskppic = 0;
	plyinf->unk8    = 0;
	plyinf->unkC    = 0;
	plyinf->unk10   = 0;
	plyinf->frmflg  = 0;
	plyinf->bpa     = 0;
	plyinf->nbpa    = 0;
	plyinf->unk20   = 0;
	plyinf->unk24   = 0;
}

void sfply_InitTmrInf(SfplyTmrInf* tmrinf)
{
	s32 i;

	UTY_MemsetDword(tmrinf, 0, sizeof(SfplyTmrInf) / 4);
	for (i = 0; i < 5; i++) {
		SFTMR_InitTsum(&tmrinf->tsum[i]);
	}
	SFTMR_InitTsum(&tmrinf->svr);
}

void SFPLY_AddDecPic(SfdObj* sfd, s32 n, s32 arg)
{
	SfplyPlyInf* plyinf;
	SfplyPicCb cb;

	plyinf = &sfd->plyinf;
	plyinf->ndecpic += n;
	cb = (SfplyPicCb)SFSET_GetCond(sfd, SFPLY_COND_DECPICCB);
	if (cb != NULL) {
		cb(sfd, arg, plyinf);
	}
}

void SFPLY_AddSkipPic(SfdObj* sfd, s32 n, s32 arg)
{
	SfplyPlyInf* plyinf;
	SfplyPicCb cb;

	plyinf = &sfd->plyinf;
	plyinf->nskppic += n;
	cb = (SfplyPicCb)SFSET_GetCond(sfd, SFPLY_COND_SKPPICCB);
	if (cb != NULL) {
		cb(sfd, arg, plyinf);
	}
}

s32 sfply_TrCreate(SfdObj* sfd)
{
	return SFTRN_CallTrSetup(sfd, 3);
}

void SFD_Destroy(SfdObj* sfd)
{
	s32 i;

	if (SFLIB_CheckHn(sfd) != 0) {
		SFLIB_SetErr(NULL, SFPLY_ERR_DESTROY);
		return;
	}
	SFPLY_Stop(sfd);
	SFHDS_FinishFhd(sfd->fhd);
	SFBUF_DestroySj(sfd);
	sfply_TrDestroy(sfd);
	for (i = 0; i < SFPLY_HN_NUM; i++) {
		if (SFLIB_libwork.hn[i] == sfd) {
			SFLIB_libwork.hn[i] = NULL;
		}
	}
}

s32 sfply_TrDestroy(SfdObj* sfd)
{
	sfd->stat    = 0;
	sfd->reqstat = 0;
	return SFTRN_CallTrSetup(sfd, 4);
}

s32 SFD_Start(SfdObj* sfd)
{
	s32 ret;

	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFPLY_ERR_START);
	}
	if (SFSET_GetCond(sfd, SFPLY_COND_STANDBY) == 1) {
		ret = SFPL2_Standby(sfd);
	} else {
		ret = sfply_Start(sfd);
	}
	sfd->svrreq = 1;
	return ret;
}

s32 sfply_Start(SfdObj* sfd)
{
	sfd->reqstat = SFPLY_STAT_PLAY;
	return 0;
}

s32 sfply_TrStart(SfdObj* sfd)
{
	s32 ret;
	s32 ret2;

	ret  = SFTRN_CallTrtTrif(sfd, 7, 6, 0, 0);
	ret2 = 0;
	if (ret != 0) {
		ret2 = ret;
	}
	return ret2;
}

s32 SFD_Stop(SfdObj* sfd)
{
	s32 ret;

	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFPLY_ERR_STOP);
	}
	ret         = SFPLY_Stop(sfd);
	sfd->svrreq = 1;
	return ret;
}

s32 SFPLY_Stop(SfdObj* sfd)
{
	u8 cs[4];
	s32 ret;

	if (sfd->stat == SFPLY_STAT_STOP) {
		return 0;
	}
	ret = sfply_TrStop(sfd);
	if (ret != 0) {
		return ret;
	}
	SFLIB_LockCs(cs);
	SFPLY_SetResetFlg(1);
	ret = sfply_ResetHn(sfd);
	SFPLY_SetResetFlg(0);
	SFLIB_UnlockCs(cs);
	if (ret != 0) {
		return ret;
	}
	return 0;
}

void SFPLY_SetResetFlg(s32 flg)
{
	SFLIB_libwork.resetflg = flg;
}

s32 SFPLY_GetResetFlg(void)
{
	return SFLIB_libwork.resetflg;
}

s32 sfply_TrStop(SfdObj* sfd)
{
	s32 ret;

	if (sfd->stat == SFPLY_STAT_PLAY) {
		ret = SFTRN_CallTrtTrif(sfd, 7, 7, 0, 0);
		if (ret != 0) {
			return ret;
		}
	}
	sfd->stat    = SFPLY_STAT_STOP;
	sfd->reqstat = SFPLY_STAT_STOP;
	return 0;
}

s32 sfply_ResetHn(SfdObj* sfd)
{
	s32 wpinf[6];
	SfplyCrePara cpara;
	s32 cond[SFPLY_COND_NUM];
	s32 supply;
	s32 ofs;
	s32 ret;

	cpara  = sfd->cpara;
	ofs    = 0;
	supply = sfd->cond[SFPLY_COND_SUPPLY];
	if (supply != 0) {
		SFD_GetWritePtr(sfd, wpinf);
		ofs = wpinf[5];
	}
	SFHDS_FinishFhd(sfd->fhd);
	SFBUF_DestroySj(sfd);
	ret = sfply_TrDestroy(sfd);
	if (ret != 0) {
		return ret;
	}
	MEM_Copy(cond, sfd->usrcond, sizeof(cond));
	sfd = sfply_InitHn(&cpara, 0);
	if (sfd == NULL) {
		return SFLIB_SetErr(NULL, SFPLY_ERR_INITHN);
	}
	MEM_Copy(sfd->cond, cond, sizeof(cond));
	MEM_Copy(sfd->usrcond, cond, sizeof(cond));
	if (supply != 0) {
		ret = SFD_GetWritePtr(sfd, wpinf);
		if (ret != 0) {
			return ret;
		}
		ret = SFD_AddWritePtr(sfd, ofs, wpinf[5]);
		if (ret != 0) {
			return ret;
		}
		SFD_TermSupply(sfd);
	}
	return 0;
}

s32 SFD_GetWritePtr(SfdObj* sfd, s32* wpinf)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFPLY_ERR_GETWPTR);
	}
	return SFTRN_CallTrtTrif(sfd, 0, 9, (s32)wpinf, 0);
}

s32 SFD_AddWritePtr(SfdObj* sfd, s32 len1, s32 len2)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFPLY_ERR_ADDWPTR);
	}
	return SFTRN_CallTrtTrif(sfd, 0, 10, len1, len2);
}

s32 SFD_TermSupply(SfdObj* sfd)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFPLY_ERR_ADDWPTR);
	}
	SFBUF_SetTermFlg(sfd, sfd->trn[0].obuf, 1);
	sfd->svrreq = 1;
	return 0;
}

s32 SFPLY_IsTermSupply(SfdObj* sfd)
{
	return SFBUF_GetTermFlg(sfd, sfd->trn[0].obuf) != 0;
}

void SFD_GetFrm(SfdObj* sfd, void** frm)
{
	*frm = NULL;
	if (SFLIB_CheckHn(sfd) != 0) {
		SFLIB_SetErr(NULL, SFPLY_ERR_GETFRM);
		return;
	}
	SFTRN_CallTrtTrif(sfd, 6, 11, (s32)frm, 0);
	if (*frm != NULL) {
		sfd->plyinf.frmflg = 1;
	}
}

void SFD_RelFrm(SfdObj* sfd, void* frm)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		SFLIB_SetErr(NULL, SFPLY_ERR_RELFRM);
		return;
	}
	sfd->plyinf.frmflg = 0;
	SFTRN_CallTrtTrif(sfd, 6, 12, (s32)frm, 0);
}

void SFD_SetSupplySj(SfdObj* sfd, void* supply)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		SFLIB_SetErr(NULL, SFPLY_ERR_SETSUPPLY);
		return;
	}
	SFBUF_SetSupplySj(sfd, supply);
}
