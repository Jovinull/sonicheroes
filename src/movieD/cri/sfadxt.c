/*
 * CRI Sofdec ADX audio transfer (SFADXT) for movieD.
 *
 * SFADXT is the audio decoder transfer module of a Sofdec handle: it creates
 * an ADXT player fed by a stream joint, copies the demultiplexed ADX stream
 * from the audio ring buffer into it, aligns the start of the audio with the
 * video (discarding or inserting silence), reports the audio time and keeps
 * the prepared and terminated flags of its buffers. The SFADXT_*, sfadxt_*
 * and SFD_SetAdxtPara function names and the sfadxt_silence, sfadxt_stat and
 * SFD_tr_ad_adxt object names are CORROBORATED by the PS2 build symbols and
 * relocations. The layouts are partial views; field names are inferred from
 * use. The retail code addresses each constant through its own symbol,
 * which this build reproduces with `#pragma pool_data off`.
 *
 * Status: 57 of 59 functions match. SFADXT_Create differs only in the
 * registers of the work area and the player handle; sfadxt_AdjustSync differs
 * in register assignment and lacks one register move of the discarded size.
 */
#include "types.h"
#include "cri/sj.h"

#pragma pool_data off

/* Transfer module numbers (see sftrn.c). */
#define SFADXT_TRNO_ADEC 3
#define SFADXT_TRNO_AOUT 7

/* Conditions (see sfset.c). */
#define SFADXT_COND_SYNC      5
#define SFADXT_COND_AUDIO     6
#define SFADXT_COND_TIMESRC   15
#define SFADXT_COND_ERRCHK    26
#define SFADXT_COND_SVRFREQ   27
#define SFADXT_COND_TMRMODE   61
#define SFADXT_COND_MOVAVE    62
#define SFADXT_COND_TOLERANCE 63
#define SFADXT_COND_EXCESSERR 64
#define SFADXT_COND_ADJSTART  65
#define SFADXT_COND_ADJPOFF   66
#define SFADXT_COND_TSTFLG    72

/* Time source: the audio time (see sftim.c). */
#define SFADXT_TIMESRC_AUDIO 2

/* Handle state: playing (see sfply.c). */
#define SFADXT_STAT_PLAYING 4

/* ADXT player states. */
#define SFADXT_ADXT_STOP    0
#define SFADXT_ADXT_DECINFO 1
#define SFADXT_ADXT_PREP    3
#define SFADXT_ADXT_PLAYING 4
#define SFADXT_ADXT_PLAYEND 5

/* Size of an ADX block of one channel. */
#define SFADXT_BLKSIZ 18
/* Size of an ADX header and offset of its copyright string. */
#define SFADXT_HDRSIZ  0x120
#define SFADXT_CRI_OFS 0x11A
/* Largest stream joint chunk copied at once. */
#define SFADXT_COPY_MAX 0x19000
/* First multiplexer version without leading silence. */
#define SFADXT_MUXVER_NOSIL 0x6C

/* SFLIB_SetErr codes. */
#define SFADXT_ERR_NOTSUP 0xFF000C03
#define SFADXT_ERR_CREATE 0xFF000C04
#define SFADXT_ERR_SJ     0xFF000C05
#define SFADXT_ERR_PARA   0xFF000C06
#define SFADXT_ERR_DEC    0xFF000C07
#define SFADXT_ERR_DEC1   0xFF000C08
#define SFADXT_ERR_DEC2   0xFF000C09
#define SFADXT_ERR_ALIGN  0xFF000C0A

typedef struct SfdObj SfdObj;

/* ADXT player (partial). */
typedef struct SfadxtAdxt {
	u8 unk0[0xC];
	void* unkC; /* 0x0C */
} SfadxtAdxt;
typedef SfadxtAdxt* ADXT;

/* Creation parameters of the ADXT player (7 words). */
typedef struct SfadxtPara {
	s32 bsize;    /* 0x00 (stream joint buffer) */
	s32 xsize;    /* 0x04 */
	s8* buf;      /* 0x08 */
	s32 maxnch;   /* 0x0C */
	s32 unk10;    /* 0x10 */
	s32 worksize; /* 0x14 */
	void* work;   /* 0x18 */
} SfadxtPara;

/* Called with each chunk of the audio ring buffer. */
typedef void (*SfadxtDataFn)(SfdObj* sfd, u8* data, s32 len, s32* used);

/* Work area of the module (0x4C bytes). */
typedef struct SfadxtWork {
	ADXT adxt;           /* 0x00 */
	CriStream* sj;       /* 0x04 */
	SfadxtPara para;     /* 0x08 */
	s32 time;            /* 0x24 (last audio time) */
	s32 tunit;           /* 0x28 */
	s32 stdby;           /* 0x2C (paused until the handle starts) */
	s32 discard;         /* 0x30 (samples still to discard) */
	s32 hdrins;          /* 0x34 (header inserted after a seek) */
	s32 exclsmpl;        /* 0x38 (samples excluded or inserted) */
	SfadxtDataFn datafn; /* 0x3C */
	s32 unk40;           /* 0x40 */
	s32 svrfreq;         /* 0x44 */
	s32 copytot;         /* 0x48 (bytes copied to the player) */
} SfadxtWork;

/* Audio output interface (see sfaoap.c). */
typedef struct SfadxtAoIf {
	void* unk0;                                      /* 0x00 */
	void (*setoutpan)(SfdObj* sfd, s32 ch, s32 pan); /* 0x04 */
	s32 (*getoutpan)(SfdObj* sfd, s32 ch);           /* 0x08 */
	void (*setoutvol)(SfdObj* sfd, s32 vol);         /* 0x0C */
	s32 (*getoutvol)(SfdObj* sfd);                   /* 0x10 */
	void (*setspeed)(SfdObj* sfd, s32 speed);        /* 0x14 */
} SfadxtAoIf;

/* ADX header information of the stream (partial, see sfsee.c). */
typedef struct SfadxtHd {
	s32 valid;    /* 0x00 */
	s32 byterate; /* 0x04 */
	s32 unk8;     /* 0x08 */
	s32 nch;      /* 0x0C */
	s32 sfreq;    /* 0x10 */
	s32 nsmpl;    /* 0x14 */
} SfadxtHd;

