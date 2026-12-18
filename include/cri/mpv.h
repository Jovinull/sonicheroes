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

/* MpvObj.codec: unknown, MPEG-1 (no sequence extension) or MPEG-2. The
   MPEG-2 streams go to the alternative decoder. */
#define MPV_CODEC_UNKNOWN 0
#define MPV_CODEC_MPEG1   1
#define MPV_CODEC_ALT     2

/* MpvObj.lastsc: kind of the last decoded header. */
#define MPV_SC_SEQ 1
#define MPV_SC_GOP 2
#define MPV_SC_PIC 3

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
	s32 mbw;      /* 0x08 (width in macroblocks) */
	s32 mbh;      /* 0x0C (height in macroblocks) */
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
typedef void (*MpvFn)(void);
typedef void (*MpvUsrFn)(void* obj, s32 sc);

/* Output of the user data that follows one kind of header. */
typedef struct MpvUsrSj {
	CriStream* sj; /* 0x0 */
	MpvUsrFn func; /* 0x4 (called after each copy) */
	void* obj;     /* 0x8 */
} MpvUsrSj;

/* Motion vector parameters and state of one direction. */
typedef struct MpvMv {
	s32 fullpel; /* 0x00 (full_pel_*_vector) */
	s32 rsize;   /* 0x04 (*_f_code minus one) */
	s32 shift;   /* 0x08 (27 - rsize) */
	s32 f;       /* 0x0C (1 << rsize) */
	s32 predx;   /* 0x10 (motion vector predictors) */
	s32 predy;   /* 0x14 */
	s32 x;       /* 0x18 (motion vector of the macroblock, half pels) */
	s32 y;       /* 0x1C */
	s32 unk20;   /* 0x20 */
} MpvMv;

/* Bit reader of the slice data: the current and next stream words, the
   bit position in the current word and the following word. */
typedef struct MpvBs {
	u32 cur;  /* 0x0 */
	u32 nxt;  /* 0x4 */
	s32 pos;  /* 0x8 */
	u32* ptr; /* 0xC */
} MpvBs;

/* Parameters of the coefficient decoder of one block. */
typedef struct MpvBlk {
	u8 unk0[0x1C];
	s32* coef;    /* 0x1C (coefficients of the block) */
	u8* qmat;     /* 0x20 (quantiser matrix) */
	s32 qscale;   /* 0x24 */
	s32* dcpred;  /* 0x28 (DC predictor of the component, intra only) */
	void* dctbl;  /* 0x2C (DC size table of the component, intra only) */
	s32 nonintra; /* 0x30 */
} MpvBlk;

/* Pixel copy of the motion compensation functions. */
typedef struct MpvMc {
	u8 unk0[0x14];
	u8* cpydst;   /* 0x14 (destination of fn_17_14898) */
	u8* dst;      /* 0x18 */
	s32 cpypitch; /* 0x1C (source pitch of fn_17_14898) */
	s32 pitch;    /* 0x20 */
	u8* src;      /* 0x24 */
	u8* src2;     /* 0x28 (source of the second row or of the half pel) */
} MpvMc;

/* Sum of a prediction and the inverse DCT output of a macroblock. */
typedef struct MpvAdd {
	u8* clip;  /* 0x0 (clip table) */
	s16* coef; /* 0x4 (inverse DCT output, 6 blocks) */
	u8* dst;   /* 0x8 (first prediction and result, 0x180 bytes) */
	u8* src;   /* 0xC (second prediction) */
} MpvAdd;

/* Destination of the six blocks of a macroblock. */
typedef struct MpvBlkDst {
	u8* ptr;   /* 0x0 */
	s32 pitch; /* 0x4 */
} MpvBlkDst;

typedef struct MpvBlkTbl {
	s32 unk0;         /* 0x00 (4, or -1 when cond[5] is 0) */
	MpvBlkDst blk[6]; /* 0x04 */
} MpvBlkTbl;

/* Chroma and luma offsets of a macroblock in its picture. */
typedef struct MpvMbPos {
	s32 c; /* 0x0 */
	s32 y; /* 0x4 */
} MpvMbPos;

