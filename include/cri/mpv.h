#ifndef CRI_MPV_H
#define CRI_MPV_H

#include "types.h"
#include "cri/sj.h"

#ifdef __cplusplus
extern "C" {
#endif

/* MPV_CheckDelim results (start code kinds). */
#define MPV_DLM_SLICE  0x01 /* 0x00000102--0x000001AF */
#define MPV_DLM_SLICE1 0x02 /* first slice, 0x00000101 (with MPV_DLM_SLICE) */
#define MPV_DLM_PIC    0x04 /* 0x00000100 */
#define MPV_DLM_GOP    0x08 /* 0x000001B8 */
#define MPV_DLM_EXT    0x10 /* 0x000001B5 */
#define MPV_DLM_UD     0x20 /* 0x000001B2 */
#define MPV_DLM_SEQ    0x40 /* 0x000001B3 */
#define MPV_DLM_SEQEND 0x80 /* 0x000001B7 */

typedef void (*MpvErrFn)(void* obj, s32 code);

/* Error information of the library and of each handle. */
typedef struct MpvErrInf {
	MpvErrFn fn; /* 0x00 */
	void* obj;   /* 0x04 */
	s32 code;    /* 0x08 */
	s32 unkC;    /* 0x0C */
	s32 unk10;   /* 0x10 */
} MpvErrInf;

/* Plane of a picture buffer (see SfmpvPlane in sfmpv.c). */
typedef struct MpvPlane {
	u8* cb;     /* 0x0 */
	u8* cr;     /* 0x4 */
	u8* y;      /* 0x8 */
	s16 cpitch; /* 0xC */
	s16 ypitch; /* 0xE */
} MpvPlane;

/* Picture attributes (0x50 bytes, see SfmpvPicAtr in sfmpv.c). */
typedef struct MpvPicAtr {
	s32 width;    /* 0x00 */
	s32 height;   /* 0x04 */
	s32 unk8;     /* 0x08 */
	s32 unkC;     /* 0x0C */
	s32 frate;    /* 0x10 */
	s32 tref;     /* 0x14 */
	s32 ptype;    /* 0x18 */
	s32 drop;     /* 0x1C */
	s32 hour;     /* 0x20 */
	s32 min;      /* 0x24 */
	s32 sec;      /* 0x28 */
	s32 frm;      /* 0x2C */
	s32 seqid;    /* 0x30 */
	s32 unk34[7]; /* 0x34 */
} MpvPicAtr;

/* Picture decoding parameters and results (0x30 bytes). */
typedef struct MpvFrm {
	MpvPlane ref[2]; /* 0x00 (reference pictures) */
	void* buf;       /* 0x20 (output frame buffer) */
	MpvPicAtr* atr;  /* 0x24 (attributes of the decoded picture) */
	s32 unk28;       /* 0x28 (change of err.unkC while decoding) */
	s32 unk2C;       /* 0x2C (change of err.unk10 while decoding) */
} MpvFrm;

/* Number of MPV_SetCond conditions held by a handle. */
#define MPV_COND_NUM 16

/* Decoder state at handle offset 0x78 (partial). */
typedef struct MpvDec {
	u8 unk0[0x18];
	s32 dctcnt0; /* 0x18 (first MPV_GetDctCnt output) */
	s32 dctcnt1; /* 0x1C (second MPV_GetDctCnt output) */
	u8 unk20[0x2C - 0x20];
	void* unk2C; /* 0x2C */
	void* unk30; /* 0x30 */
	u8 unk34[0x48 - 0x34];
	void* unk48; /* 0x48 */
} MpvDec;

/*
 * MPV decoder handle, one 0x2000 byte slot of the handle pool. Only the
 * members the reconstructed units use are described; offsets are VERIFIED
 * from the retail accesses.
 */
typedef struct MpvObj {
	u8 unk0[0x10];
	void* tbl[12]; /* 0x10 (decoder tables and work areas) */
	u8* clip;      /* 0x40 (clip table of the handle) */
	u8 unk44[0x78 - 0x44];
	MpvDec dec; /* 0x78 */
	u8 unkC4[0x110 - 0xC4];
	u8* unk110; /* 0x110 */
	u8* unk114; /* 0x114 */
	u8* unk118; /* 0x118 */
	u8* unk11C; /* 0x11C */
	u8 unk120[0x188 - 0x120];
	s32 stat;               /* 0x188 (MPVLIB_STAT_*) */
	s32 unk18C;             /* 0x18C */
	s32 cond[MPV_COND_NUM]; /* 0x190 (MPV_SetCond values) */
	MpvPicAtr atr;          /* 0x1D0 (attributes of the last picture) */
	MpvErrInf err;          /* 0x220 */
	MpvFrm frm;             /* 0x234 (parameters of the current picture) */
	u8 unk264[0x278 - 0x264];
	s32 bitrate;  /* 0x278 (bit_rate, 400 bit/s units) */
	s32 vbvsiz;   /* 0x27C (vbv_buffer_size, 16 kbit units) */
	s32 unk280;   /* 0x280 */
	s32 unk284;   /* 0x284 (first MPV_GetLinkFlg output) */
	s32 unk288;   /* 0x288 (second MPV_GetLinkFlg output) */
	s32 vbvdelay; /* 0x28C (vbv_delay, 90 kHz ticks) */
	u8 unk290[0x2B8 - 0x290];
	s32 unk2B8; /* 0x2B8 */
	u8 unk2BC[0x324 - 0x2BC];
	u8* buf[6]; /* 0x324 */
	u8 unk33C[0x340 - 0x33C];
	u8 buf340[0x80];
	u8 buf3C0[0x80];
	u8 buf440[0x80];
	u8 buf4C0[0x80];
	u8 buf540[0x80];
	u8 buf5C0[0x80];
	u8 buf640[0xCC0 - 0x640];
	u8 bufCC0[0x12C0 - 0xCC0];
	s32 unk12C0; /* 0x12C0 */
	s32 unk12C4; /* 0x12C4 */
	u8 unk12C8[0x12D4 - 0x12C8];
	s32 unk12D4;   /* 0x12D4 (2 selects the alternative decoder) */
	s32 unk12D8;   /* 0x12D8 */
	s32 unk12DC;   /* 0x12DC */
	s32 unk12E0;   /* 0x12E0 */
	s32 unk12E4;   /* 0x12E4 */
	void* unk12E8; /* 0x12E8 */
	void* unk12EC; /* 0x12EC */
	s32 unk12F0;   /* 0x12F0 */
	s32 unk12F4;   /* 0x12F4 */
	void* unk12F8; /* 0x12F8 */
	void* unk12FC; /* 0x12FC */
	s32 unk1300;   /* 0x1300 */
	u8 unk1304[0x2000 - 0x1304];
} MpvObj;

typedef MpvObj* MPV;

s32 MPV_CheckDelim(u8* ptr);
u8* MPV_BsearchDelim(u8* end, s32 len, s32 mask);
u8* MPV_SearchDelim(u8* ptr, s32 len, s32 mask);
u8* MPV_CopyStm(u8* dst, u8* src, s32 len, s32 mask);

void MPVERR_Init(void);
void MPVERR_InitErrInf(MpvErrInf* err);
s32 MPV_SetErrFunc(MPV mpv, MpvErrFn fn, void* obj);
s32 MPV_GetErrInf(MPV mpv, MpvErrInf* err);
s32 MPVERR_SetCode(MPV mpv, s32 code);

s32 MPV_DecodeFrm(MPV mpv, CriChunk* ck, s32* nbyte, MpvFrm* frm);
s32 MPV_SkipFrm(MPV mpv, CriChunk* ck, s32* nbyte);
void MPVFRM_Init(void);
s32 MPV_DecodeFrmSj(MPV mpv, CriStream* sj, MpvFrm* frm);
s32 MPV_SkipFrmSj(MPV mpv, CriStream* sj);

s32 MPV_GetPicAtr(MPV mpv, MpvPicAtr* atr);
s32 MPV_GetBitRate(MPV mpv, s32* bitrate);
s32 MPV_GetVbvBufSiz(MPV mpv, s32* vbvsiz, s32* vbvdelay, s32* vbvocc);
s32 MPV_GetLinkFlg(MPV mpv, s32* flg0, s32* flg1);

s32 MPV_Init(s32 nhn, void* work);
const char* MPV_GetVersionStr(void);
void MPV_Finish(void);
MPV MPV_Create(void);
s32 MPV_Destroy(MPV mpv);
void MPV_GetDctCnt(MPV mpv, s32* cnt0, s32* cnt1);
void MPV_MbCbFn(void);
s32 MPV_SetCond(MPV mpv, s32 id, s32 val);
u32 MPVLIB_ConvIix(u32 adr);
u32 MPVLIB_ConvOix(u32 adr);
s32 MPVLIB_CheckHn(MPV mpv);

#ifdef __cplusplus
}
#endif

#endif