/* Seek information (partial, see sfsee.c). */
typedef struct SfadxtSeeInf {
	u8 unk0[0xCFC];
	SfadxtHd adxhd; /* 0xCFC */
} SfadxtSeeInf;

/* Time state of a handle (partial, see sftim.c). */
typedef struct SfadxtTim {
	u8 unk0[0x1B0];
	s32 smplwp; /* 0x1B0 */
	s32 smplrp; /* 0x1B4 */
} SfadxtTim;

/* Time stamp of SFTST (see sftst.c). */
typedef struct SfadxtTime {
	s64 time;
	s64 unit;
} SfadxtTime;

/* Synchronization test state (see sftst.c). */
typedef struct SfadxtTst {
	u8 unk0[0xB40];
} SfadxtTst;

/* Transfer module state (partial, see sfply.c), 0x44 bytes. */
typedef struct SfadxtTrn {
	u8 unk0[0x8];
	void* wk; /* 0x08 */
	u8 unkC[0x4];
	s32 ibuf; /* 0x10 (input buffer) */
	s32 obuf; /* 0x14 (output buffer) */
	u8 unk18[0x2C];
} SfadxtTrn;

/* Sofdec handle (partial). */
struct SfdObj {
	u8 unk0[0x48];
	s32 stat; /* 0x0048 */
	u8 unk4C[0x4];
	s32 pause; /* 0x0050 */
	u8 unk54[0xCC0 - 0x54];
	SfadxtTim tim; /* 0x0CC0 */
	u8 unkE78[0xF60 - 0xE78];
	SfadxtTst tst;    /* 0x0F60 */
	SfadxtTrn trn[9]; /* 0x1AA0 */
	u8 unk1D04[0x280C - 0x1D04];
	SfadxtWork adxtwk; /* 0x280C */
	u8 unk2858[0x28B8 - 0x2858];
	SfadxtAoIf aoif; /* 0x28B8 */
	u8 unk28D0[0x2908 - 0x28D0];
	SfadxtSeeInf* seeinf; /* 0x2908 */
};

/* Library work (partial, see sflib.c). */
typedef struct SfadxtLibWork {
	u8 unk0[0x200];
	ADXT adxt; /* 0x200 (player kept over a reset) */
} SfadxtLibWork;

/* Transfer module interface (see sfvom.c). */
typedef struct SfdTrIf {
	s32 (*init)(void);
	s32 (*finish)(void);
	s32 (*execserver)(SfdObj* sfd);
	s32 (*create)(SfdObj* sfd);
	s32 (*destroy)(SfdObj* sfd);
	s32 (*standby)(SfdObj* sfd);
	s32 (*start)(SfdObj* sfd);
	s32 (*stop)(SfdObj* sfd);
	s32 (*pause)(SfdObj* sfd, s32 sw);
	s32 (*getwrite)(SfdObj* sfd, s32 arg1, s32 arg2);
	s32 (*addwrite)(SfdObj* sfd, s32 arg1, s32 arg2);
	s32 (*getread)(SfdObj* sfd, void** frm);
	s32 (*addread)(SfdObj* sfd, void* frm);
	s32 (*seek)(SfdObj* sfd);
} SfdTrIf;

/* Data of a ring buffer (see sfbuf.c). */
typedef struct SfadxtRingInf {
	CriChunk ck[2];
	s32 unk10;
	s32 unk14;
	s32 unk18;
} SfadxtRingInf;

/* Work area of the module of a handle. */
#define SFADXT_WK(sfd) ((SfadxtWork*)(sfd)->trn[SFADXT_TRNO_ADEC].wk)

extern SfadxtLibWork SFLIB_libwork;

void ADXGC_SetAdjsfreqFlg(ADXT adxt, s32 flag);
ADXT ADXT_Create(s32 maxnch, void* work, s32 worksize);
void ADXT_Destroy(ADXT adxt);
s32 ADXT_DiscardSmpl(ADXT adxt, s32 nsmpl);
void ADXT_Finish(void);
s32 ADXT_GetErrCode(ADXT adxt);
s32 ADXT_GetNumChan(ADXT adxt);
s32 ADXT_GetNumSmpl(ADXT adxt);
s32 ADXT_GetOutPan(ADXT adxt, s32 ch);
s32 ADXT_GetOutVol(ADXT adxt);
s32 ADXT_GetSfreq(ADXT adxt);
s32 ADXT_GetStat(ADXT adxt);
void ADXT_GetTime(ADXT adxt, s32* ncount, s32* tscale);
void ADXT_Init(void);
void ADXT_InsertHdrSfa(ADXT adxt, s32 nch, s32 sfreq, s32 nsmpl);
s32 ADXT_InsertSilence(ADXT adxt, s32 nch, s32 nsmpl);
s32 ADXT_IsEndcode(u8* buf, s32 bsize, s32* endsize);
s32 ADXT_IsHeader(u8* buf, s32 bsize, s32* hdrsize);
void ADXT_Pause(ADXT adxt, s32 sw);
void ADXT_SetAutoRcvr(ADXT adxt, s32 rcvr);
void ADXT_SetOutPan(ADXT adxt, s32 ch, s32 pan);
void ADXT_SetOutVol(ADXT adxt, s32 vol);
void ADXT_SetSvrFreq(ADXT adxt, s32 freq);
void ADXT_SetTimeOfst(ADXT adxt, s32 ofst);
void ADXT_SetTranspose(ADXT adxt, s32 transps, s32 detune);
void ADXT_StartSj(ADXT adxt, CriStream* sj);
void ADXT_Stop(ADXT adxt);
void MEM_Copy(void* dst, const void* src, s32 n);
void SFA_Finish(void);
void SFA_Init(void);
s32 SFBUF_GetPrepFlg(SfdObj* sfd, s32 bufno);
s32 SFBUF_GetTermFlg(SfdObj* sfd, s32 bufno);
s32 SFBUF_RingAddRead(SfdObj* sfd, s32 bufno, s32 nbyte);
s32 SFBUF_RingGetRead(SfdObj* sfd, s32 bufno, SfadxtRingInf* rinf);
void SFBUF_SetPrepFlg(SfdObj* sfd, s32 bufno, s32 flg);
void SFBUF_SetTermFlg(SfdObj* sfd, s32 bufno, s32 flg);
s32 SFCON_WriteTotSmplQue(SfdObj* sfd, s32 smpl, s32 rate);
s32 SFHDS_GetMuxVerNum(SfdObj* sfd);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);
s32 SFPLY_GetResetFlg(void);
s32 SFSET_GetCond(SfdObj* sfd, s32 cond);
void SFSET_SetCond(SfdObj* sfd, s32 cond, s32 val);
s32 SFTIM_ChkRegularTime(SfdObj* sfd, s32* time, s32* tunit);
s32 SFTIM_GetAudioStartSample(SfadxtTim* tim, s32 rate);
void SFTIM_GetTimeOneFrmVideo(SfdObj* sfd, s32* time, s32* tunit);
s32 SFTIM_GetVideoStartSample(SfadxtTim* tim, s32 rate, s32* flag);
void SFTIM_SetStartTime(SfadxtTim* tim, s32 time, s32 tunit);
void SFTIM_SetTimeFn(SfdObj* sfd, s32 (*fn)(SfdObj* sfd, s32* time, s32* tunit), s32 src);
void SFTST_Calc(SfadxtTst* tst, SfadxtTime* mtime, SfadxtTime* htime, SfadxtTime* otime);
void SFTST_Create(SfadxtTst* tst);
void SFTST_GoNextFrame(SfadxtTst* tst, SfadxtTime* time);
void SFTST_Pause(SfadxtTst* tst, s32 sw);
void SFTST_SetAdjFlg(SfadxtTst* tst, s32 flg);
void SFTST_SetAdjPoff(SfadxtTst* tst, SfadxtTime* time);
void SFTST_SetAdjStart(SfadxtTst* tst, SfadxtTime* time);
void SFTST_SetExcessErr(SfadxtTst* tst, SfadxtTime* time);
void SFTST_SetMovaveRange(SfadxtTst* tst, s32 range);
void SFTST_SetTolerance(SfadxtTst* tst, SfadxtTime* time);
void SFTST_SetTstFlg(SfadxtTst* tst, s32 flg);
s64 UTY_GetTmr(void);
s64 UTY_GetTmrUnit(void);
void UTY_InitTmr(s32 mode);
void UTY_MemsetDword(void* dst, s32 val, u32 n);
s32 UTY_MulDiv(s32 a, s32 b, s32 c);
double log(double x);
s32 memcmp(const void* a, const void* b, u32 n);
s32 strncmp(const char* a, const char* b, u32 n);

