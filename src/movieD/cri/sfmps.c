/*
 * CRI Sofdec MPEG system stream demultiplexer (SFMPS) for movieD.
 *
 * SFMPS is the demultiplexer transfer module of a Sofdec handle: it reads
 * the MPEG system stream from the input ring buffer, decodes the pack,
 * system and packet headers with the MPS library and copies each packet
 * payload to the video or audio ring buffer, to the user output stream
 * joints or to an element output stream joint. It also detects the end
 * codes and the prepared state of its outputs and records the system
 * header for seeking. The SFMPS_*, sfmps_* and SFD_SetElementOutSj
 * function names and the SFD_tr_sd_mps, sfmps_CopyPketFn and sfmps_libwork
 * object names are CORROBORATED by the PS2 build symbols and relocations.
 * The layouts are partial views; field names are inferred from use.
 */
#include "types.h"
#include "cri/sj.h"

/* Transfer module number of the demultiplexer (see sftrn.c). */
#define SFMPS_TRNO_SYSDEC 1

/* Conditions (see sfset.c). */
#define SFMPS_COND_VIDEO    5
#define SFMPS_COND_AUDIO    6
#define SFMPS_COND_VCH      29
#define SFMPS_COND_ACH      30
#define SFMPS_COND_CHSWITCH 55
#define SFMPS_COND_AUTOVCH  59

/* Transfer modules whose prepared flag is checked (see sftrn.c). */
#define SFMPS_TRNO_ADEC 6
#define SFMPS_TRNO_VDEC 7

/* Handle state: preparing (see sfply.c). */
#define SFMPS_STAT_PREP 2

/* Kinds of MPS delimiters and headers. */
#define SFMPS_DLM_PACK 0x10000
#define SFMPS_DLM_SYS  0x20000
#define SFMPS_DLM_PKET 0x40000
#define SFMPS_DLM_END  0x80000
#define SFMPS_DLM_ANY  (SFMPS_DLM_PACK | SFMPS_DLM_PKET | SFMPS_DLM_END)

/* Size of a delimiter. */
#define SFMPS_DLM_SIZ 4
/* Size of the private stream 2 header given to the user output. */
#define SFMPS_PRV2HD_SIZ 18
/* Size of a saved system header. */
#define SFMPS_SYSRAW_SIZ 0xB0
/* Stream ids of the element output stream joints. */
#define SFMPS_ELEM_MIN 0xBC
#define SFMPS_ELEM_MAX 0xFF
/* No buffer. */
#define SFMPS_BUF_NONE 8

/* SFLIB_SetErr codes. */
#define SFMPS_ERR_HN      0xFF000171
#define SFMPS_ERR_INIT    0xFF000D01
#define SFMPS_ERR_DECHD   0xFF000D03
#define SFMPS_ERR_DLM     0xFF000D05
#define SFMPS_ERR_PKETHD  0xFF000D06
#define SFMPS_ERR_CREATE  0xFF000D08
#define SFMPS_ERR_ERRFN   0xFF000D09
#define SFMPS_ERR_DESTROY 0xFF000D0A
#define SFMPS_ERR_NOTSUP  0xFF000D0B
#define SFMPS_ERR_FATAL   0xFF000D0C
#define SFMPS_ERR_REPROC  0xFF000D0D
#define SFMPS_ERR_PKETLEN 0xFF000D0E

/* Number of MPS handles and size of the MPS library work area. */
#define SFMPS_MPS_NUM   32
#define SFMPS_MPSWK_SIZ 0x1814
/* Size of one MPS handle, checked against its limit at initialization. */
#define SFMPS_MPS_HNSIZ 0x168
#define SFMPS_MPS_HNMAX 0x200

typedef struct SfdObj SfdObj;
typedef void* MPS;

/* MPS pack header (partial). */
typedef struct SfmpsPackHd {
	s32 unk0;    /* 0x00 */
	s32 unk4;    /* 0x04 */
	s32 muxrate; /* 0x08 */
} SfmpsPackHd;

/* MPS system header (partial). */
typedef struct SfmpsSysHd {
	s32 unk0;  /* 0x00 */
	s32 unk4;  /* 0x04 */
	s32 nastm; /* 0x08 (audio streams) */
	s32 nvstm; /* 0x0C (video streams) */
	s32 unk10; /* 0x10 */
	u8 unk14[0xC];
} SfmpsSysHd;

/* MPS packet header (partial). */
typedef struct SfmpsPketHd {
	s32 stmid; /* 0x00 */
	s32 type;  /* 0x04 (index into sfmps_CopyPketFn) */
	s32 ch;    /* 0x08 */
	s32 unkC;  /* 0x0C */
	s32 unk10; /* 0x10 */
	s32 pts;   /* 0x14 */
	s32 unk18; /* 0x18 */
	s32 len;   /* 0x1C (payload) */
} SfmpsPketHd;

/* Called when an element output stream joint received a packet. */
typedef void (*SfmpsElemFn)(void* obj, s32 stmid);
/* Called when a user output stream joint received a packet. */
typedef void (*SfmpsUoFn)(SfdObj* sfd, s32 ch);
typedef void (*SfmpsUoObjFn)(void* obj, s32 ch);
/* Copies the payload of a packet of one type. */
typedef s32 (*SfmpsCopyFn)(SfdObj* sfd, s32 ch, u8* data, s32 len, s32 pts);

/* Work area of the module (0x14C bytes). */
typedef struct SfmpsWork {
	MPS mps;                                                /* 0x000 */
	s32 nvstm;                                              /* 0x004 */
	s32 nastm;                                              /* 0x008 */
	s32 apts0;                                              /* 0x00C (first audio PTS) */
	s32 aptsmin;                                            /* 0x010 */
	s32 concatcnt;                                          /* 0x014 */
	s32 lastvch;                                            /* 0x018 */
	s32 lastach;                                            /* 0x01C */
	s32 firstvch;                                           /* 0x020 */
	s32 firstach;                                           /* 0x024 */
	s32 vch;                                                /* 0x028 */
	s32 ach;                                                /* 0x02C */
	s32 endcode;                                            /* 0x030 */
	CriStream* elemsj[SFMPS_ELEM_MAX - SFMPS_ELEM_MIN + 1]; /* 0x034 */
	SfmpsElemFn elemfn;                                     /* 0x144 */
	void* elemobj;                                          /* 0x148 */
} SfmpsWork;