typedef struct MpvDec {
	s8 blkst[6]; /* 0x00 (coefficient decoder result of each block) */
	u8 unk6[0x18 - 0x6];
	s32 dctcnt0; /* 0x18 (first MPV_GetDctCnt output) */
	s32 dctcnt1; /* 0x1C (second MPV_GetDctCnt output) */
	u8 unk20[0x28 - 0x20];
	s32 cbp;     /* 0x28 (coded block pattern, first block in bit 31) */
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
	MpvBs bs;      /* 0x00 (slice data bit reader) */
	void* tbl[12]; /* 0x10 (decoder tables and work areas) */
	u8* clip;      /* 0x40 (clip table of the handle) */
	MpvBlk blk;    /* 0x44 */
	MpvDec dec;    /* 0x78 */
	u8 unkC4[0xCC - 0xC4];
	MpvMc mc; /* 0xCC */
	u8 unkF8[0x110 - 0xF8];
	MpvAdd add;             /* 0x110 */
	MpvBlkTbl idst;         /* 0x120 (intra blocks written to the picture) */
	MpvBlkTbl ibuf;         /* 0x154 (intra blocks written to a work area) */
	s32 stat;               /* 0x188 (MPVLIB_STAT_*) */
	s32 unk18C;             /* 0x18C */
	s32 cond[MPV_COND_NUM]; /* 0x190 (MPV_SetCond values) */
	MpvPicAtr atr;          /* 0x1D0 (attributes of the last picture) */
	MpvErrInf err;          /* 0x220 */
	MpvFrm frm;             /* 0x234 (parameters of the current picture) */
	u8 unk264[0x274 - 0x264];
	s32 aspect;     /* 0x274 (aspect_ratio_information) */
	s32 bitrate;    /* 0x278 (bit_rate, 400 bit/s units) */
	s32 vbvsiz;     /* 0x27C (vbv_buffer_size, 16 kbit units) */
	s32 cpf;        /* 0x280 (constrained_parameters_flag) */
	s32 closedgop;  /* 0x284 (closed_gop, first MPV_GetLinkFlg output) */
	s32 brokenlink; /* 0x288 (broken_link, second MPV_GetLinkFlg output) */
	s32 vbvdelay;   /* 0x28C (vbv_delay, 90 kHz ticks) */
	MpvFn mbfn;     /* 0x290 (selected by the picture size) */
	MpvFn picfn;    /* 0x294 (selected by the picture type) */
	MpvFn fn298;    /* 0x298 */
	MpvFn fn29C;    /* 0x29C */
	MpvFn fn2A0;    /* 0x2A0 */
	MpvFn fn2A4;    /* 0x2A4 */
	MpvFn fn2A8;    /* 0x2A8 */
	MpvFn fn2AC;    /* 0x2AC */
	MpvFn fn2B0;    /* 0x2B0 */
	MpvFn fn2B4;    /* 0x2B4 */
	s32 unk2B8;     /* 0x2B8 */
	s32 qscale;     /* 0x2BC (quantiser_scale of the slice) */
	MpvMv fwd;      /* 0x2C0 (forward motion vector parameters) */
	MpvMv bwd;      /* 0x2E4 (backward motion vector parameters) */
	s32 mbaddr;     /* 0x308 (address of the current macroblock) */
	s32 lastmb;     /* 0x30C (number of macroblocks minus one) */
	s32 mbtype;     /* 0x310 (macroblock type flags) */
	s32 cbp;        /* 0x314 (coded block pattern, see MpvDec.cbp) */
	s32 dcpred[3];  /* 0x318 (DC predictors of Y, Cb and Cr) */
	u8* buf[6];     /* 0x324 */
	u8 unk33C[0x340 - 0x33C];
	u8 buf340[0x80];
	u8 buf3C0[0x80];
	u8 buf440[0x80];
	u8 buf4C0[0x80];
	u8 buf540[0x80];
	u8 buf5C0[0x80];
	u8 buf640[0xC40 - 0x640];
	u8 iqmat[64]; /* 0xC40 (intra quantiser matrix) */
	u8 nqmat[64]; /* 0xC80 (non-intra quantiser matrix) */
	u8 bufCC0[0x12C0 - 0xCC0];
	s32 unk12C0;       /* 0x12C0 */
	s32 unk12C4;       /* 0x12C4 */
	CriChunk ck;       /* 0x12C8 (chunk of the header being decoded) */
	s32 bitofs;        /* 0x12D0 (bit offset left in the first byte of ck) */
	s32 codec;         /* 0x12D4 (MPV_CODEC_*) */
	s32 unk12D8;       /* 0x12D8 */
	s32 unk12DC;       /* 0x12DC */
	s32 unk12E0;       /* 0x12E0 */
	s32 unk12E4;       /* 0x12E4 */
	void* intrafn;     /* 0x12E8 (coefficient decoder of intra blocks) */
	void* interfn;     /* 0x12EC (coefficient decoder of non-intra blocks) */
	s32 unk12F0;       /* 0x12F0 */
	s32 mbcnt;         /* 0x12F4 (macroblocks left before the cond[8] call) */
	void* dctbl_y;     /* 0x12F8 (DC size table of luma) */
	void* dctbl_c;     /* 0x12FC (DC size table of chroma) */
	s32 unk1300;       /* 0x1300 */
	s32 lastsc;        /* 0x1304 (MPV_SC_* of the last decoded header) */
	MpvUsrSj usrsj[4]; /* 0x1308 (user data output per MPV_SC_*) */
	u8* picusr;        /* 0x1338 (picture user data buffer) */
	s32 picusrsiz;     /* 0x133C */
	s32 picusrlen;     /* 0x1340 */
	u8 mbpos[0xCA8];   /* 0x1344 (row and column of each macroblock) */
	u8 unk1FEC[0x2000 - 0x1FEC];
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

/* mpvhdec.c */
s32 MPV_GoNextDelimSj(CriStream* sj);
s32 MPVHDEC_GoNextDelim(u8** ptr, s32* len, s32* nbyte);
s32 MPV_DecodePicAtr(MPV mpv, CriChunk* ck, s32* nbyte);
s32 MPV_DecodePicAtrSj(MPV mpv, CriStream* sj);
void MPV_GetPicUsr(MPV mpv, u8** buf, s32* len);
void MPV_SetPicUsrBuf(MPV mpv, u8* buf, s32 siz);
void MPV_SetUsrSj(MPV mpv, s32 sc, CriStream* sj, MpvUsrFn func, void* obj);
s32 fn_17_183B0(CriStream* sj, s32 id, s32 len);
s32 fn_17_18620(MPV mpv, CriStream* sj);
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