s32 SFADXT_IsHeader(u8* buf, s32 bsize, s32* hdrsize);
s32 SFADXT_IsEndcode(u8* buf, s32 bsize, s32* endsize);
void SFADXT_SetOutPan(SfdObj* sfd, s32 ch, s32 pan);
s32 SFADXT_GetOutPan(SfdObj* sfd, s32 ch);
void SFADXT_SetOutVol(SfdObj* sfd, s32 vol);
s32 SFADXT_GetOutVol(SfdObj* sfd);
void SFADXT_SetSpeed(SfdObj* sfd, s32 speed);
void SFD_SetAdxtPara(SfadxtPara* para);
s32 SFADXT_Init(void);
s32 SFADXT_Finish(void);
void sfadxt_HeadDecCallBack(SfdObj* sfd);
s32 SFADXT_ExecServer(SfdObj* sfd);
s32 sfadxt_ExecServerSub(SfdObj* sfd);
s32 sfadxt_SupplyData(SfdObj* sfd, s32* len);
void sfadxt_GetFreeChunk(CriStream* sj, s32 nbyte, CriChunk* ck);
void sfadxt_PutDataChunk(CriStream* sj, s32 nbyte, CriChunk* ck);
void sfadxt_CopyData(SfdObj* sfd, u8* data, s32 len, s32* used);
void sfadxt_AdjustSync(SfdObj* sfd, u8* data, s32 len, s32* used);
s32 sfadxt_AdjDiscard(u8* data, s32 len, s32* endflg);
s32 sfadxt_InsertSilence(SfdObj* sfd, s32 nch, s32 nsmpl);
void sfadxt_ExcludeHdr(SfdObj* sfd, u8* data, s32 len, s32* used);
u8* sfadxt_SearchAlign(SfdObj* sfd, u8* data, s32 len);
void sfadxt_ExcludeSilence(SfdObj* sfd, u8* data, s32 len, s32* used);
s32 sfadxt_GetNchSfreq(SfdObj* sfd, s32* nch, s32* sfreq);
void sfadxt_ChkPrepFlg(SfdObj* sfd);
s32 sfadxt_IsPrepEnd(SfdObj* sfd);
void sfadxt_ChkTermFlg(SfdObj* sfd, s32 len);
s32 sfadxt_RingGetRead(SfdObj* sfd, u8** data, s32* len);
s32 sfadxt_RingAddRead(SfdObj* sfd, s32 nbyte);
s32 sfadxt_GetTermSrc(SfdObj* sfd);
s32 sfadxt_GetTermDst(SfdObj* sfd);
void sfadxt_SetTermDst(SfdObj* sfd, s32 flg);
void sfadxt_SetAdxtHd(SfdObj* sfd);
s32 sfadxt_IsEndDecinfo(ADXT adxt);
void sfadxt_SetSvrFreq(SfdObj* sfd);
s32 SFADXT_Create(SfdObj* sfd);
s32 sfadxt_InitInf(SfdObj* sfd, SfadxtWork* wk);
ADXT sfadxt_CreateEx(SfadxtPara* para);
ADXT sfadxt_RestoreAdxtHn(void);
void sfadxt_SetTimeFn(SfdObj* sfd);
s32 sfadxt_GetTime(SfdObj* sfd, s32* time, s32* tunit);
void sfadxt_GetTimeTst(SfadxtTst* tst, ADXT adxt, s32* time, s32* tunit);
s32 SFADXT_Destroy(SfdObj* sfd);
s32 sfadxt_DestroySub(ADXT adxt);
s32 sfadxt_SaveAdxtHn(ADXT adxt);
s32 SFADXT_Standby(SfdObj* sfd);
s32 SFADXT_Start(SfdObj* sfd);
s32 SFADXT_Stop(SfdObj* sfd);
s32 SFADXT_Pause(SfdObj* sfd, s32 sw);
void sfadxt_WaitStart(SfdObj* sfd, s32 sw);
void sfadxt_DoPause(SfdObj* sfd, s32 sw);
void sfadxt_WtPause(ADXT adxt, SfadxtTst* tst, s32 sw);
void sfadxt_GetTimeOneFrmAudio(SfdObj* sfd, s32* nsmpl, s32 sfreq);
s32 SFADXT_GetWrite(SfdObj* sfd, s32 arg1, s32 arg2);
s32 SFADXT_AddWrite(SfdObj* sfd, s32 arg1, s32 arg2);
s32 SFADXT_GetRead(SfdObj* sfd, void** frm);
s32 SFADXT_AddRead(SfdObj* sfd, void* frm);
s32 SFADXT_Seek(SfdObj* sfd);
SfadxtHd* sfadxt_GetHd(SfdObj* sfd);