/* Saved system headers of the stream. */
typedef struct SfmpsHdRaw {
	u8 sys[SFMPS_SYSRAW_SIZ];  /* 0x000 (with video streams) */
	u8 sys2[SFMPS_SYSRAW_SIZ]; /* 0x0B0 (with audio streams only) */
	s32 len;                   /* 0x160 */
	s32 len2;                  /* 0x164 */
} SfmpsHdRaw;

/* MPS header information of the stream (see sfsee.c). */
typedef struct SfmpsHd {
	s32 valid;      /* 0x000 */
	s32 byterate;   /* 0x004 */
	s32 unk8;       /* 0x008 */
	s32 nvstm;      /* 0x00C */
	s32 nastm;      /* 0x010 */
	s32 unk14;      /* 0x014 */
	s32 apts0;      /* 0x018 */
	s32 firstvch;   /* 0x01C */
	s32 firstach;   /* 0x020 */
	SfmpsHdRaw raw; /* 0x024 */
} SfmpsHd;

/* Seek information (partial, see sfsee.c). */
typedef struct SfmpsSeeInf {
	u8 unk0[0x8A0];
	SfmpsHd mpshd; /* 0x8A0 */
} SfmpsSeeInf;

/* Stream joint information of a ring buffer (see sfbuf.c). */
typedef struct SfmpsSjInf {
	s32 unk0;      /* 0x00 */
	CriStream* sj; /* 0x04 */
	s8* buf;       /* 0x08 */
	s32 bsize;     /* 0x0C */
	s32 xsize;     /* 0x10 */
	s32 unk14;     /* 0x14 */
} SfmpsSjInf;

/* One buffer of a handle (see sfbuf.c), 0x74 bytes. */
typedef struct SfmpsBuf {
	s32 type;         /* 0x00 */
	s32 setflg;       /* 0x04 */
	s32 prepflg;      /* 0x08 */
	s32 termflg;      /* 0x0C */
	SfmpsSjInf sjinf; /* 0x10 */
	u8 unk28[0x4C];
} SfmpsBuf;

/* Data of a ring buffer (see sfbuf.c). */
typedef struct SfmpsRingInf {
	CriChunk ck[2];
	s32 unk10;
	s32 unk14;
	s32 unk18;
} SfmpsRingInf;

/* User output channel (see sfbuf.c). */
typedef struct SfmpsUoch {
	CriStream* sj;      /* 0x00 */
	SfmpsUoFn fn;       /* 0x04 */
	SfmpsUoObjFn objfn; /* 0x08 */
	void* obj;          /* 0x0C */
} SfmpsUoch;

/* PTS queue entry (see sfpts.c). */
typedef struct SfmpsPtsEnt {
	s32 pts;
	s8* adr;
	s32 len;
} SfmpsPtsEnt;

/* Transfer module state (partial, see sfply.c), 0x44 bytes. */
typedef struct SfmpsTrn {
	u8 unk0[0x8];
	void* wk; /* 0x08 */
	u8 unkC[0x4];
	s32 ibuf;   /* 0x10 (input buffer) */
	s32 vbuf;   /* 0x14 (video output buffer) */
	s32 abuf;   /* 0x18 (audio output buffer) */
	s32 uobuf;  /* 0x1C (user output buffer) */
	s32 endpos; /* 0x20 (read total at the end code) */
	u8 unk24[0x20];
} SfmpsTrn;

/* Sofdec handle (partial). */
struct SfdObj {
	u8 unk0[0x8];
	s32 prepsiz; /* 0x0008 */
	u8 unkC[0x28 - 0xC];
	s32 pketmin; /* 0x0028 (zero bytes skipped at once) */
	u8 unk2C[0x48 - 0x2C];
	s32 stat; /* 0x0048 */
	u8 unk4C[0x924 - 0x4C];
	s32 muxrate; /* 0x0924 */
	s32 unk928;  /* 0x0928 */
	u8 unk92C[0x4];
	s32 nastm; /* 0x0930 */
	s32 nvstm; /* 0x0934 */
	u8 unk938[0x9F8 - 0x938];
	s32 prepmax; /* 0x09F8 */
	u8 unk9FC[0xDD4 - 0x9FC];
	s32 unkDD4; /* 0x0DD4 */
	s32 ptsofs; /* 0x0DD8 */
	u8 unkDDC[0x1140 - 0xDDC];
	SfmpsBuf buf[8]; /* 0x1140 */
	u8 unk14E0[0x1AA0 - 0x14E0];
	SfmpsTrn trn[9]; /* 0x1AA0 */
	SfmpsWork mpswk; /* 0x1D04 */
	u8 unk1E50[0x2908 - 0x1E50];
	SfmpsSeeInf* seeinf; /* 0x2908 */
};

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

/* Library work of the module. */
typedef struct SfmpsLibWork {
	s32 nlost;                 /* 0x0000 (stream joint copies cut short) */
	u8 mpswk[SFMPS_MPSWK_SIZ]; /* 0x0004 */
} SfmpsLibWork;

#define SFMPS_WK(sfd) ((SfmpsWork*)(sfd)->trn[SFMPS_TRNO_SYSDEC].wk)
/* Buffer of a handle, addressed by byte offset as the retail code does. */
#define SFMPS_GET_BUF(sfd, idx) ((SfmpsBuf*)((s8*)(sfd)->buf + (idx) * sizeof(SfmpsBuf)))

s32 MEM_Copy(void* dst, const void* src, s32 n);
s32 MPS_CheckDelim(u8* data);
MPS MPS_Create(void);
s32 MPS_DecHd(MPS mps, u8* data, s32 len, s32* hdsiz, s32* kind);
s32 MPS_Destroy(MPS mps);
void MPS_Finish(void);
void MPS_GetLastSysHd(MPS mps, SfmpsSysHd* sys);
void MPS_GetPackHd(MPS mps, SfmpsPackHd* pack);
s32 MPS_GetPketHd(MPS mps, SfmpsPketHd* pket);
void MPS_GetSysHd(MPS mps, SfmpsSysHd* sys, s32 no);
s32 MPS_Init(s32 nhn, void* work);
s32 MPS_SetErrFn(MPS mps, void (*fn)(void* obj, s32 code), void* obj);
s32 SFBUF_GetPrepFlg(SfdObj* sfd, s32 bufno);
s32 SFBUF_GetRTot(SfdObj* sfd, s32 bufno);
s32 SFBUF_GetTermFlg(SfdObj* sfd, s32 bufno);
void SFBUF_GetUoch(SfdObj* sfd, s32 bufno, s32 ch, SfmpsUoch* uoch);
s32 SFBUF_GetWTot(SfdObj* sfd, s32 bufno);
s32 SFBUF_RingAddRead(SfdObj* sfd, s32 bufno, s32 nbyte);
s32 SFBUF_RingAddWrite(SfdObj* sfd, s32 bufno, s32 nbyte, s32 arg);
s32 SFBUF_RingGetRead(SfdObj* sfd, s32 bufno, SfmpsRingInf* rinf);
s32 SFBUF_RingGetWrite(SfdObj* sfd, s32 bufno, SfmpsRingInf* rinf);
void SFBUF_SetPrepFlg(SfdObj* sfd, s32 bufno, s32 flg);
void SFBUF_SetTermFlg(SfdObj* sfd, s32 bufno, s32 flg);
s32 SFCON_IsEndcodeSkip(SfdObj* sfd);
s32 SFCON_IsSystemEndcodeSkip(SfdObj* sfd);
void SFHDS_ReprocessHdr(SfdObj* sfd);
s32 SFHDS_SetHdr(SfdObj* sfd, s32 ch, u8* data, s32 len, s32* set);
s32 SFLIB_CheckHn(SfdObj* sfd);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);
s32 SFPTS_WritePtsQue(SfdObj* sfd, s32 bufno, SfmpsPtsEnt* ent);
s32 SFSET_GetCond(SfdObj* sfd, s32 cond);
void SFSET_SetCond(SfdObj* sfd, s32 cond, s32 val);
s32 SFTRN_GetPrepFlg(SfdObj* sfd, s32 trno);

s32 SFD_SetElementOutSj(SfdObj* sfd, s32 stmid, CriStream* sj, SfmpsElemFn fn, void* obj);
s32 SFMPS_Init(void);
s32 sfmps_ChkFatal(void);
s32 SFMPS_Finish(void);
s32 SFMPS_ExecServer(SfdObj* sfd);
s32 sfmps_ExecServerSub(SfdObj* sfd);
s32 sfmps_DecodeSomeUnit(SfdObj* sfd);
s32 sfmps_RingGetRead(SfdObj* sfd, u8** data, s32* len, s32 unused, s32* total);
s32 sfmps_RingAddRead(SfdObj* sfd, s32 nbyte);
s32 sfmps_DecodeOneUnit(SfdObj* sfd, u8* data, s32 len, s32* used, s32 total);
void sfmps_SkipNext(SfdObj* sfd, u8* data, s32 len, s32* used);
s32 sfmps_IsZero(s8* data, s32 len);
s32 sfmps_IsEndOfRingBuf(SfdObj* sfd, u8* ptr);
SfmpsSjInf* sfmps_GetSupSj(SfdObj* sfd);
s32 sfmps_CopyPketData(SfdObj* sfd, u8* data, s32 len, s32* used, s32* copied);
s32 sfmps_CopyElemOutSj(CriStream* sj, SfmpsElemFn fn, void* obj, s32 stmid, u8* data, s32 len);
s32 sfmps_CopyAudio(SfdObj* sfd, s32 ch, u8* data, s32 len, s32 pts);
s32 sfmps_CopyVideo(SfdObj* sfd, s32 ch, u8* data, s32 len, s32 pts);
s32 sfmps_AutoVchPlay(SfdObj* sfd, s32 ch);
s32 sfmps_CopyPrvate(SfdObj* sfd, s32 ch, u8* data, s32 len, s32 pts);
s32 sfmps_CopyUsrSj(SfdObj* sfd, s32 ch, u8* data, s32 len);
s32 sfmps_CopySj(CriStream* sj, u8* data, s32 len);
s32 sfmps_ExecCopySj(CriStream* sj, u8* data, s32 len);
s32 sfmps_CopyPadding(SfdObj* sfd, s32 ch, u8* data, s32 len, s32 pts);
s32 sfmps_CopyDstBuft(SfdObj* sfd, s32 bufno, u8* data, s32 len, s32 pts);
void sfmps_SetTermDst(SfdObj* sfd, s32 flg);
s32 sfmps_GetTermDst(SfdObj* sfd);
void sfmps_Concat(SfdObj* sfd);
s32 sfmps_ChkSupply(SfdObj* sfd, u8* data, s32 len, s32 total);
s32 sfmps_IsEffectiveEndcode(SfdObj* sfd, s32 kind);
void sfmps_ProcPrep(SfdObj* sfd);
void sfmps_ChkPrepFlg(SfdObj* sfd);
s32 sfmps_GetPrepDst(SfdObj* sfd);
void sfmps_SetPrepDst(SfdObj* sfd, s32 flg);
s32 sfmps_IsPrepEnd(SfdObj* sfd);
void sfmps_AdjustAvPlay(SfdObj* sfd);
void sfmps_GetStmNum(SfdObj* sfd, s32* nastm, s32* nvstm);
void sfmps_SetMvInf(SfdObj* sfd);
void sfmps_SetMpsHd(SfdObj* sfd);
void sfmps_SetMpsRaw(SfdObj* sfd, MPS mps, u8* data, s32 len);
s32 SFMPS_Create(SfdObj* sfd);
void sfmps_InitInf(SfmpsWork* wk);
void sfmps_ErrFn(void* obj, s32 code);
s32 SFMPS_Destroy(SfdObj* sfd);
s32 sfmps_DestroySub(MPS mps);
s32 SFMPS_Standby(SfdObj* sfd);
s32 SFMPS_Start(SfdObj* sfd);
s32 SFMPS_Stop(SfdObj* sfd);
s32 SFMPS_Pause(SfdObj* sfd, s32 sw);
s32 SFMPS_GetWrite(SfdObj* sfd, s32 arg1, s32 arg2);
s32 SFMPS_AddWrite(SfdObj* sfd, s32 arg1, s32 arg2);
s32 SFMPS_GetRead(SfdObj* sfd, void** frm);
s32 SFMPS_AddRead(SfdObj* sfd, void* frm);
s32 SFMPS_Seek(SfdObj* sfd);
void sfmps_SetCustomPketLen(SfdObj* sfd);
s32 sfmps_ReprocessHdr(SfdObj* sfd, SfmpsWork* wk, SfmpsHd* hd);
SfmpsHd* sfmps_GetHd(SfdObj* sfd);
s32 SFMPS_GetConcatCnt(SfdObj* sfd);