/* Transfer module interface of the ADX audio decoder. */
const SfdTrIf SFD_tr_ad_adxt = {
	SFADXT_Init,
	SFADXT_Finish,
	SFADXT_ExecServer,
	SFADXT_Create,
	SFADXT_Destroy,
	SFADXT_Standby,
	SFADXT_Start,
	SFADXT_Stop,
	SFADXT_Pause,
	SFADXT_GetWrite,
	SFADXT_AddWrite,
	SFADXT_GetRead,
	SFADXT_AddRead,
	SFADXT_Seek,
};

/* One silent ADX block (end code of the leading silence). */
static const u8 sfadxt_silence[SFADXT_BLKSIZ] = { 0 };

/* Creation parameters of the next player (SFD_SetAdxtPara). */
static SfadxtPara sfadxt_para;
/* Last ADXT error code. */
static s32 sfadxt_errcode;
/* Last ADXT player state read for the audio time. */
s32 sfadxt_stat;

s32 SFADXT_IsHeader(u8* buf, s32 bsize, s32* hdrsize)
{
	*hdrsize = SFADXT_HDRSIZ;
	if (bsize < SFADXT_HDRSIZ) {
		return 0;
	}
	if (buf[0] != 0x80) {
		return 0;
	}
	if (buf[1] != 0) {
		return 0;
	}
	return strncmp((char*)buf + SFADXT_CRI_OFS, "(c)CRI", 6) == 0;
}

s32 SFADXT_IsEndcode(u8* buf, s32 bsize, s32* endsize)
{
	*endsize = SFADXT_BLKSIZ;
	if (bsize < SFADXT_BLKSIZ) {
		return 0;
	}
	if (buf[0] != 0x80) {
		return 0;
	}
	return buf[1] == 1;
}

void SFADXT_SetOutPan(SfdObj* sfd, s32 ch, s32 pan)
{
	ADXT_SetOutPan(SFADXT_WK(sfd)->adxt, ch, pan);
}

s32 SFADXT_GetOutPan(SfdObj* sfd, s32 ch)
{
	return ADXT_GetOutPan(SFADXT_WK(sfd)->adxt, ch);
}

void SFADXT_SetOutVol(SfdObj* sfd, s32 vol)
{
	ADXT_SetOutVol(SFADXT_WK(sfd)->adxt, vol);
}

s32 SFADXT_GetOutVol(SfdObj* sfd)
{
	return ADXT_GetOutVol(SFADXT_WK(sfd)->adxt);
}

void SFADXT_SetSpeed(SfdObj* sfd, s32 speed)
{
	f32 cent;
	s32 transps;

	/* Cents of the speed ratio (speed is in 1/1000). */
	cent    = 1731.234f * ((f32)log(speed) - 6.9077554f);
	transps = 0.01f * cent;
	ADXT_SetTranspose(SFADXT_WK(sfd)->adxt, transps, (s32)cent - transps * 100);
}

void SFD_SetAdxtPara(SfadxtPara* para)
{
	sfadxt_para.bsize    = para->bsize;
	sfadxt_para.xsize    = para->xsize;
	sfadxt_para.buf      = (s8*)(((u32)para->buf + 31) & ~31);
	sfadxt_para.maxnch   = para->maxnch;
	sfadxt_para.unk10    = para->unk10;
	sfadxt_para.worksize = para->worksize;
	sfadxt_para.work     = (void*)(((u32)para->work + 31) & ~31);
}

s32 SFADXT_Init(void)
{
	ADXT_Init();
	SFA_Init();
	UTY_MemsetDword(&sfadxt_para, 0, sizeof(sfadxt_para) / 4);
	return 0;
}

s32 SFADXT_Finish(void)
{
	SFA_Finish();
	ADXT_Finish();
	return 0;
}

void sfadxt_HeadDecCallBack(SfdObj* sfd)
{
	ADXT adxt;
	s32 nsmpl;
	s32 sfreq;

	adxt = SFADXT_WK(sfd)->adxt;
	if (sfd->tim.smplwp == sfd->tim.smplrp) {
		nsmpl = ADXT_GetNumSmpl(adxt);
		sfreq = ADXT_GetSfreq(adxt);
		if (nsmpl > 0 && sfreq > 0) {
			SFCON_WriteTotSmplQue(sfd, nsmpl, sfreq);
		}
	}
}

s32 SFADXT_ExecServer(SfdObj* sfd)
{
	return sfadxt_ExecServerSub(sfd);
}

s32 sfadxt_ExecServerSub(SfdObj* sfd)
{
	s32 ret;
	s32 len;

	if (SFSET_GetCond(sfd, SFADXT_COND_AUDIO) == 0) {
		return 0;
	}
	if (sfadxt_GetTermDst(sfd) == 1) {
		return 0;
	}
	ret = sfadxt_SupplyData(sfd, &len);
	sfadxt_ChkPrepFlg(sfd);
	sfadxt_ChkTermFlg(sfd, len);
	sfadxt_SetAdxtHd(sfd);
	sfadxt_SetSvrFreq(sfd);
	sfadxt_HeadDecCallBack(sfd);
	return ret;
}

s32 sfadxt_SupplyData(SfdObj* sfd, s32* len)
{
	SfadxtWork* wk;
	u8* data;
	s32 n;
	s32 used;
	s32 ret;

	*len = 0;
	wk   = SFADXT_WK(sfd);
	ret  = sfadxt_RingGetRead(sfd, &data, &n);
	if (ret != 0) {
		return ret;
	}
	*len = n;
	wk->datafn(sfd, data, n, &used);
	ret = sfadxt_RingAddRead(sfd, used);
	if (ret != 0) {
		return ret;
	}
	return ret;
}