/* Transfer module interface of the MPEG system demultiplexer. */
const SfdTrIf SFD_tr_sd_mps = {
	SFMPS_Init,
	SFMPS_Finish,
	SFMPS_ExecServer,
	SFMPS_Create,
	SFMPS_Destroy,
	SFMPS_Standby,
	SFMPS_Start,
	SFMPS_Stop,
	SFMPS_Pause,
	SFMPS_GetWrite,
	SFMPS_AddWrite,
	SFMPS_GetRead,
	SFMPS_AddRead,
	SFMPS_Seek,
};

/* Copy functions by packet type: audio, video, private stream, padding. */
static const SfmpsCopyFn sfmps_CopyPketFn[4] = {
	sfmps_CopyAudio,
	sfmps_CopyVideo,
	sfmps_CopyPrvate,
	sfmps_CopyPadding,
};

static SfmpsLibWork sfmps_libwork;

s32 SFD_SetElementOutSj(SfdObj* sfd, s32 stmid, CriStream* sj, SfmpsElemFn fn, void* obj)
{
	SfmpsWork* wk;

	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFMPS_ERR_HN);
	}
	if (stmid < SFMPS_ELEM_MIN || stmid > SFMPS_ELEM_MAX) {
		return 0;
	}
	wk                                 = SFMPS_WK(sfd);
	wk->elemfn                         = fn;
	wk->elemobj                        = obj;
	wk->elemsj[stmid - SFMPS_ELEM_MIN] = sj;
	return 0;
}

s32 SFMPS_Init(void)
{
	if (sfmps_ChkFatal() != 0) {
		for (;;) {
		}
	}
	if (MPS_Init(SFMPS_MPS_NUM, sfmps_libwork.mpswk) != 0) {
		return SFLIB_SetErr(NULL, SFMPS_ERR_INIT);
	}
	sfmps_libwork.nlost = 0;
	return 0;
}

s32 sfmps_ChkFatal(void)
{
	s32 hnsiz;

	hnsiz = SFMPS_MPS_HNSIZ;
	if (hnsiz > SFMPS_MPS_HNMAX) {
		return SFLIB_SetErr(NULL, SFMPS_ERR_FATAL);
	}
	return 0;
}

s32 SFMPS_Finish(void)
{
	MPS_Finish();
	return 0;
}

s32 SFMPS_ExecServer(SfdObj* sfd)
{
	return sfmps_ExecServerSub(sfd);
}

s32 sfmps_ExecServerSub(SfdObj* sfd)
{
	s32 ret;

	if (sfmps_GetTermDst(sfd) == 1) {
		return 0;
	}
	ret = sfmps_DecodeSomeUnit(sfd);
	if (sfd->stat == SFMPS_STAT_PREP) {
		sfmps_ProcPrep(sfd);
	}
	return ret;
}

s32 sfmps_DecodeSomeUnit(SfdObj* sfd)
{
	s32 ret;
	u8* data;
	s32 len;
	s32 n;
	s32 total;
	s32 used;

	ret = 0;
	for (n = 0; n < 0x7FFFFFFF; n += used) {
		ret = sfmps_RingGetRead(sfd, &data, &len, 0, &total);
		if (ret != 0) {
			break;
		}
		ret = sfmps_DecodeOneUnit(sfd, data, len, &used, total);
		if (ret != 0 || used == 0) {
			break;
		}
		ret = sfmps_RingAddRead(sfd, used);
		if (ret != 0) {
			break;
		}
	}
	return ret;
}

s32 sfmps_RingGetRead(SfdObj* sfd, u8** data, s32* len, s32 unused, s32* total)
{
	SfmpsRingInf rinf;
	s32 ret;

	ret = SFBUF_RingGetRead(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].ibuf, &rinf);
	if (ret != 0) {
		return ret;
	}
	*data  = (u8*)rinf.ck[0].addr;
	*len   = rinf.ck[0].size;
	*total = rinf.ck[0].size + rinf.ck[1].size;
	return 0;
}

s32 sfmps_RingAddRead(SfdObj* sfd, s32 nbyte)
{
	s32 ret;
	s32 err;

	err = SFBUF_RingAddRead(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].ibuf, nbyte);
	ret = 0;
	if (err != 0) {
		ret = err;
	}
	return ret;
}

s32 sfmps_DecodeOneUnit(SfdObj* sfd, u8* data, s32 len, s32* used, s32 total)
{
	SfmpsWork* wk;
	MPS mps;
	s32 ret;
	s32 kind;
	s32 hdsiz;
	s32 n;
	s32 copied;
	s32 skip;

	ret   = 0;
	*used = 0;
	wk    = SFMPS_WK(sfd);
	mps   = wk->mps;
	if (sfmps_ChkSupply(sfd, data, len, total) == 0) {
		return 0;
	}
	if (MPS_DecHd(mps, data, len, &hdsiz, &kind) != 0) {
		ret = SFLIB_SetErr(sfd, SFMPS_ERR_DECHD);
	}
	if (kind & SFMPS_DLM_SYS) {
		sfmps_SetMpsRaw(sfd, mps, data, len);
	}
	if (kind == SFMPS_DLM_END && SFCON_IsEndcodeSkip(sfd) != 0) {
		sfmps_Concat(sfd);
		*used = SFMPS_DLM_SIZ;
	} else if (kind == SFMPS_DLM_END && SFCON_IsSystemEndcodeSkip(sfd) != 0) {
		*used = SFMPS_DLM_SIZ;
	} else if (kind == 0) {
		sfmps_SkipNext(sfd, data, len, &skip);
		*used = skip;
	} else if (!(kind & SFMPS_DLM_PKET)) {
		ret = SFLIB_SetErr(sfd, SFMPS_ERR_DLM);
	} else {
		data += hdsiz;
		len -= hdsiz;
		ret = sfmps_CopyPketData(sfd, data, len, &n, &copied);
		if (copied == 1) {
			*used = hdsiz + n;
		}
	}
	return ret;
}

void sfmps_SkipNext(SfdObj* sfd, u8* data, s32 len, s32* used)
{
	s32 n;
	s32 pketmin;

	*used   = 0;
	pketmin = sfd->pketmin;
	if (len >= pketmin + 3 && sfmps_IsZero((s8*)data, pketmin) != 0) {
		*used = pketmin;
		return;
	}
	for (n = 0; len >= SFMPS_DLM_SIZ; n++, data++, len--) {
		if (MPS_CheckDelim(data) & SFMPS_DLM_ANY) {
			*used = n;
			return;
		}
	}
	if (len > 0 && len < SFMPS_DLM_SIZ && sfmps_IsEndOfRingBuf(sfd, data + len) != 0) {
		n += len;
	}
	*used = n;
}

s32 sfmps_IsZero(s8* data, s32 len)
{
	s32 i;

	for (i = 0; i < len; i++) {
		if (*data++ != 0) {
			return 0;
		}
	}
	return 1;
}

s32 sfmps_IsEndOfRingBuf(SfdObj* sfd, u8* ptr)
{
	SfmpsSjInf* sjinf;

	sjinf = sfmps_GetSupSj(sfd);
	if (sjinf->unk0 == 0 && (sjinf->xsize != 0 || sjinf->unk14 != 0)) {
		return 0;
	}
	if (ptr == (u8*)(sjinf->buf + sjinf->bsize)) {
		return 1;
	}
	return 0;
}

SfmpsSjInf* sfmps_GetSupSj(SfdObj* sfd)
{
	return &SFMPS_GET_BUF(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].ibuf)->sjinf;
}

s32 sfmps_CopyPketData(SfdObj* sfd, u8* data, s32 len, s32* used, s32* copied)
{
	s32 ret;
	SfmpsWork* wk;
	s32 stmid;
	s32 type;
	SfmpsPketHd pket;
	s32 pts;
	s32 ch;
	s32 plen;
	CriStream* sj;

	ret     = 0;
	*used   = 0;
	*copied = 0;
	wk      = SFMPS_WK(sfd);
	if (MPS_GetPketHd(wk->mps, &pket) != 0) {
		ret = SFLIB_SetErr(sfd, SFMPS_ERR_PKETHD);
	}
	stmid = pket.stmid;
	type  = pket.type;
	ch    = pket.ch;
	pts   = pket.pts;
	plen  = pket.len;
	if (plen < 0) {
		return SFLIB_SetErr(sfd, SFMPS_ERR_PKETLEN);
	}
	if (plen == 0) {
		*used   = 0;
		*copied = 1;
		return 0;
	}
	if (len < plen) {
		return 0;
	}
	sj = wk->elemsj[stmid - SFMPS_ELEM_MIN];
	if (sj != NULL) {
		*copied = sfmps_CopyElemOutSj(sj, wk->elemfn, wk->elemobj, stmid, data, plen);
	} else {
		*copied = sfmps_CopyPketFn[type](sfd, ch, data, plen, pts);
	}
	switch (*copied) {
		case 1:
			*used = plen;
			break;
		case 0:
			break;
		default:
			ret = *copied;
			break;
	}
	return ret;
}

s32 sfmps_CopyElemOutSj(CriStream* sj, SfmpsElemFn fn, void* obj, s32 stmid, u8* data, s32 len)
{
	s32 ret;

	ret = sfmps_CopySj(sj, data, len);
	if (ret == 1 && fn != NULL) {
		fn(obj, stmid);
	}
	return ret;
}

s32 sfmps_CopyAudio(SfdObj* sfd, s32 ch, u8* data, s32 len, s32 pts)
{
	SfmpsWork* wk;
	s32 sel;
	s32 match;

	if (SFSET_GetCond(sfd, SFMPS_COND_AUDIO) == 0) {
		return 1;
	}
	wk = SFMPS_WK(sfd);
	if (wk->ach == -1) {
		wk->ach = ch;
	}
	if (wk->firstach == -1) {
		wk->firstach = ch;
	}
	sel = SFSET_GetCond(sfd, SFMPS_COND_ACH);
	if (sel != -1) {
		if (SFSET_GetCond(sfd, SFMPS_COND_CHSWITCH) != 0) {
			match = ch < wk->lastach;
		} else {
			match = ch == wk->firstach;
		}
		if (match != 0) {
			wk->ach = sel;
		}
	}
	wk->lastach = ch;
	if (wk->ach != ch) {
		return 1;
	}
	if (pts >= 0) {
		wk->apts0   = (pts < wk->apts0) ? pts : wk->apts0;
		wk->aptsmin = (pts < wk->aptsmin) ? pts : wk->aptsmin;
		pts -= wk->apts0;
	}
	return sfmps_CopyDstBuft(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].abuf, data, len, pts);
}

s32 sfmps_CopyVideo(SfdObj* sfd, s32 ch, u8* data, s32 len, s32 pts)
{
	SfmpsWork* wk;
	s32 sel;
	s32 match;
	s32 seq;

	if (SFSET_GetCond(sfd, SFMPS_COND_VIDEO) == 0) {
		return 1;
	}
	wk = SFMPS_WK(sfd);
	if (wk->vch == -1) {
		wk->vch = sfmps_AutoVchPlay(sfd, ch);
	}
	if (wk->firstvch == -1) {
		wk->firstvch = ch;
	}
	sel = SFSET_GetCond(sfd, SFMPS_COND_VCH);
	if (sel != -1) {
		if (SFSET_GetCond(sfd, SFMPS_COND_CHSWITCH) != 0) {
			match = ch < wk->lastvch;
		} else {
			match = ch == wk->firstvch;
		}
		if (match != 0 && wk->vch != sel) {
			if (len < 4) {
				seq = 0;
			} else if (data[0] != 0) {
				seq = 0;
			} else if (data[1] != 0) {
				seq = 0;
			} else if (data[2] != 1) {
				seq = 0;
			} else if (data[3] == 0xB3) {
				seq = 1;
			} else {
				seq = data[3] == 0xB8;
			}
			if (seq != 0) {
				wk->vch = sel;
			}
		}
	}
	wk->lastvch = ch;
	if (wk->vch != ch) {
		return 1;
	}
	return sfmps_CopyDstBuft(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].vbuf, data, len, pts);
}