void sfadxt_GetFreeChunk(CriStream* sj, s32 nbyte, CriChunk* ck)
{
	sj->vtbl->read(sj, 0, nbyte, ck);
}

void sfadxt_PutDataChunk(CriStream* sj, s32 nbyte, CriChunk* ck)
{
	CriChunk rest;

	if (nbyte == 0) {
		sj->vtbl->unget(sj, 0, ck);
		return;
	}
	fn_80221824(ck, nbyte, ck, &rest);
	sj->vtbl->put(sj, 1, ck);
	sj->vtbl->unget(sj, 0, &rest);
}

void sfadxt_CopyData(SfdObj* sfd, u8* data, s32 len, s32* used)
{
	CriChunk ck;
	s32 n;
	s32 ncopy;
	void* dst;
	SfadxtWork* wk;
	CriStream* sj;

	wk = SFADXT_WK(sfd);
	sj = wk->sj;
	sfadxt_GetFreeChunk(sj, wk->para.bsize, &ck);
	dst = ck.addr;
	n   = ck.size;
	if (len < n) {
		n = len;
	}
	ncopy = SFADXT_COPY_MAX;
	if (n < SFADXT_COPY_MAX) {
		ncopy = n;
	}
	MEM_Copy(dst, data, ncopy);
	sfadxt_PutDataChunk(sj, ncopy, &ck);
	wk->copytot += ncopy;
	*used = ncopy;
}

void sfadxt_AdjustSync(SfdObj* sfd, u8* data, s32 len, s32* used)
{
	SfadxtWork* wk;
	SfadxtTim* tim;
	s32 nch;
	s32 sfreq;
	s32 asmpl;
	s32 vsmpl;
	s32 esize;
	s32 vflg;
	s32 diff;
	s32 rest;
	s32 max;
	s32 n;
	s32 nins;
	s32 endflg;

	tim   = &sfd->tim;
	*used = 0;
	wk    = SFADXT_WK(sfd);
	if (sfadxt_GetNchSfreq(sfd, &nch, &sfreq) != 0) {
		wk->datafn = sfadxt_CopyData;
		return;
	}
	asmpl = SFTIM_GetAudioStartSample(tim, sfreq);
	if (asmpl < 0) {
		return;
	}
	if (SFSET_GetCond(sfd, SFADXT_COND_SYNC) == 0) {
		SFTIM_SetStartTime(tim, asmpl, sfreq);
		wk->datafn = sfadxt_CopyData;
		return;
	}
	vsmpl = SFTIM_GetVideoStartSample(tim, sfreq, &vflg);
	if (vsmpl < 0) {
		return;
	}
	SFTIM_SetStartTime(tim, vsmpl, sfreq);
	n    = 0;
	diff = vsmpl - asmpl - wk->exclsmpl;
	if (diff >= 0) {
		endflg = 0;
		rest   = diff / 32 * nch * SFADXT_BLKSIZ;
		if (rest > 0) {
			max = rest;
			if (nch * (len / (nch * SFADXT_BLKSIZ)) * SFADXT_BLKSIZ < rest) {
				max = nch * (len / (nch * SFADXT_BLKSIZ)) * SFADXT_BLKSIZ;
			}
			n = sfadxt_AdjDiscard(data, max, &endflg);
			rest -= max;
			wk->exclsmpl += (n / (nch * SFADXT_BLKSIZ)) << 5;
		}
		if (rest <= 0 && vflg != 0) {
			wk->datafn = sfadxt_CopyData;
			endflg     = ADXT_IsEndcode(data, len, &esize);
		}
		if (endflg != 0) {
			SFSET_SetCond(sfd, SFADXT_COND_AUDIO, 0);
		}
	} else if (vflg != 0) {
		rest = -diff / 32 << 5;
		if (rest > 0) {
			nins = sfadxt_InsertSilence(sfd, nch, rest);
			rest -= nins;
			wk->exclsmpl -= nins;
		}
		if (rest <= 0) {
			wk->datafn = sfadxt_CopyData;
		}
	}
	*used = n;
}

s32 sfadxt_AdjDiscard(u8* data, s32 len, s32* endflg)
{
	s32 n;
	s32 esize;

	n       = 0;
	*endflg = 0;
	while (n < len) {
		if (ADXT_IsEndcode(data, SFADXT_BLKSIZ, &esize) != 0) {
			*endflg = 1;
			break;
		}
		data += SFADXT_BLKSIZ;
		n += SFADXT_BLKSIZ;
	}
	return n;
}

s32 sfadxt_InsertSilence(SfdObj* sfd, s32 nch, s32 nsmpl)
{
	return ADXT_InsertSilence(SFADXT_WK(sfd)->adxt, nch, nsmpl);
}

void sfadxt_ExcludeHdr(SfdObj* sfd, u8* data, s32 len, s32* used)
{
	SfadxtWork* wk;
	s32 hdrsize;
	s32 n;

	*used = 0;
	wk    = SFADXT_WK(sfd);
	if (len < SFADXT_HDRSIZ) {
		return;
	}
	if (ADXT_IsHeader(data, len, &hdrsize) != 0) {
		n = hdrsize;
	} else if (SFHDS_GetMuxVerNum(sfd) >= SFADXT_MUXVER_NOSIL) {
		n = 0;
	} else {
		n = sfadxt_SearchAlign(sfd, data, len) - data;
	}
	wk->datafn = sfadxt_AdjustSync;
	*used      = n;
}

u8* sfadxt_SearchAlign(SfdObj* sfd, u8* data, s32 len)
{
	u8* top;
	u8* ptr;
	u8* end;
	u8* best;
	u8* last;
	s32 found;
	s32 esize;

	found = 0;
	end   = data + len;
	last  = NULL;
	best  = NULL;
	for (top = data; top < data + 0x24; top += 2) {
		found = 0;
		for (ptr = top; ptr < end; ptr += SFADXT_BLKSIZ) {
			if ((s8)*ptr < 0) {
				found = 1;
				if (ADXT_IsEndcode(ptr, SFADXT_BLKSIZ, &esize) != 0 && last < ptr) {
					last = ptr;
					best = top;
				}
				break;
			}
		}
		if (found == 0) {
			break;
		}
	}
	if (found != 0) {
		if (best == NULL) {
			SFLIB_SetErr(sfd, SFADXT_ERR_ALIGN);
			return data;
		}
		top = best;
	}
	return top;
}