s32 sfmps_AutoVchPlay(SfdObj* sfd, s32 ch)
{
	s32 nvstm;
	s32 nastm;

	switch (SFSET_GetCond(sfd, SFMPS_COND_AUTOVCH)) {
		case 1:
			return ch;
		case 2:
			sfmps_GetStmNum(sfd, &nastm, &nvstm);
			if (nvstm >= 2) {
				return 2;
			}
			return ch;
		case 0:
			break;
	}
	return ch;
}

s32 sfmps_CopyPrvate(SfdObj* sfd, s32 ch, u8* data, s32 len, s32 pts)
{
	s32 set;

	if (SFHDS_SetHdr(sfd, ch, data, len, &set) != 0) {
		if (set != 0) {
			sfmps_CopyUsrSj(sfd, 0, data - SFMPS_PRV2HD_SIZ, len + SFMPS_PRV2HD_SIZ);
		}
		return 1;
	}
	return sfmps_CopyUsrSj(sfd, ch, data, len);
}

s32 sfmps_CopyUsrSj(SfdObj* sfd, s32 ch, u8* data, s32 len)
{
	SfmpsUoch uoch;
	CriStream* sj;
	SfmpsUoFn fn;
	SfmpsUoObjFn objfn;
	void* obj;
	s32 ret;

	if (sfd->trn[SFMPS_TRNO_SYSDEC].uobuf == SFMPS_BUF_NONE) {
		return 1;
	}
	SFBUF_GetUoch(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].uobuf, ch, &uoch);
	sj    = uoch.sj;
	fn    = uoch.fn;
	objfn = uoch.objfn;
	obj   = uoch.obj;
	if (sj == NULL) {
		return 1;
	}
	ret = sfmps_CopySj(sj, data, len);
	if (ret == 1) {
		if (fn != NULL) {
			fn(sfd, ch);
		}
		if (objfn != NULL) {
			objfn(obj, ch);
		}
	}
	return ret;
}

s32 sfmps_CopySj(CriStream* sj, u8* data, s32 len)
{
	s32 n;

	if (sj->vtbl->get(sj, 0) < len) {
		return 0;
	}
	n = sfmps_ExecCopySj(sj, data, len);
	if (n == 0) {
		return 0;
	}
	len -= n;
	data += n;
	if (len > 0) {
		n = sfmps_ExecCopySj(sj, data, len);
		if (n != len) {
			sfmps_libwork.nlost++;
		}
	}
	return 1;
}

s32 sfmps_ExecCopySj(CriStream* sj, u8* data, s32 len)
{
	CriChunk ck;

	sj->vtbl->read(sj, 0, len, &ck);
	MEM_Copy(ck.addr, data, ck.size);
	sj->vtbl->put(sj, 1, &ck);
	return ck.size;
}

s32 sfmps_CopyPadding(SfdObj* sfd, s32 ch, u8* data, s32 len, s32 pts)
{
	return 1;
}

s32 sfmps_CopyDstBuft(SfdObj* sfd, s32 bufno, u8* data, s32 len, s32 pts)
{
	SfmpsRingInf rinf;
	SfmpsPtsEnt ent;
	s32 ret;
	s8* addr0;
	s32 size0;
	s8* addr1;
	s32 size1;
	s32 unk;

	ret = SFBUF_RingGetWrite(sfd, bufno, &rinf);
	if (ret != 0) {
		return ret;
	}
	addr0 = (s8*)rinf.ck[0].addr;
	size0 = rinf.ck[0].size;
	addr1 = (s8*)rinf.ck[1].addr;
	size1 = rinf.ck[1].size;
	unk   = rinf.unk14;
	if (len > size0 + size1) {
		return 0;
	}
	if (len <= size0) {
		MEM_Copy(addr0, data, len);
	} else {
		MEM_Copy(addr0, data, size0);
		MEM_Copy(addr1, data + size0, len - size0);
	}
	ret = SFBUF_RingAddWrite(sfd, bufno, len, unk);
	if (ret != 0) {
		return ret;
	}
	if (pts >= 0) {
		ent.pts = pts;
		ent.adr = addr0;
		ent.len = len;
		ret     = SFPTS_WritePtsQue(sfd, bufno, &ent);
		if (ret != 0) {
			return ret;
		}
	}
	return 1;
}

void sfmps_SetTermDst(SfdObj* sfd, s32 flg)
{
	SFBUF_SetTermFlg(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].abuf, flg);
	SFBUF_SetTermFlg(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].vbuf, flg);
	SFBUF_SetTermFlg(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].uobuf, flg);
}

s32 sfmps_GetTermDst(SfdObj* sfd)
{
	s32 aflg;
	s32 vflg;
	s32 uflg;

	aflg = SFBUF_GetTermFlg(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].abuf);
	vflg = SFBUF_GetTermFlg(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].vbuf);
	uflg = SFBUF_GetTermFlg(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].uobuf);
	return aflg & vflg & uflg;
}

void sfmps_Concat(SfdObj* sfd)
{
	SFMPS_WK(sfd)->concatcnt++;
}

s32 sfmps_ChkSupply(SfdObj* sfd, u8* data, s32 len, s32 total)
{
	s32 pketmin;
	SfmpsWork* wk;
	s32 ibuf;
	s32 kind;

	wk      = SFMPS_WK(sfd);
	ibuf    = sfd->trn[SFMPS_TRNO_SYSDEC].ibuf;
	pketmin = sfd->pketmin;
	if (len >= SFMPS_DLM_SIZ) {
		kind = MPS_CheckDelim(data);
		if (kind == SFMPS_DLM_END) {
			if (sfd->trn[SFMPS_TRNO_SYSDEC].endpos < 0) {
				sfd->trn[SFMPS_TRNO_SYSDEC].endpos = SFBUF_GetRTot(sfd, ibuf) + SFMPS_DLM_SIZ;
			}
			wk->endcode = 1;
		} else if (kind != 0) {
			wk->endcode = 0;
		}
	} else {
		kind = 0;
	}
	if (sfmps_IsEffectiveEndcode(sfd, kind) != 0) {
		sfmps_SetTermDst(sfd, 1);
		return 0;
	}
	if (total < SFMPS_DLM_SIZ && SFBUF_GetTermFlg(sfd, ibuf) == 1) {
		sfmps_SetTermDst(sfd, 1);
		return 0;
	}
	if (len < pketmin) {
		if (kind == SFMPS_DLM_PACK) {
			return 0;
		} else if (kind == SFMPS_DLM_PKET) {
			return 1;
		} else {
			return 1;
		}
	} else {
		return 1;
	}
}

s32 sfmps_IsEffectiveEndcode(SfdObj* sfd, s32 kind)
{
	if (kind != SFMPS_DLM_END) {
		return 0;
	}
	if (SFCON_IsEndcodeSkip(sfd) != 0 || SFCON_IsSystemEndcodeSkip(sfd) != 0) {
		return 0;
	}
	return 1;
}

void sfmps_ProcPrep(SfdObj* sfd)
{
	s32 nvstm;
	s32 nastm;

	sfmps_GetStmNum(sfd, &nastm, &nvstm);
	sfmps_ChkPrepFlg(sfd);
	sfmps_SetMvInf(sfd);
	sfmps_AdjustAvPlay(sfd);
	sfmps_SetMpsHd(sfd);
}

void sfmps_ChkPrepFlg(SfdObj* sfd)
{
	if (sfmps_GetPrepDst(sfd) != 1 && SFBUF_GetPrepFlg(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].ibuf) == 1
	    && sfmps_IsPrepEnd(sfd) != 0) {
		sfmps_SetPrepDst(sfd, 1);
	}
}

s32 sfmps_GetPrepDst(SfdObj* sfd)
{
	s32 aflg;
	s32 vflg;
	s32 uflg;

	aflg = SFBUF_GetPrepFlg(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].abuf);
	vflg = SFBUF_GetPrepFlg(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].vbuf);
	uflg = SFBUF_GetPrepFlg(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].uobuf);
	return aflg | vflg | uflg;
}

void sfmps_SetPrepDst(SfdObj* sfd, s32 flg)
{
	SFBUF_SetPrepFlg(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].abuf, flg);
	SFBUF_SetPrepFlg(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].vbuf, flg);
	SFBUF_SetPrepFlg(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].uobuf, flg);
}

s32 sfmps_IsPrepEnd(SfdObj* sfd)
{
	SfmpsBuf* buf;
	s32 max;
	s32 siz;
	s32 need;

	buf = SFMPS_GET_BUF(sfd, sfd->trn[SFMPS_TRNO_SYSDEC].ibuf);
	siz = sfd->prepsiz;
	max = sfd->prepmax;
	if (siz <= 0) {
		siz = buf->sjinf.bsize;
	}
	if (siz <= 0) {
		siz = max;
	}
	need = (siz < max) ? siz : max;
	if (SFBUF_GetWTot(sfd, 0) < need) {
		return 0;
	}
	return 1;
}

void sfmps_AdjustAvPlay(SfdObj* sfd)
{
	SfmpsWork* wk;

	wk = SFMPS_WK(sfd);
	if (SFSET_GetCond(sfd, SFMPS_COND_AUDIO) == 1 && wk->nastm == 0
	    && SFTRN_GetPrepFlg(sfd, SFMPS_TRNO_ADEC) != 0) {
		SFSET_SetCond(sfd, SFMPS_COND_AUDIO, 0);
	}
	if (SFSET_GetCond(sfd, SFMPS_COND_VIDEO) == 1 && wk->nvstm == 0
	    && SFTRN_GetPrepFlg(sfd, SFMPS_TRNO_VDEC) != 0) {
		SFSET_SetCond(sfd, SFMPS_COND_VIDEO, 0);
	}
}

void sfmps_GetStmNum(SfdObj* sfd, s32* nastm, s32* nvstm)
{
	SfmpsWork* wk;
	MPS mps;
	SfmpsSysHd sys;
	s32 na;
	s32 nv;
	s32 i;

	na  = 0;
	nv  = 0;
	wk  = SFMPS_WK(sfd);
	mps = wk->mps;
	for (i = 0; i < 3; i++) {
		MPS_GetSysHd(mps, &sys, i);
		na = (na > sys.nastm) ? na : sys.nastm;
		nv = (nv > sys.nvstm) ? nv : sys.nvstm;
	}
	wk->nastm = na;
	wk->nvstm = nv;
	*nastm    = wk->nastm;
	*nvstm    = wk->nvstm;
}

void sfmps_SetMvInf(SfdObj* sfd)
{
	SfmpsWork* wk;
	MPS mps;
	SfmpsPackHd pack;
	SfmpsSysHd sys;

	wk  = SFMPS_WK(sfd);
	mps = wk->mps;
	MPS_GetPackHd(mps, &pack);
	if (pack.muxrate != -1 && pack.muxrate > 0) {
		sfd->muxrate = pack.muxrate;
	}
	MPS_GetSysHd(mps, &sys, 1);
	if (sys.unk10 != -1) {
		sfd->unk928 = sys.unk10;
	}
	if (sfd->nastm == -1) {
		sfd->nastm = wk->nastm;
	}
	if (sfd->nvstm == -1) {
		sfd->nvstm = wk->nvstm;
	}
}

void sfmps_SetMpsHd(SfdObj* sfd)
{
	SfmpsHd* hd;
	SfmpsWork* wk;

	hd = sfmps_GetHd(sfd);
	if (hd == NULL) {
		return;
	}
	if (SFMPS_WK(sfd)->aptsmin == 0x7FFFFFFF) {
		return;
	}
	wk          = SFMPS_WK(sfd);
	sfd->ptsofs = wk->aptsmin - hd->apts0;
	if (hd->valid != 0) {
		return;
	}
	hd->byterate = sfd->muxrate * 50;
	hd->unk8     = sfd->unk928;
	hd->nvstm    = wk->nvstm;
	hd->nastm    = wk->nastm;
	hd->unk14    = sfd->unkDD4;
	hd->apts0    = wk->apts0;
	hd->firstvch = wk->firstvch;
	hd->firstach = wk->firstach;
}