void sfadxt_ExcludeSilence(SfdObj* sfd, u8* data, s32 len, s32* used)
{
	SfadxtWork* wk;
	s32 n;
	u8* ptr;
	s32 nch;
	s32 sfreq;

	*used = 0;
	wk    = SFADXT_WK(sfd);
	if (SFHDS_GetMuxVerNum(sfd) >= SFADXT_MUXVER_NOSIL) {
		wk->datafn = sfadxt_ExcludeHdr;
		return;
	}
	ptr = data;
	for (n = 0; n < len - SFADXT_BLKSIZ; n += SFADXT_BLKSIZ) {
		if (memcmp(ptr, sfadxt_silence, SFADXT_BLKSIZ) != 0) {
			wk->datafn = sfadxt_ExcludeHdr;
			break;
		}
		ptr += SFADXT_BLKSIZ;
	}
	*used = n;
	if (sfadxt_GetNchSfreq(sfd, &nch, &sfreq) == 0) {
		wk->exclsmpl += (n / (nch * SFADXT_BLKSIZ)) << 5;
	}
}

s32 sfadxt_GetNchSfreq(SfdObj* sfd, s32* nch, s32* sfreq)
{
	SfadxtHd* hd;

	hd = sfadxt_GetHd(sfd);
	if (hd == NULL) {
		return -1;
	}
	*nch   = hd->nch;
	*sfreq = hd->sfreq;
	return 0;
}

void sfadxt_ChkPrepFlg(SfdObj* sfd)
{
	s32 ibuf;
	s32 obuf;

	obuf = sfd->trn[SFADXT_TRNO_ADEC].obuf;
	ibuf = sfd->trn[SFADXT_TRNO_ADEC].ibuf;
	if (SFBUF_GetPrepFlg(sfd, obuf) != 1 && SFBUF_GetPrepFlg(sfd, ibuf) == 1
	    && sfadxt_IsPrepEnd(sfd) != 0) {
		SFBUF_SetPrepFlg(sfd, obuf, 1);
	}
}

s32 sfadxt_IsPrepEnd(SfdObj* sfd)
{
	return ADXT_GetStat(SFADXT_WK(sfd)->adxt) == SFADXT_ADXT_PREP;
}

void sfadxt_ChkTermFlg(SfdObj* sfd, s32 len)
{
	SfadxtWork* wk;
	ADXT adxt;
	s32 stat;
	s32 err;
	SfadxtTst* tst;

	tst  = &sfd->tst;
	wk   = SFADXT_WK(sfd);
	adxt = wk->adxt;
	stat = ADXT_GetStat(adxt);
	err  = ADXT_GetErrCode(adxt);
	if (err != 0) {
		sfadxt_errcode = err;
	}
	if (SFSET_GetCond(sfd, SFADXT_COND_ERRCHK) == 0) {
		err = 0;
	}
	switch (err) {
		case 0:
			break;
		case -1:
			SFLIB_SetErr(sfd, SFADXT_ERR_DEC1);
			break;
		case -2:
			SFLIB_SetErr(sfd, SFADXT_ERR_DEC2);
			break;
		default:
			SFLIB_SetErr(sfd, SFADXT_ERR_DEC);
			break;
	}
	if (stat == SFADXT_ADXT_PLAYING || stat == SFADXT_ADXT_PLAYEND) {
		SFTST_SetAdjFlg(tst, 0);
	}
	if (stat == SFADXT_ADXT_PLAYEND || err != 0) {
		sfadxt_SetTermDst(sfd, 1);
	}
	if (sfadxt_GetTermSrc(sfd) == 1 && len == 0 && wk->copytot == 0) {
		sfadxt_SetTermDst(sfd, 1);
	}
}

s32 sfadxt_RingGetRead(SfdObj* sfd, u8** data, s32* len)
{
	SfadxtRingInf rinf;
	s32 ret;

	ret   = SFBUF_RingGetRead(sfd, sfd->trn[SFADXT_TRNO_ADEC].ibuf, &rinf);
	*data = (u8*)rinf.ck[0].addr;
	*len  = rinf.ck[0].size;
	return ret;
}

s32 sfadxt_RingAddRead(SfdObj* sfd, s32 nbyte)
{
	s32 ret;
	s32 err;

	err = SFBUF_RingAddRead(sfd, sfd->trn[SFADXT_TRNO_ADEC].ibuf, nbyte);
	ret = 0;
	if (err != 0) {
		ret = err;
	}
	return ret;
}

s32 sfadxt_GetTermSrc(SfdObj* sfd)
{
	return SFBUF_GetTermFlg(sfd, sfd->trn[SFADXT_TRNO_ADEC].ibuf);
}

s32 sfadxt_GetTermDst(SfdObj* sfd)
{
	return SFBUF_GetTermFlg(sfd, sfd->trn[SFADXT_TRNO_ADEC].obuf);
}

void sfadxt_SetTermDst(SfdObj* sfd, s32 flg)
{
	SFBUF_SetTermFlg(sfd, sfd->trn[SFADXT_TRNO_ADEC].obuf, flg);
}

void sfadxt_SetAdxtHd(SfdObj* sfd)
{
	SfadxtHd* hd;
	ADXT adxt;

	hd = sfadxt_GetHd(sfd);
	if (hd != NULL && hd->valid == 0) {
		adxt = SFADXT_WK(sfd)->adxt;
		if (sfadxt_IsEndDecinfo(adxt) != 0) {
			hd->sfreq    = ADXT_GetSfreq(adxt);
			hd->nsmpl    = ADXT_GetNumSmpl(adxt);
			hd->nch      = ADXT_GetNumChan(adxt);
			hd->byterate = hd->sfreq * hd->nch * 9 / 16;
			hd->unk8     = 1;
			hd->valid    = 1;
		}
	}
}

s32 sfadxt_IsEndDecinfo(ADXT adxt)
{
	s32 stat;

	stat = ADXT_GetStat(adxt);
	if (stat == SFADXT_ADXT_STOP || stat == SFADXT_ADXT_DECINFO) {
		return 0;
	}
	return 1;
}

void sfadxt_SetSvrFreq(SfdObj* sfd)
{
	SfadxtWork* wk;
	ADXT adxt;
	s32 freq;

	wk   = SFADXT_WK(sfd);
	adxt = wk->adxt;
	freq = SFSET_GetCond(sfd, SFADXT_COND_SVRFREQ);
	if (wk->svrfreq != freq) {
		wk->svrfreq = freq;
		ADXT_SetSvrFreq(adxt, freq);
	}
}

s32 SFADXT_Create(SfdObj* sfd)
{
	SfadxtWork* wk;
	SfadxtAoIf* aoif;
	ADXT adxt;
	CriStream* sj;
	s32 ret;

	if (SFSET_GetCond(sfd, SFADXT_COND_AUDIO) == 0) {
		return 0;
	}
	wk                            = &sfd->adxtwk;
	sfd->trn[SFADXT_TRNO_ADEC].wk = wk;
	ret                           = sfadxt_InitInf(sfd, wk);
	if (ret != 0) {
		return ret;
	}
	adxt = sfadxt_CreateEx(&wk->para);
	if (adxt == NULL) {
		return SFLIB_SetErr(sfd, SFADXT_ERR_CREATE);
	}
	sj = fn_80221300(wk->para.buf, wk->para.bsize, wk->para.xsize);
	if (sj == NULL) {
		return SFLIB_SetErr(sfd, SFADXT_ERR_SJ);
	}
	wk->adxt                      = adxt;
	wk->sj                        = sj;
	aoif                          = &sfd->aoif;
	sfd->trn[SFADXT_TRNO_AOUT].wk = aoif;
	aoif->unk0                    = adxt->unkC;
	aoif->setoutpan               = SFADXT_SetOutPan;
	aoif->getoutpan               = SFADXT_GetOutPan;
	aoif->setoutvol               = SFADXT_SetOutVol;
	aoif->getoutvol               = SFADXT_GetOutVol;
	aoif->setspeed                = SFADXT_SetSpeed;
	ADXT_StartSj(adxt, sj);
	sfadxt_WaitStart(sfd, 1);
	sfadxt_SetTimeFn(sfd);
	return 0;
}

s32 sfadxt_InitInf(SfdObj* sfd, SfadxtWork* wk)
{
	SfadxtTst* tst;
	SfadxtTime tol;
	SfadxtTime excess;
	SfadxtTime adjstart;
	SfadxtTime adjpoff;

	if (sfadxt_para.buf == NULL || sfadxt_para.work == NULL) {
		return SFLIB_SetErr(sfd, SFADXT_ERR_PARA);
	}
	tst           = &sfd->tst;
	wk->para      = sfadxt_para;
	wk->adxt      = NULL;
	wk->sj        = NULL;
	wk->time      = -1;
	wk->tunit     = 1;
	wk->stdby     = 0;
	wk->discard   = 0;
	wk->hdrins    = 0;
	wk->exclsmpl  = 0;
	wk->datafn    = sfadxt_CopyData;
	wk->unk40     = 0;
	wk->svrfreq   = -1;
	wk->copytot   = 0;
	tol.time      = SFSET_GetCond(sfd, SFADXT_COND_TOLERANCE);
	tol.unit      = 1000000;
	excess.time   = SFSET_GetCond(sfd, SFADXT_COND_EXCESSERR);
	excess.unit   = 1000000;
	adjstart.time = SFSET_GetCond(sfd, SFADXT_COND_ADJSTART);
	adjstart.unit = 1000000;
	adjpoff.time  = SFSET_GetCond(sfd, SFADXT_COND_ADJPOFF);
	adjpoff.unit  = 1000000;
	SFTST_Create(tst);
	SFTST_SetTstFlg(tst, SFSET_GetCond(sfd, SFADXT_COND_TSTFLG));
	SFTST_SetTolerance(tst, &tol);
	SFTST_SetExcessErr(tst, &excess);
	SFTST_SetAdjStart(tst, &adjstart);
	SFTST_SetAdjPoff(tst, &adjpoff);
	SFTST_SetMovaveRange(tst, SFSET_GetCond(sfd, SFADXT_COND_MOVAVE));
	UTY_InitTmr(SFSET_GetCond(sfd, SFADXT_COND_TMRMODE));
	return 0;
}

ADXT sfadxt_CreateEx(SfadxtPara* para)
{
	ADXT adxt;

	if (SFPLY_GetResetFlg() != 1) {
		adxt = ADXT_Create(para->maxnch, para->work, para->worksize);
	} else {
		adxt = sfadxt_RestoreAdxtHn();
	}
	if (adxt == NULL) {
		return NULL;
	}
	ADXT_SetAutoRcvr(adxt, 0);
	ADXGC_SetAdjsfreqFlg(adxt, 1);
	return adxt;
}

ADXT sfadxt_RestoreAdxtHn(void)
{
	return SFLIB_libwork.adxt;
}

void sfadxt_SetTimeFn(SfdObj* sfd)
{
	SFTIM_SetTimeFn(sfd, sfadxt_GetTime, SFADXT_TIMESRC_AUDIO);
	SFSET_SetCond(sfd, SFADXT_COND_TIMESRC, SFADXT_TIMESRC_AUDIO);
}

s32 sfadxt_GetTime(SfdObj* sfd, s32* time, s32* tunit)
{
	SfadxtWork* wk;
	ADXT adxt;
	SfadxtTst* tst;
	s32 t;
	s32 u;

	tst  = &sfd->tst;
	wk   = SFADXT_WK(sfd);
	adxt = wk->adxt;
	if (SFTIM_ChkRegularTime(sfd, time, tunit) == 0) {
		return 0;
	}
	if (sfd->stat == SFADXT_STAT_PLAYING) {
		sfadxt_GetTimeTst(tst, adxt, &t, &u);
		if (wk->time < t) {
			wk->time  = t;
			wk->tunit = u;
		}
	}
	*time  = wk->time;
	*tunit = wk->tunit;
	return 0;
}