void sfmps_SetMpsRaw(SfdObj* sfd, MPS mps, u8* data, s32 len)
{
	SfmpsHd* hd;
	SfmpsHdRaw* raw;
	SfmpsSysHd sys;
	s32 n;
	u8* dst;

	hd = sfmps_GetHd(sfd);
	if (hd != NULL && hd->valid == 0) {
		raw = &hd->raw;
		MPS_GetLastSysHd(mps, &sys);
		n = (len < SFMPS_SYSRAW_SIZ) ? len : SFMPS_SYSRAW_SIZ;
		if (sys.nvstm > 0) {
			raw->len = n;
			dst      = raw->sys;
		} else if (sys.nastm > 0) {
			raw->len2 = n;
			dst       = raw->sys2;
		} else {
			return;
		}
		MEM_Copy(dst, data, n);
	}
}

s32 SFMPS_Create(SfdObj* sfd)
{
	SfmpsWork* wk;
	MPS mps;

	wk                             = &sfd->mpswk;
	sfd->trn[SFMPS_TRNO_SYSDEC].wk = wk;
	sfmps_InitInf(wk);
	mps = MPS_Create();
	if (mps == NULL) {
		return SFLIB_SetErr(sfd, SFMPS_ERR_CREATE);
	}
	if (MPS_SetErrFn(mps, sfmps_ErrFn, sfd) != 0) {
		MPS_Destroy(mps);
		return SFLIB_SetErr(sfd, SFMPS_ERR_ERRFN);
	}
	wk->mps = mps;
	return 0;
}

void sfmps_InitInf(SfmpsWork* wk)
{
	s32 i;

	wk->mps       = NULL;
	wk->nvstm     = 0;
	wk->nastm     = 0;
	wk->apts0     = 0x7FFFFFFF;
	wk->aptsmin   = 0x7FFFFFFF;
	wk->concatcnt = 0;
	wk->lastvch   = 0x7FFFFFFF;
	wk->lastach   = 0x7FFFFFFF;
	wk->firstvch  = -1;
	wk->firstach  = -1;
	wk->vch       = -1;
	wk->ach       = -1;
	wk->endcode   = 0;
	for (i = 0; i < SFMPS_ELEM_MAX - SFMPS_ELEM_MIN + 1; i++) {
		wk->elemsj[i] = NULL;
	}
	wk->elemfn  = NULL;
	wk->elemobj = NULL;
}

void sfmps_ErrFn(void* obj, s32 code)
{
	SFLIB_SetErr((SfdObj*)obj, code);
}

s32 SFMPS_Destroy(SfdObj* sfd)
{
	if (sfmps_DestroySub(SFMPS_WK(sfd)->mps) != 0) {
		return SFLIB_SetErr(sfd, SFMPS_ERR_DESTROY);
	}
	return 0;
}

s32 sfmps_DestroySub(MPS mps)
{
	return MPS_Destroy(mps);
}

s32 SFMPS_Standby(SfdObj* sfd)
{
	return 0;
}

s32 SFMPS_Start(SfdObj* sfd)
{
	return 0;
}

s32 SFMPS_Stop(SfdObj* sfd)
{
	return 0;
}

s32 SFMPS_Pause(SfdObj* sfd, s32 sw)
{
	return 0;
}

s32 SFMPS_GetWrite(SfdObj* sfd, s32 arg1, s32 arg2)
{
	return SFLIB_SetErr(sfd, SFMPS_ERR_NOTSUP);
}

s32 SFMPS_AddWrite(SfdObj* sfd, s32 arg1, s32 arg2)
{
	return SFLIB_SetErr(sfd, SFMPS_ERR_NOTSUP);
}

s32 SFMPS_GetRead(SfdObj* sfd, void** frm)
{
	return SFLIB_SetErr(sfd, SFMPS_ERR_NOTSUP);
}

s32 SFMPS_AddRead(SfdObj* sfd, void* frm)
{
	return SFLIB_SetErr(sfd, SFMPS_ERR_NOTSUP);
}

s32 SFMPS_Seek(SfdObj* sfd)
{
	SfmpsHd* hd;
	SfmpsWork* wk;
	s32 ret;

	hd = sfmps_GetHd(sfd);
	if (hd == NULL) {
		return 0;
	}
	if (hd->valid == 0) {
		return 0;
	}
	wk = SFMPS_WK(sfd);
	SFHDS_ReprocessHdr(sfd);
	ret = sfmps_ReprocessHdr(sfd, wk, hd);
	if (ret != 0) {
		return ret;
	}
	wk->firstvch = hd->firstvch;
	wk->firstach = hd->firstach;
	sfd->unkDD4  = hd->unk14;
	wk->apts0    = hd->apts0;
	return 0;
}

void sfmps_SetCustomPketLen(SfdObj* sfd) { }

s32 sfmps_ReprocessHdr(SfdObj* sfd, SfmpsWork* wk, SfmpsHd* hd)
{
	MPS mps;
	SfmpsHdRaw* raw;
	s32 err1;
	s32 err2;
	s32 kind;
	s32 hdsiz;

	raw  = &hd->raw;
	mps  = wk->mps;
	err1 = MPS_DecHd(mps, raw->sys, raw->len, &hdsiz, &kind);
	err2 = MPS_DecHd(mps, raw->sys2, raw->len2, &hdsiz, &kind);
	if (err1 != 0 || err2 != 0) {
		return SFLIB_SetErr(sfd, SFMPS_ERR_REPROC);
	}
	return 0;
}

SfmpsHd* sfmps_GetHd(SfdObj* sfd)
{
	SfmpsSeeInf* seeinf;

	seeinf = sfd->seeinf;
	if (seeinf == NULL) {
		return NULL;
	}
	if (SFMPS_WK(sfd)->concatcnt > 0) {
		return NULL;
	}
	return &seeinf->mpshd;
}

s32 SFMPS_GetConcatCnt(SfdObj* sfd)
{
	return SFMPS_WK(sfd)->concatcnt;
}