void sfadxt_GetTimeTst(SfadxtTst* tst, ADXT adxt, s32* time, s32* tunit)
{
	s32 ncount;
	s32 tscale;
	SfadxtTime mtime;
	SfadxtTime htime;
	SfadxtTime otime;

	sfadxt_stat = ADXT_GetStat(adxt);
	ADXT_GetTime(adxt, &ncount, &tscale);
	mtime.time = ncount;
	mtime.unit = tscale;
	htime.time = UTY_GetTmr();
	htime.unit = UTY_GetTmrUnit();
	SFTST_Calc(tst, &mtime, &htime, &otime);
	*time  = otime.time;
	*tunit = otime.unit;
}

s32 SFADXT_Destroy(SfdObj* sfd)
{
	SfadxtWork* wk;
	s32 ret;
	ADXT adxt;
	CriStream* sj;

	wk   = SFADXT_WK(sfd);
	adxt = wk->adxt;
	sj   = wk->sj;
	if (adxt == NULL) {
		return 0;
	}
	sfadxt_para = wk->para;
	if (SFPLY_GetResetFlg() != 1) {
		ret = sfadxt_DestroySub(adxt);
	} else {
		SFADXT_Stop(sfd);
		ret = sfadxt_SaveAdxtHn(adxt);
	}
	sj->vtbl->destroy(sj);
	return ret;
}

s32 sfadxt_DestroySub(ADXT adxt)
{
	ADXT_Destroy(adxt);
	return 0;
}

s32 sfadxt_SaveAdxtHn(ADXT adxt)
{
	SFLIB_libwork.adxt = adxt;
	return 0;
}

s32 SFADXT_Standby(SfdObj* sfd)
{
	return 0;
}

s32 SFADXT_Start(SfdObj* sfd)
{
	sfadxt_WaitStart(sfd, 0);
	return 0;
}

s32 SFADXT_Stop(SfdObj* sfd)
{
	ADXT_Stop(SFADXT_WK(sfd)->adxt);
	return 0;
}

s32 SFADXT_Pause(SfdObj* sfd, s32 sw)
{
	SfadxtWork* wk;
	ADXT adxt;
	s32 sfreq;
	s32 nsmpl;
	s32 ndisc;
	SfadxtTime frm;

	wk   = SFADXT_WK(sfd);
	adxt = wk->adxt;
	switch (sw) {
		case 0:
			wk->discard = 0;
			sfadxt_DoPause(sfd, 0);
			break;
		case 1:
			sfadxt_WtPause(adxt, &sfd->tst, 1);
			break;
		case 2:
			if (sfadxt_IsEndDecinfo(adxt) != 0) {
				sfreq = ADXT_GetSfreq(adxt);
				sfadxt_GetTimeOneFrmAudio(sfd, &nsmpl, sfreq);
				ndisc       = nsmpl + wk->discard;
				wk->discard = ndisc - ADXT_DiscardSmpl(adxt, ndisc);
				frm.time    = nsmpl;
				frm.unit    = sfreq;
				SFTST_GoNextFrame(&sfd->tst, &frm);
			}
			break;
	}
	return 0;
}

void sfadxt_WaitStart(SfdObj* sfd, s32 sw)
{
	SfadxtTst* tst;
	SfadxtWork* wk;
	ADXT adxt;

	tst       = &sfd->tst;
	wk        = SFADXT_WK(sfd);
	adxt      = wk->adxt;
	wk->stdby = sw;
	if (sw != 0 || sfd->pause != 1) {
		sfadxt_WtPause(adxt, tst, sw);
	}
}

void sfadxt_DoPause(SfdObj* sfd, s32 sw)
{
	SfadxtTst* tst;
	SfadxtWork* wk;
	ADXT adxt;

	tst  = &sfd->tst;
	wk   = SFADXT_WK(sfd);
	adxt = wk->adxt;
	if (sw != 0 || wk->stdby != 1) {
		sfadxt_WtPause(adxt, tst, sw);
	}
}

void sfadxt_WtPause(ADXT adxt, SfadxtTst* tst, s32 sw)
{
	ADXT_Pause(adxt, sw);
	SFTST_Pause(tst, sw);
}

void sfadxt_GetTimeOneFrmAudio(SfdObj* sfd, s32* nsmpl, s32 sfreq)
{
	s32 time;
	s32 tunit;

	SFTIM_GetTimeOneFrmVideo(sfd, &time, &tunit);
	*nsmpl = UTY_MulDiv(sfreq, time, tunit);
}

s32 SFADXT_GetWrite(SfdObj* sfd, s32 arg1, s32 arg2)
{
	return SFLIB_SetErr(sfd, SFADXT_ERR_NOTSUP);
}

s32 SFADXT_AddWrite(SfdObj* sfd, s32 arg1, s32 arg2)
{
	return SFLIB_SetErr(sfd, SFADXT_ERR_NOTSUP);
}

s32 SFADXT_GetRead(SfdObj* sfd, void** frm)
{
	return SFLIB_SetErr(sfd, SFADXT_ERR_NOTSUP);
}

s32 SFADXT_AddRead(SfdObj* sfd, void* frm)
{
	return SFLIB_SetErr(sfd, SFADXT_ERR_NOTSUP);
}

s32 SFADXT_Seek(SfdObj* sfd)
{
	SfadxtHd* hd;
	SfadxtWork* wk;
	ADXT adxt;

	hd = sfadxt_GetHd(sfd);
	wk = SFADXT_WK(sfd);
	if (hd == NULL) {
		return 0;
	}
	adxt = wk->adxt;
	if (wk->hdrins != 0) {
		return 0;
	}
	if (hd->valid == 0) {
		return 0;
	}
	ADXT_InsertHdrSfa(adxt, hd->nch, hd->sfreq, hd->nsmpl);
	ADXT_SetTimeOfst(adxt, 0);
	wk->hdrins = 1;
	wk->datafn = sfadxt_ExcludeSilence;
	return 0;
}

SfadxtHd* sfadxt_GetHd(SfdObj* sfd)
{
	SfadxtSeeInf* seeinf;
	SfadxtWork* wk;

	wk     = SFADXT_WK(sfd);
	seeinf = sfd->seeinf;
	if (seeinf == NULL) {
		return NULL;
	}
	if (wk->unk40 > 0) {
		return NULL;
	}
	return &seeinf->adxhd;
}
