/*
 * CRI Sofdec MPEG video transfer (SFMPV) for movieD.
 *
 * SFMPV is the video decoder transfer module of a Sofdec handle: it reads
 * the MPEG video stream from its input ring buffer, decodes pictures with
 * the GameCube MPEG video decoder into the frames of the SFMPVF frame pool,
 * derives presentation times from the PTS queue and time codes, skips late
 * pictures, and hands decoded frames to the output side. The SFMPV_*,
 * sfmpv_* and SFD_* function names and the sfmpv_para, sfmpv_work,
 * sfmpv_fps_round, sfmpv_conv_29_97 and sfmpv_conv_59_94 object names are
 * CORROBORATED by the PS2 build symbols and relocations; SFD_tr_vd_mpv
 * VERIFIES the 14 transfer entry points. The GameCube version inlines more
 * than the PS2 build and has no code for the PS2 sfmpv_ChangePicUd,
 * sfmpv_PeekNextPicUd, sfmpv_CopyPicUsrInf, sfmpv_GetVfrmDataFromFrmInf,
 * SFD_LockFrm and SFD_UnlockFrm. The layouts are partial views; field names
 * are inferred from use.
 */
#include "types.h"
#include "cri/sj.h"
#include "cri/sjrbf.h"

#pragma pool_data off

/* Transfer module number of the video decoder (see sftrn.c). */
#define SFMPV_TRNO_VD 2

/* Number of picture frames. */
#define SFMPV_FRM_MAX 16

/* SFLIB_SetErr codes. */
#define SFMPV_ERR_NOTSUP         0xFF000F0D
#define SFMPV_ERR_CREATE         0xFF000F0A
#define SFMPV_ERR_ERRFN          0xFF000F0B
#define SFMPV_ERR_DESTROY        0xFF000F0C
#define SFMPV_ERR_FRMSTAT        0xFF000F0E
#define SFMPV_ERR_FRMINF         0xFF000F0F
#define SFMPV_ERR_PARA           0xFF000F15
#define SFMPV_ERR_REPROC         0xFF000F1B
#define SFMPV_ERR_DEC            0xFF000F06
#define SFMPV_ERR_SKIP           0xFF000F07
#define SFMPV_ERR_INIT           0xFF000F01
#define SFMPV_ERR_MPVCOND        0xFF000F12
#define SFMPV_ERR_INITWORK       0xFF000F13
#define SFMPV_ERR_FATAL          0xFF000F1A
#define SFMPV_ERR_DECHD          0xFF000F04
#define SFMPV_ERR_PICATR         0xFF000F05
#define SFMPV_ERR_FPS            0xFF000F16
#define SFMPV_ERR_BUFSIZ         0xFF000F17
#define SFMPV_ERR_VIBUFSIZ       0xFF000F1C
#define SFMPV_ERR_SETMPVCOND     0xFF000181
#define SFMPV_ERR_GETNUMFRM      0xFF000182
#define SFMPV_ERR_ISNEXTFRMREADY 0xFF000183
#define SFMPV_ERR_SETVIDEOUSRSJ  0xFF000184
#define SFMPV_ERR_SETPICUSRBUF   0xFF000185

/* SFSET conditions. */
#define SFMPV_COND_PTYPE_I  2  /* decode I pictures */
#define SFMPV_COND_PTYPE_P  3  /* decode P pictures */
#define SFMPV_COND_PTYPE_B  4  /* decode B pictures */
#define SFMPV_COND_VPLAY    5  /* video stream present */
#define SFMPV_COND_APLAY    6  /* audio stream present */
#define SFMPV_COND_EMPTYB   7  /* keep empty B pictures */
#define SFMPV_COND_MAXLATE  38 /* late pictures skipped in a row */
#define SFMPV_COND_SKIPOFF  39 /* never skip pictures */
#define SFMPV_COND_DTIMENUM 42 /* allowed delay, numerator */
#define SFMPV_COND_DTIMEDEN 43 /* allowed delay, denominator */
#define SFMPV_COND_NOSKIP   47 /* skip every picture */
#define SFMPV_COND_PREPFRM  23 /* frames to decode before playing */
#define SFMPV_COND_Y16      28 /* output Y in 16..235 */
#define SFMPV_COND_SEEKHD   48 /* reprocess the sequence header when seeking */
#define SFMPV_COND_REFORMTC 52 /* rebuild the time codes */
#define SFMPV_COND_TCERRLIM 53 /* time code jump that counts as an error, in pictures */
#define SFMPV_COND_VBVCHK   60 /* limit the VBV size to the ring buffer */

/* MPV decoder conditions (see SFD_SetMpvCond). */
#define SFMPV_MPVCOND_Y16 5

/* Number of MPV decoder handles. */
#define SFMPV_HN_MAX 8

/* MPV decoder handle size and limit checked by sfmpv_ChkFatal. */
#define SFMPV_MPV_HNSIZ 0x204
#define SFMPV_MPV_HNMAX 0x204

/* Size of the MPV decoder picture attributes. */
#define SFMPV_PICATR_SIZ 0x50

/* MPV decoder results. */
#define SFMPV_MPVERR_WORK     0xFF02FF05 /* work area too small */
#define SFMPV_MPVSTAT_VBVFULL 0x0002FFFF

/* Start time that is not fixed yet. */
#define SFMPV_TIME_NONE 0x7FFEFFFF

#define SFMPV_ALIGN16(n) (((n) + 15) / 16 * 16)
#define SFMPV_ALIGN32(p) ((void*)(((u32)(p) + 31) & ~31))
#define SFMPV_YPITCH(w)  ((SFMPV_ALIGN16(w) + 31) / 32 * 32)
#define SFMPV_CPITCH(w)  ((SFMPV_ALIGN16(w) / 2 + 31) / 32 * 32)
#define SFMPV_FRMSIZ(w, h)                                                                         \
	(SFMPV_ALIGN16(h) * SFMPV_YPITCH(w) + (SFMPV_ALIGN16(h) / 2 * SFMPV_CPITCH(w) * 2 + 0x20))

/* Picture coding types. */
#define SFMPV_PTYPE_I 1
#define SFMPV_PTYPE_P 2
#define SFMPV_PTYPE_B 3

/* Delimiter kinds of the MPEG video stream (bit flags). */
#define SFMPV_DLM_SLICE  0x02 /* picture data */
#define SFMPV_DLM_PIC    0x04 /* picture header */
#define SFMPV_DLM_GOP    0x08 /* group of pictures header */
#define SFMPV_DLM_SEQ    0x40 /* sequence header */
#define SFMPV_DLM_SEQEND 0x80 /* sequence end code */
#define SFMPV_DLM_UNIT   (SFMPV_DLM_SEQEND | SFMPV_DLM_SEQ | SFMPV_DLM_GOP | SFMPV_DLM_PIC)
#define SFMPV_DLM_ANY    (SFMPV_DLM_UNIT | SFMPV_DLM_SLICE)

/* Picture count to PTS scale: pts = nfrm * SFMPV_PTS_UNIT / SFTIM_prate[i]. */
#define SFMPV_PTS_UNIT 22500000

/* Frame rate that the decoder does not know. */
#define SFMPV_FPS_UNKNOWN 0x0002FFFF

typedef struct SfdObj SfdObj;

/* Timer sum (see sftmr.c), 0x20 bytes. */
typedef struct SfmpvTsum {
	s64 sum; /* 0x00 */
	s64 min; /* 0x08 */
	s64 max; /* 0x10 */
	s32 cnt; /* 0x18 */
} SfmpvTsum;

/* MPEG video decoder handle (see the GameCube MPV decoder). */
typedef struct MpvObj* MPV;

/* MPEG video decoder parameters (0x24 bytes, see mwsfcre.c). */
typedef struct SfmpvMpvPrm {
	s32 unk0;   /* 0x00 */
	s32 unk4;   /* 0x04 */
	s32 unk8;   /* 0x08 */
	s32 unkC;   /* 0x0C */
	void* buf;  /* 0x10 (frame buffer area, or NULL) */
	s32 unk14;  /* 0x14 */
	s32 unk18;  /* 0x18 */
	s32 nfrm;   /* 0x1C */
	void* rbuf; /* 0x20 (reference buffer area, or NULL) */
} SfmpvMpvPrm;

/* Video transfer parameters set by SFD_SetMpvPara (0x70 bytes). */
typedef struct SfmpvPara {
	s32 unk0;                 /* 0x00 */
	void* buf[SFMPV_FRM_MAX]; /* 0x04 (frame buffers) */
	void* rfb[2];             /* 0x44 (reference frame buffers) */
	SfmpvMpvPrm prm;          /* 0x4C */
} SfmpvPara;

/* Picture attributes (0x50 bytes, all -1 when unknown). */
typedef struct SfmpvPicAtr {
	s32 width;    /* 0x00 */
	s32 height;   /* 0x04 */
	s32 unk8;     /* 0x08 */
	s32 unkC;     /* 0x0C */
	s32 frate;    /* 0x10 (index into SFTIM_prate) */
	s32 tref;     /* 0x14 (temporal reference) */
	s32 ptype;    /* 0x18 (picture coding type) */
	s32 drop;     /* 0x1C (drop-frame time code) */
	s32 hour;     /* 0x20 */
	s32 min;      /* 0x24 */
	s32 sec;      /* 0x28 */
	s32 frm;      /* 0x2C */
	s32 seqid;    /* 0x30 (changes with each sequence) */
	s32 unk34[7]; /* 0x34 */
} SfmpvPicAtr;

/* Picture user data of a frame. */
typedef struct SfmpvPicUsrBuf {
	void* buf; /* 0x0 */
	s32 size;  /* 0x4 */
} SfmpvPicUsrBuf;

/* Picture user data of the frames (0x94 bytes). */
typedef struct SfmpvPicUsr {
	u8* buf;                           /* 0x00 */
	s32 nfrm;                          /* 0x04 */
	s32 size;                          /* 0x08 (bytes per frame) */
	u8* cur;                           /* 0x0C (user data of the next picture) */
	s32 len;                           /* 0x10 */
	SfmpvPicUsrBuf frm[SFMPV_FRM_MAX]; /* 0x14 */
} SfmpvPicUsr;

/* Picture planes (0x10 bytes). */
typedef struct SfmpvPlane {
	u8* cb;     /* 0x0 */
	u8* cr;     /* 0x4 */
	u8* y;      /* 0x8 */
	s16 cpitch; /* 0xC */
	s16 ypitch; /* 0xE */
} SfmpvPlane;

/* Picture frame (0x78 bytes, see sfmpvf.c). */
typedef struct SfmpvFrm {
	s32 stat;            /* 0x00 */
	void* buf;           /* 0x04 */
	s32 time;            /* 0x08 */
	s32 tunit;           /* 0x0C */
	s32 unk10;           /* 0x10 */
	s32 unk14;           /* 0x14 */
	s32 unk18;           /* 0x18 */
	s32 unk1C;           /* 0x1C */
	s32 unk20;           /* 0x20 */
	SfmpvPicUsrBuf* usr; /* 0x24 */
	SfmpvPicAtr atr;     /* 0x28 */
} SfmpvFrm;

/* Entry of the PTS queue (see SfptsEnt in sfpts.c). */
typedef struct SfptsEnt {
	s32 pts; /* 0x0 (negative: none) */
	u32 adr; /* 0x4 */
	u32 len; /* 0x8 */
} SfptsEnt;

/* PTS complement state (0x18 bytes). */
typedef struct SfmpvCpts {
	s32 tref;     /* 0x00 (temporal reference of the PTS picture) */
	s32 ncomp;    /* 0x04 (pictures of the earlier sequences) */
	s32 maxdiff;  /* 0x08 */
	SfptsEnt ent; /* 0x0C (last PTS entry) */
} SfmpvCpts;

/* Video transfer work of a handle (at 0x1EC0 of the handle). */
typedef struct SfmpvWork {
	MPV mpv;                     /* 0x000 */
	SfmpvMpvPrm prm;             /* 0x004 */
	void* rfb[2];                /* 0x028 */
	void* buf[SFMPV_FRM_MAX];    /* 0x030 */
	SfmpvFrm* drawfrm;           /* 0x070 */
	s32 defect;                  /* 0x074 (decode state after an error) */
	s32 hdmask;                  /* 0x078 (delimiters that start a new header) */
	s32 termdec;                 /* 0x07C */
	s32 gopstat;                 /* 0x080 */
	s32 nlate;                   /* 0x084 (consecutive late skips) */
	s32 concatcnt;               /* 0x088 */
	SfmpvPicAtr atr;             /* 0x08C */
	s32 seqid;                   /* 0x0DC (sequence of the last header) */
	s32 newseq;                  /* 0x0E0 (header started a new sequence) */
	s32 vbvsiz;                  /* 0x0E4 */
	SfmpvCpts cpts;              /* 0x0E8 */
	s32 refno[2];                /* 0x100 */
	SfmpvPlane plane[2];         /* 0x108 */
	SfmpvFrm* reffrm[2];         /* 0x128 (reference frames) */
	SfmpvFrm* fldfrm;            /* 0x130 (frame waiting for its second field) */
	s32 nfrm;                    /* 0x134 */
	SfmpvFrm frm[SFMPV_FRM_MAX]; /* 0x138 */
	SfmpvPicUsr usr;             /* 0x8B8 */
} SfmpvWork;

/* Ring buffer data (see SfbufRingInf in sfbuf.c). */
typedef struct SfmpvRingInf {
	CriChunk ck[2]; /* 0x00 */
	s32 unk10;      /* 0x10 */
	s32 unk14;      /* 0x14 */
	s32 unk18;      /* 0x18 */
} SfmpvRingInf;

/* Picture decoded by the MPEG video decoder. */
typedef struct SfmpvMpvFrm {
	SfmpvPlane ref[2]; /* 0x00 (reference pictures) */
	void* buf;         /* 0x20 (output frame buffer) */
	SfmpvPicAtr* atr;  /* 0x24 */
	s32 unk28;         /* 0x28 */
	s32 unk2C;         /* 0x2C */
	u8 unk30[0x10];
} SfmpvMpvFrm;

/* Frame information handed to the output side (0x58 bytes). */
typedef struct SfmpvFrmInf {
	s32 unk0[0x16];
} SfmpvFrmInf;

/* Output record of the frame being drawn. */
typedef struct SfmpvVfrm {
	s32 stat;        /* 0x00 */
	SfmpvFrmInf inf; /* 0x04 */
} SfmpvVfrm;

/* Ring buffer of a handle (partial, see sfbuf.c), 0x74 bytes. */
typedef struct SfmpvBuf {
	u8 unk0[0x10];
	SfmpvVfrm* vfrm; /* 0x10 */
	u8 unk14[0x60];
} SfmpvBuf;

/* Transfer module state (partial, see sfply.c), 0x44 bytes. */
typedef struct SfmpvTrn {
	u8 unk0[0x8];
	SfmpvWork* wk; /* 0x08 */
	u8 unkC[0x4];
	s32 ibuf; /* 0x10 */
	s32 obuf; /* 0x14 */
	u8 unk18[0x8];
	s32 seekpos; /* 0x20 */
	u8 unk24[0x20];
} SfmpvTrn;

/* Time code (see SftimTcode in sftim.c). */
typedef struct SfmpvTcode {
	s32 prate; /* 0x00 */
	s32 drop;  /* 0x04 */
	s32 hour;  /* 0x08 */
	s32 min;   /* 0x0C */
	s32 sec;   /* 0x10 */
	s32 frm;   /* 0x14 */
	s32 fld;   /* 0x18 */
} SfmpvTcode;

/* Time code with its time (see SftimTtu in sftim.c), 0x28 bytes. */
typedef struct SfmpvTtu {
	s32 valid;     /* 0x00 */
	SfmpvTcode tc; /* 0x04 */
	s32 time;      /* 0x20 */
	s32 tunit;     /* 0x24 */
} SfmpvTtu;

/* MPEG video header information of the stream (see sfsee.c). */
typedef struct SfmpvHd {
	s32 valid;     /* 0x000 */
	s32 unk4;      /* 0x004 (frame rate times 50) */
	s32 unk8;      /* 0x008 (frame rate known) */
	SfmpvTtu ttu;  /* 0x00C */
	u8 shc[0x200]; /* 0x034 (sequence header) */
	s32 shclen;    /* 0x234 */
} SfmpvHd;

/* Stream analysis information (partial, see sfsee.c). */
typedef struct SfmpvSeeInf {
	u8 unk0[0xAC4];
	SfmpvHd mpvhd; /* 0xAC4 */
} SfmpvSeeInf;

/* Stream information (partial, see SfdCreInf in sfcre.c). */
typedef struct SfmpvCreInf {
	u8 unk0[0xC];
	const void* adx; /* 0x0C (ADX transfer entry) */
} SfmpvCreInf;

/* Movie information of a handle (0x24 bytes). */
typedef struct SfmpvMvInf {
	s32 width;   /* 0x00 */
	s32 height;  /* 0x04 */
	s32 unk8;    /* 0x08 */
	s32 unkC;    /* 0x0C */
	s32 fps;     /* 0x10 */
	s32 frate;   /* 0x14 (index into SFTIM_prate) */
	s32 unk18;   /* 0x18 */
	s32 unk1C;   /* 0x1C */
	s32 bitrate; /* 0x20 */
} SfmpvMvInf;

/* Drop-frame time code conversion (frames per unit). */
typedef struct SfmpvConv {
	s32 nhour;  /* 0x00 */
	s32 n10min; /* 0x04 */
	s32 nmin0;  /* 0x08 (first minute of ten) */
	s32 nmin;   /* 0x0C */
	s32 nsec0;  /* 0x10 (first second of a minute) */
	s32 nsec;   /* 0x14 */
	s32 m10;    /* 0x18 */
	s32 drop;   /* 0x1C (frames dropped each minute) */
} SfmpvConv;

typedef s32 (*SfmpvIsSkipFn)(SfdObj* sfd, s32 ptype, s32 time, s32 tunit);

/* Time state of a handle (partial, see SftimHn in sftim.c), 0x480 bytes. */
typedef struct SfmpvTim {
	u8 unk0[0x18];
	SfmpvIsSkipFn isskipfn; /* 0x018 */
	SfmpvTtu hdttu;         /* 0x01C (from the stream header) */
	SfmpvTtu lastttu;       /* 0x044 (last decoded picture) */
	SfmpvTtu seekttu;       /* 0x06C (end of the seek range) */
	SfmpvTtu decttu;        /* 0x094 (picture being decoded) */
	SfmpvTtu skipttu;       /* 0x0BC */
	SfmpvTtu startttu;      /* 0x0E4 (first decoded picture) */
	u8 unk10C[0x114 - 0x10C];
	s32 ptsofs; /* 0x114 (PTS of the first picture) */
	u8 unk118[0x120 - 0x118];
	s32 unk120; /* 0x120 */
	u8 unk124[0x1AC - 0x124];
	s32 totsmpl; /* 0x1AC (audio samples of the concatenated streams) */
	u8 unk1B0[0x238 - 0x1B0];
	s32 vtermtime;  /* 0x238 */
	s32 vtermtunit; /* 0x23C */
	s32 maxtime;    /* 0x240 */
	s32 maxtunit;   /* 0x244 */
	u8 unk248[0x480 - 0x248];
} SfmpvTim;

/* Sofdec handle (partial). */
struct SfdObj {
	SfmpvCreInf* creinf; /* 0x0000 */
	u8 unk4[0x28 - 0x4];
	s32 unk28; /* 0x0028 */
	s32 nfrm;  /* 0x002C */
	u8 unk30[0x38 - 0x30];
	s32 unk38; /* 0x0038 */
	u8 unk3C[0x78 - 0x3C];
	s32 unk78; /* 0x0078 */
	u8 unk7C[0xF4 - 0x7C];
	s32 unkF4; /* 0x00F4 */
	u8 unkF8[0x90C - 0xF8];
	SfmpvMvInf mvinf; /* 0x090C */
	u8 unk930[0x94C - 0x930];
	s32 unk94C; /* 0x094C */
	u8 unk950[0x954 - 0x950];
	s32 unk954;  /* 0x0954 */
	s32 unk958;  /* 0x0958 */
	s32 nemptyb; /* 0x095C (empty B pictures) */
	s32 unk960;  /* 0x0960 */
	u8 unk964[0x96C - 0x964];
	s32 unk96C; /* 0x096C (waiting for more data) */
	s32 frmerr; /* 0x0970 */
	u8 unk974[0x998 - 0x974];
	s32 unk998;    /* 0x0998 */
	s32 unk99C;    /* 0x099C */
	s32 cond[100]; /* 0x09A0 */
	u8 unkB30[0xCC0 - 0xB30];
	SfmpvTim tim; /* 0x0CC0 */
	u8 unk1140[0x10];
	SfmpvBuf buf[8]; /* 0x1150 */
	u8 unk14F0[0x1AA0 - 0x14F0];
	SfmpvTrn trn[9]; /* 0x1AA0 */
	u8 unk1D04[0x1EC0 - 0x1D04];
	SfmpvWork mpvwk; /* 0x1EC0 */
	u8 unk280C[0x2908 - 0x1EC0 - sizeof(SfmpvWork)];
	SfmpvSeeInf* seeinf; /* 0x2908 */
	s32 seektime;        /* 0x290C */
	s32 seektime2;       /* 0x2910 */
	s32 seektunit;       /* 0x2914 */
	SfmpvTsum tsum[5];   /* 0x2918 */
};

#define SFMPV_WK(sfd) ((sfd)->trn[SFMPV_TRNO_VD].wk)

/* Transfer module interface (see SfdTrIf in sfadxt.c). */
typedef struct SfmpvTrIf {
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
	s32 (*getread)(SfdObj* sfd, SfmpvFrmInf** inf);
	s32 (*addread)(SfdObj* sfd, SfmpvFrmInf* inf);
	s32 (*seek)(SfdObj* sfd);
} SfmpvTrIf;

void* memcpy(void* dst, const void* src, u32 n);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);
void SFLIB_LockCs(void* cs);
void SFLIB_UnlockCs(void* cs);
s32 SFSET_GetCond(SfdObj* sfd, s32 cond);
void UTY_MemsetDword(void* dst, s32 val, s32 n);
s32 SFMPVF_GetNumFrm(SfdObj* sfd);
SfmpvFrm* SFMPVF_HoldFrm(SfdObj* sfd, s32* last);
void SFMPVF_EndDrawFrm(SfmpvFrm* frm);
SfmpvFrm* SFMPVF_AllocFrm(SfdObj* sfd);
void SFMPVF_FreeFrm(SfmpvFrm* frm);
void SFMPVF_StbyFrm(SfmpvFrm* frm);
void SFMPVF_RefStbyFrm(SfmpvFrm* frm);
void SFMPVF_EndRefFrm(SfmpvFrm* frm);
void SFMPVF_SetGopStat(SfdObj* sfd, s32 stat);
s32 SFBUF_RingGetRead(SfdObj* sfd, s32 idx, SfmpvRingInf* rinf);
s32 SFBUF_RingAddRead(SfdObj* sfd, s32 idx, s32 nbyte);
void SFBUF_AddRtotSj(SfdObj* sfd, s32 idx, s32 nbyte);
void SFPLY_AddDecPic(SfdObj* sfd, s32 n, s32 ptype);
void SFPLY_AddSkipPic(SfdObj* sfd, s32 n, s32 ptype);
void SFTIM_Tc2Time(SfmpvTcode* tc, s32* time, s32* tunit);
void SFTIM_UpdateItime(SfmpvTim* tim, s32 time);
s32 SFTIM_GetNextItime(SfmpvTim* tim, s32 time);
s32 SFTIM_GetSpeed(SfdObj* sfd);
s32 SFTIM_GetTime(SfdObj* sfd, s32* time, s32* tunit);
void SFTMR_AddTsum(SfmpvTsum* ts, s64 tmr);
s64 UTY_GetTmr(void);
s32 UTY_CmpTime(s32 time1, s32 tunit1, s32 time2, s32 tunit2);
u8* MPV_SearchDelim(u8* data, s32 len, s32 kind);
void* memset(void* dst, s32 val, u32 n);
void SFSET_SetCond(SfdObj* sfd, s32 cond, s32 val);
s32 SFHDS_GetColType(SfdObj* sfd);
s32 SFTRN_IsSetup(SfdObj* sfd, s32 trno);
s32 SFMPVF_GetNumFrm(SfdObj* sfd);
s32 SFMPVF_IsNextFrmReady(SfdObj* sfd);
s32 SFMPVF_IsTermDec(SfdObj* sfd);
s32 SFBUF_GetPrepFlg(SfdObj* sfd, s32 idx);
void SFBUF_SetPrepFlg(SfdObj* sfd, s32 idx, s32 flg);
s32 SFBUF_GetTermFlg(SfdObj* sfd, s32 idx);
void SFBUF_SetTermFlg(SfdObj* sfd, s32 idx, s32 flg);
s32 SFBUF_GetWTot(SfdObj* sfd, s32 idx);
s32 SFBUF_GetRingBufSiz(SfdObj* sfd, s32 idx);
s32 SFBUF_RingGetSj(SfdObj* sfd, s32 idx, SjObj** sj);
void SFBUF_RingGetDlm(SfdObj* sfd, s32 idx, u8** dlmptr, u8** dlmend);
void SFBUF_RingSetDlm(SfdObj* sfd, s32 idx, u8* dlmptr, u8* dlmend);
s32 SFBUF_RingGetDataSiz(SfdObj* sfd, s32 idx);
s32 SFBUF_GetRTot(SfdObj* sfd, s32 idx);
s32 SFCON_IsEndcodeSkip(SfdObj* sfd);
s32 SFCON_IsVideoEndcodeSkip(SfdObj* sfd);
void SFCON_UpdateConcatTime(SfdObj* sfd, s32 time);
s32 SFCON_ReadTotSmplQue(SfdObj* sfd, s32* smpl, s32* rate);
void SFMPVF_TermDec(SfdObj* sfd);
void SFTIM_InitTtu(SfmpvTtu* ttu, s32 time);
s32 SFPTS_ReadPtsQue(SfdObj* sfd, s32 idx, u32 adr, SfptsEnt* ent);
s32 UTY_MulDiv(s32 a, s32 b, s32 c);
s32 UTY_MulDivRound(s32 a, s32 b, s32 c);
void MEM_Copy(void* dst, const void* src, s32 n);
int memcmp(const void* lhs, const void* rhs, u32 count);

extern const s32 SFTIM_prate[9];
extern const u8 SFD_tr_ad_adxt[];

/* GameCube MPEG video decoder (address names). */
MPV MPV_Create(void);                                                    /* create */
s32 MPV_Destroy(MPV mpv);                                                /* destroy */
s32 MPV_SetErrFunc(MPV mpv, void (*fn)(void* obj, s32 code), void* obj); /* set error callback */
s32 MPV_SetCond(MPV mpv, s32 id, s32 val);                               /* set condition */
s32 MPV_DecodePicAtr(MPV mpv, CriChunk* ck, s32* hdsiz);                 /* decode headers */
s32 MPV_DecodeFrmSj(MPV mpv, SjObj* sj, SfmpvMpvFrm* mfrm);              /* decode a picture */
s32 MPV_SkipFrmSj(MPV mpv, SjObj* sj);                                   /* skip a picture */
void MPV_GetLinkFlg(MPV mpv, s32* err, s32* errtype);                    /* get the error state */
void MPV_GetDctCnt(MPV mpv, s32* a, s32* b);
s32 MPV_IsEmptyBpic(s8* addr, s32 size, s32 npix);                  /* is an empty B picture */
s32 MPV_CheckDelim(u8* ptr);                                        /* delimiter kind at ptr */
s32 MPV_Init(s32 nhn, void* work);                                  /* init */
void MPV_Finish(void);                                              /* finish */
void MPV_SetUsrSj(MPV mpv, s32 arg1, s32 arg2, s32 arg3, s32 arg4); /* set user data output */
s32 MPV_GetBitRate(MPV mpv, s32* fps);                              /* get the frame rate */
void MPV_GetVbvBufSiz(MPV mpv, s32* bitrate, s32* unk, s32* vbvsiz);
s32 MPV_DecodePicAtrSj(MPV mpv, SjObj* sj);        /* decode the headers of a stream */
void MPV_SetPicUsrBuf(MPV mpv, u8* buf, s32 size); /* set the user data buffer */
void MPV_GetPicUsr(MPV mpv, u8** buf, s32* len);   /* get the user data length */
s32 MPV_GetPicAtr(MPV mpv, SfmpvPicAtr* atr);      /* get the picture attributes */
u8* MPV_BsearchDelim(u8* end, s32 len, s32 kind);  /* search a delimiter backwards */

s32 sfmpv_IsSkip(SfdObj* sfd, CriChunk* ck);
s32 sfmpv_IsDefect(SfdObj* sfd, s32 ptype);
void sfmpv_UpdateDefect(SfdObj* sfd, SfmpvPicAtr* atr, s32 skip);
s32 sfmpv_IsSeekSkip(SfdObj* sfd);
s32 sfmpv_IsPtypeSkip(SfdObj* sfd, s32 ptype);
s32 sfmpv_IsEmptyBpic(SfdObj* sfd, s32 ptype, CriChunk* ck);
s32 sfmpv_IsLate(SfdObj* sfd, s32 ptype);
void sfmpv_GetDtime(SfdObj* sfd, s32* dnum, s32* dden);
s32 sfmpv_SkipFrm(SfdObj* sfd, SjObj* sj);
void sfmpv_SetSkipTtu(SfdObj* sfd);
s32 sfmpv_DecodeFrm(SfdObj* sfd, SjObj* sj);
s32 sfmpv_SetFrmPara(SfdObj* sfd, SfmpvPicAtr* atr, SfmpvMpvFrm* mfrm, SfmpvFrm** frm);
void sfmpv_SetStartTtu(SfdObj* sfd);
void sfmpv_SetFrmTime(SfdObj* sfd, SfmpvFrm* frm);
void sfmpv_GoDdelim(SfdObj* sfd, s32 arg1, s32 kind);
s32 sfmpv_RingAddRead(SfdObj* sfd, s32 n);
u8* sfmpv_SearchDelim(SfmpvRingInf* rinf, s32 kind, s32* dlm);
s32 sfmpv_CalcDistance(SfmpvRingInf* rinf, u8* ptr);
void SFD_SetMpvPara(SfmpvMpvPrm* prm);
void SFD_SetMpvParaTbl(SfmpvMpvPrm* prm, void** rfb, void** tab);
void SFD_MakeRfbInfo(SfmpvMpvPrm* prm, SfmpvPlane* plane);
void SFD_CalcYccPlane(u8* buf, s32 width, s32 height, SfmpvPlane* plane);
void fn_17_40DB8(SfdObj* sfd, s32 arg1, s32 arg2);
void fn_17_40DB4(SfdObj* sfd);
s32 SFD_SetMpvCond(SfdObj* sfd, s32 id, s32 val);
s32 SFD_GetNumFrm(SfdObj* sfd, s32* nfrm);
s32 SFD_IsNextFrmReady(SfdObj* sfd);
s32 SFD_SetVideoUsrSj(SfdObj* sfd, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
s32 SFD_SetPicUsrBuf(SfdObj* sfd, u8* buf, s32 nfrm, s32 size);
s32 SFMPV_Init(void);
s32 sfmpv_ChkFatal(void);
s32 SFMPV_Finish(void);
s32 SFMPV_ExecServer(SfdObj* sfd);
s32 sfmpv_ExecServerSub(SfdObj* sfd);
void sfmpv_SetCondY16(SfdObj* sfd);
s32 sfmpv_GetTermDst(SfdObj* sfd);
void sfmpv_ChkPrepFlg(SfdObj* sfd);
s32 sfmpv_IsPrepEnd(SfdObj* sfd);
s32 sfmpv_IsPrepFrmEnough(SfdObj* sfd);
s32 sfmpv_IsVbvEnough(SfdObj* sfd);
void sfmpv_FixedStartTtu(SfdObj* sfd);
void sfmpv_ChkTermFlg(SfdObj* sfd);
void sfmpv_SetTermDst(SfdObj* sfd, s32 flg);
s32 sfmpv_DecodeSomePic(SfdObj* sfd);
s32 sfmpv_GetActiveSize(SfdObj* sfd, s32* size, s32* kind);
s32 sfmpv_NeedSafeDlmRefresh(SfmpvRingInf* rinf, s32 dlm, u8* ptr);
s32 sfmpv_CheckViBufSiz(SfdObj* sfd);
u8* sfmpv_BsearchDelim(SfmpvRingInf* rinf, s32 kind, s32* dlm);
s32 sfmpv_DecodeOneUnit(SfdObj* sfd, s32 size, s32 kind, s32* cont);
void sfmpv_PeekChnk(SfdObj* sfd, CriChunk* ck);
void sfmpv_FixedForSeek(SfdObj* sfd);
s32 sfmpv_Concat(SfdObj* sfd, SjObj* sj);
s32 sfmpv_ConcatSub(SfdObj* sfd);
s32 sfmpv_CalcVideoTotTime(SfdObj* sfd);
s32 sfmpv_CalcAudioTotTime(SfdObj* sfd);
void sfmpv_DiscardSec(SfdObj* sfd, CriStream* sj);
void sfmpv_AddRtotSj(SfdObj* sfd, s32 n);
s32 sfmpv_IsTerm(SfdObj* sfd, s32 size, s32 kind);
s32 sfmpv_GetTermSrc(SfdObj* sfd);
s32 sfmpv_ChkMpvErr(SfdObj* sfd, s32 err, s32 rtot, s32 code);
s32 sfmpv_DecodePicAtr(SfdObj* sfd, CriChunk* ck, SjObj* sj, s32 first);
void sfmpv_ReadPtsQue(SfdObj* sfd, SfmpvPicAtr* atr, CriChunk* ck, s32* pts, s32 newseq);
void sfmpv_InitComplementPts(SfmpvCpts* cpts);
s32 sfmpv_ComplementPts(
    SfmpvTim* tim, SfmpvCpts* cpts, SfmpvPicAtr* atr, SfptsEnt* ent, s32 newseq);
s32 sfmpv_Nfrm2Pts(s32 nfrm, s32 rate);
void sfmpv_ReformTc(SfdObj* sfd, SfmpvPicAtr* atr, s32 pts, s32 newseq);
s32 sfmpv_DetectTcErr(SfdObj* sfd, SfmpvPicAtr* atr);
void sfmpv_DoReformTc(SfdObj* sfd, SfmpvPicAtr* atr, s32 pts, s32 newseq);
void sfmpv_Pts2Tc(s32 pts, s32 prate, s32 drop, s32 tref, SfmpvTcode* tc);
void sfmpv_NextTc(SfmpvTcode* tc, s32 prate, s32 drop, SfmpvTcode* next);
void sfmpv_SetHeadTtu(SfdObj* sfd, SfmpvPicAtr* atr);
void sfmpv_SetDecTtu(SfdObj* sfd, SfmpvPicAtr* atr);
void sfmpv_ReadTcode(SfmpvPicAtr* atr, SfmpvTcode* tc);
s32 sfmpv_FirstPicAtr(SfdObj* sfd, MPV mpv, SfmpvPicAtr* atr, CriChunk* ck);
void sfmpv_SetMpvHd(SfdObj* sfd, s32 fps, CriChunk* ck);
void sfmpv_SetMvInf(SfmpvMvInf* mvinf, s32 fps, SfmpvPicAtr* atr, s32 bitrate);
s32 sfmpv_ChkBufSiz(SfdObj* sfd, SfmpvMvInf* mvinf);
s32 sfmpv_IsConcatTimeFix(SfdObj* sfd);
s32 SFMPV_Create(SfdObj* sfd);
s32 sfmpv_InitInf(SfdObj* sfd, SfmpvWork* wk);
s32 sfmpv_CheckMpvPara(void);
void sfmpv_InitFrmObj(SfmpvFrm* frm, void** buf, s32 n);
void sfmpv_InitPicAtr(SfmpvPicAtr* atr);
void sfmpv_InitPicUsr(SfmpvPicUsr* usr);
void sfmpv_ErrFn(void* obj, s32 code);
s32 SFMPV_Destroy(SfdObj* sfd);
s32 sfmpv_DestroySub(MPV mpv);
s32 SFMPV_Standby(SfdObj* sfd);
s32 SFMPV_Start(SfdObj* sfd);
s32 SFMPV_Stop(SfdObj* sfd);
s32 SFMPV_Pause(SfdObj* sfd, s32 sw);
s32 SFMPV_GetWrite(SfdObj* sfd, s32 arg1, s32 arg2);
s32 SFMPV_AddWrite(SfdObj* sfd, s32 arg1, s32 arg2);
s32 SFMPV_GetRead(SfdObj* sfd, SfmpvFrmInf** inf);
void sfmpv_SetFrmInf(SfdObj* sfd, SfmpvFrm* frm, SfmpvFrmInf** inf);
s32 SFMPV_AddRead(SfdObj* sfd, SfmpvFrmInf* inf);
s32 sfmpv_AddReadSub(SfdObj* sfd, SfmpvFrmInf* inf);
s32 SFMPV_Seek(SfdObj* sfd);
s32 sfmpv_ReprocessShc(SfdObj* sfd, SfmpvWork* wk, s32* reproc);
SfmpvHd* sfmpv_GetHd(SfdObj* sfd);

static SfmpvPara sfmpv_para;
static u8 sfmpv_work[0x12020];

/* Transfer module interface of the MPEG video decoder. */
const SfmpvTrIf SFD_tr_vd_mpv = {
	SFMPV_Init,
	SFMPV_Finish,
	SFMPV_ExecServer,
	SFMPV_Create,
	SFMPV_Destroy,
	SFMPV_Standby,
	SFMPV_Start,
	SFMPV_Stop,
	SFMPV_Pause,
	SFMPV_GetWrite,
	SFMPV_AddWrite,
	SFMPV_GetRead,
	SFMPV_AddRead,
	SFMPV_Seek,
};

/* Pictures per second of each SFTIM_prate entry, rounded up. */
static const s32 sfmpv_fps_round[9] = { 0, 24, 24, 25, 30, 30, 50, 60, 60 };

/* Drop-frame time code at 29.97 and 59.94 pictures per second. */
static const SfmpvConv sfmpv_conv_29_97 = { 107892, 17982, 1800, 1798, 28, 30, 10, 2 };
static const SfmpvConv sfmpv_conv_59_94 = { 215784, 35964, 3600, 3596, 56, 60, 10, 4 };

void SFD_SetMpvPara(SfmpvMpvPrm* prm)
{
	sfmpv_para.prm      = *prm;
	sfmpv_para.prm.buf  = SFMPV_ALIGN32(prm->buf);
	sfmpv_para.prm.rbuf = SFMPV_ALIGN32(prm->rbuf);
	memset(sfmpv_para.rfb, 0, sizeof(sfmpv_para.rfb));
	memset(sfmpv_para.buf, 0, sizeof(sfmpv_para.buf));
}

void SFD_SetMpvParaTbl(SfmpvMpvPrm* prm, void** rfb, void** tab)
{
	s32 i;

	sfmpv_para.prm      = *prm;
	sfmpv_para.prm.buf  = NULL;
	sfmpv_para.prm.rbuf = NULL;
	sfmpv_para.rfb[0]   = SFMPV_ALIGN32(rfb[0]);
	sfmpv_para.rfb[1]   = SFMPV_ALIGN32(rfb[1]);
	for (i = 0; i < SFMPV_FRM_MAX; i++) {
		if (i < prm->nfrm) {
			sfmpv_para.buf[i] = SFMPV_ALIGN32(tab[i]);
		} else {
			sfmpv_para.buf[i] = NULL;
		}
	}
}

void SFD_MakeRfbInfo(SfmpvMpvPrm* prm, SfmpvPlane* plane)
{
	plane->ypitch = SFMPV_YPITCH(prm->unk0);
	plane->cpitch = SFMPV_CPITCH(prm->unk0);
	plane->y      = prm->rbuf;
	plane->cb     = plane->y + SFMPV_ALIGN16(prm->unk4) * SFMPV_YPITCH(prm->unk0);
	plane->cr     = plane->cb + SFMPV_ALIGN16(prm->unk4) / 2 * SFMPV_CPITCH(prm->unk0);
}

void SFD_CalcYccPlane(u8* buf, s32 width, s32 height, SfmpvPlane* plane)
{
	s32 w16;
	s32 h16;
	s32 ypitch;
	s32 cpitch;

	w16           = SFMPV_ALIGN16(width);
	ypitch        = (w16 + 31) / 32 * 32;
	plane->ypitch = ypitch;
	cpitch        = (w16 / 2 + 31) / 32 * 32;
	plane->cpitch = cpitch;
	h16           = SFMPV_ALIGN16(height);
	plane->y      = buf;
	plane->cb     = plane->y + h16 * ypitch;
	plane->cr     = plane->cb + h16 / 2 * cpitch;
}

void fn_17_40DB8(SfdObj* sfd, s32 arg1, s32 arg2) { }

void fn_17_40DB4(SfdObj* sfd) { }

s32 SFD_SetMpvCond(SfdObj* sfd, s32 id, s32 val)
{
	MPV mpv;

	if (sfd == NULL) {
		mpv = NULL;
	} else {
		if (SFLIB_CheckHn(sfd) != 0) {
			return SFLIB_SetErr(NULL, SFMPV_ERR_SETMPVCOND);
		}
		mpv = SFMPV_WK(sfd)->mpv;
	}
	if (id == SFMPV_MPVCOND_Y16) {
		val = 0;
	}
	if (MPV_SetCond(mpv, id, val) != 0) {
		return SFLIB_SetErr(sfd, SFMPV_ERR_MPVCOND);
	}
	return 0;
}

s32 SFD_GetNumFrm(SfdObj* sfd, s32* nfrm)
{
	*nfrm = 0;
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFMPV_ERR_GETNUMFRM);
	}
	*nfrm = SFMPVF_GetNumFrm(sfd);
	return 0;
}

s32 SFD_IsNextFrmReady(SfdObj* sfd)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		SFLIB_SetErr(NULL, SFMPV_ERR_ISNEXTFRMREADY);
		return 0;
	}
	return SFMPVF_IsNextFrmReady(sfd);
}

s32 SFD_SetVideoUsrSj(SfdObj* sfd, s32 arg1, s32 arg2, s32 arg3, s32 arg4)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFMPV_ERR_SETVIDEOUSRSJ);
	}
	MPV_SetUsrSj(SFMPV_WK(sfd)->mpv, arg1, arg2, arg3, arg4);
	return 0;
}

s32 SFD_SetPicUsrBuf(SfdObj* sfd, u8* buf, s32 nfrm, s32 size)
{
	SfmpvPicUsr* usr;
	s32 i;

	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFMPV_ERR_SETPICUSRBUF);
	}
	usr      = &SFMPV_WK(sfd)->usr;
	usr->buf = buf;
	if (nfrm < SFMPV_FRM_MAX) {
		usr->nfrm = nfrm;
	} else {
		usr->nfrm = SFMPV_FRM_MAX;
	}
	usr->size = size;
	usr->cur  = buf;
	usr->len  = 0;
	for (i = 0; i < usr->nfrm; i++) {
		usr->frm[i].buf  = buf + size * (i + 1);
		usr->frm[i].size = 0;
	}
	return 0;
}

s32 SFMPV_Init(void)
{
	s32 ret;
	s32 err;

	if (sfmpv_ChkFatal() != 0) {
		for (;;) {
		}
	}
	ret = MPV_Init(SFMPV_HN_MAX, &sfmpv_work);
	if (ret != 0) {
		err = SFMPV_ERR_INIT;
		if (ret == SFMPV_MPVERR_WORK) {
			err = SFMPV_ERR_INITWORK;
		}
		return SFLIB_SetErr(NULL, err);
	}
	memset(&sfmpv_para.prm, 0, sizeof(sfmpv_para.prm));
	memset(sfmpv_para.rfb, 0, sizeof(sfmpv_para.rfb));
	memset(sfmpv_para.buf, 0, sizeof(sfmpv_para.buf));
	sfmpv_para.unk0 = 0;
	return 0;
}

s32 sfmpv_ChkFatal(void)
{
	s32 siz;

	siz = SFMPV_PICATR_SIZ;
	if (siz != sizeof(SfmpvPicAtr)) {
		return SFLIB_SetErr(NULL, SFMPV_ERR_FATAL);
	}
	siz = SFMPV_MPV_HNSIZ;
	if (siz > SFMPV_MPV_HNMAX) {
		return SFLIB_SetErr(NULL, SFMPV_ERR_FATAL);
	}
	return 0;
}

s32 SFMPV_Finish(void)
{
	MPV_Finish();
	return 0;
}

s32 SFMPV_ExecServer(SfdObj* sfd)
{
	return sfmpv_ExecServerSub(sfd);
}

s32 sfmpv_ExecServerSub(SfdObj* sfd)
{
	s32 ret;

	if (SFSET_GetCond(sfd, SFMPV_COND_VPLAY) == 0) {
		return 0;
	}
	if (sfmpv_GetTermDst(sfd) == 1) {
		return 0;
	}
	sfmpv_SetCondY16(sfd);
	ret = sfmpv_DecodeSomePic(sfd);
	sfmpv_ChkPrepFlg(sfd);
	sfmpv_ChkTermFlg(sfd);
	return ret;
}

void sfmpv_SetCondY16(SfdObj* sfd)
{
	if (SFSET_GetCond(sfd, SFMPV_COND_Y16) == 0) {
		return;
	}
	if (SFHDS_GetColType(sfd) == -1) {
		return;
	}
	SFD_SetMpvCond(sfd, SFMPV_MPVCOND_Y16, 0);
}

s32 sfmpv_GetTermDst(SfdObj* sfd)
{
	return SFBUF_GetTermFlg(sfd, sfd->trn[SFMPV_TRNO_VD].obuf);
}

void sfmpv_ChkPrepFlg(SfdObj* sfd)
{
	s32 obuf;
	s32 ibuf;

	obuf = sfd->trn[SFMPV_TRNO_VD].obuf;
	ibuf = sfd->trn[SFMPV_TRNO_VD].ibuf;
	if (SFBUF_GetPrepFlg(sfd, obuf) == 1) {
		return;
	}
	if (SFBUF_GetPrepFlg(sfd, ibuf) != 1) {
		return;
	}
	if (sfmpv_IsPrepEnd(sfd) != 0) {
		SFBUF_SetPrepFlg(sfd, obuf, 1);
		sfmpv_FixedStartTtu(sfd);
	}
}

s32 sfmpv_IsPrepEnd(SfdObj* sfd)
{
	if (SFMPVF_IsTermDec(sfd) != 0) {
		return 1;
	}
	if (sfmpv_IsPrepFrmEnough(sfd) != 0 && sfmpv_IsVbvEnough(sfd) != 0) {
		return 1;
	}
	return 0;
}

s32 sfmpv_IsPrepFrmEnough(SfdObj* sfd)
{
	s32 nfrm;
	s32 n;

	n    = sfd->cond[SFMPV_COND_PREPFRM];
	nfrm = sfd->nfrm;
	if (n == -1) {
		n = nfrm;
	}
	if (nfrm < n) {
		n = nfrm;
	}
	if (SFMPVF_GetNumFrm(sfd) >= n) {
		return 1;
	}
	return 0;
}

s32 sfmpv_IsVbvEnough(SfdObj* sfd)
{
	SfmpvWork* wk;
	MPV mpv;
	s32 stat;
	s32 idx;
	s32 siz;

	wk  = SFMPV_WK(sfd);
	mpv = wk->mpv;
	if (sfmpv_GetTermSrc(sfd) == 1) {
		return 1;
	}
	if (sfd->unk78 != 0 && sfd->unkF4 == 0) {
		return 1;
	}
	MPV_GetBitRate(mpv, &stat);
	if (stat == SFMPV_MPVSTAT_VBVFULL) {
		return 1;
	}
	if (SFBUF_GetWTot(sfd, 1) >= wk->vbvsiz) {
		return 1;
	}
	idx = SFTRN_IsSetup(sfd, 1) == 0;
	siz = SFBUF_GetRingBufSiz(sfd, idx);
	if (SFBUF_GetWTot(sfd, idx) >= siz) {
		return 1;
	}
	return 0;
}

void sfmpv_FixedStartTtu(SfdObj* sfd)
{
	if (sfd->tim.startttu.time != SFMPV_TIME_NONE) {
		sfd->tim.startttu.valid = 1;
	}
}

void sfmpv_ChkTermFlg(SfdObj* sfd)
{
	s32 nfrm;

	nfrm = SFMPVF_GetNumFrm(sfd);
	if (nfrm == -1 || (SFMPVF_IsTermDec(sfd) != 0 && nfrm == 1 && sfd->unk960 != 0)) {
		sfmpv_SetTermDst(sfd, 1);
		if (sfd->unk94C == 0) {
			SFSET_SetCond(sfd, SFMPV_COND_VPLAY, 0);
		}
	}
}

void sfmpv_SetTermDst(SfdObj* sfd, s32 flg)
{
	SFBUF_SetTermFlg(sfd, sfd->trn[SFMPV_TRNO_VD].obuf, flg);
}

s32 sfmpv_DecodeSomePic(SfdObj* sfd)
{
	s32 ret;
	s32 size;
	s32 kind;
	s32 cont;

	do {
		ret = sfmpv_GetActiveSize(sfd, &size, &kind);
		if (ret != 0) {
			break;
		}
		ret = sfmpv_DecodeOneUnit(sfd, size, kind, &cont);
		if (ret != 0) {
			break;
		}
	} while (cont != 0);
	return ret;
}

s32 sfmpv_GetActiveSize(SfdObj* sfd, s32* size, s32* kind)
{
	SfmpvRingInf rinf;
	u8* ptr;
	u8* dlmptr;
	u8* dlmend;
	u8* end;
	s32 ibuf;
	s32 dlm;
	s32 ret;
	s32 n;

	ibuf  = sfd->trn[SFMPV_TRNO_VD].ibuf;
	*size = 0;
	*kind = 0;
	ret   = SFBUF_RingGetRead(sfd, ibuf, &rinf);
	if (ret != 0) {
		return ret;
	}
	if (rinf.ck[0].size == 0) {
		return 0;
	}
	ptr = sfmpv_SearchDelim(&rinf, SFMPV_DLM_ANY, &dlm);
	if (ptr != (u8*)rinf.ck[0].addr) {
		if (ptr != NULL) {
			*size = sfmpv_CalcDistance(&rinf, ptr);
		} else {
			n     = rinf.ck[0].size + (rinf.ck[1].size - 3);
			*size = n < 0 ? 0 : n;
		}
		return 0;
	}
	*kind = dlm;
	*size = 4;
	if (dlm & SFMPV_DLM_SEQEND) {
		return 0;
	}
	SFBUF_RingGetDlm(sfd, ibuf, &dlmptr, &dlmend);
	if (sfmpv_NeedSafeDlmRefresh(&rinf, dlm, dlmptr) != 0) {
		dlmptr = NULL;
		if (rinf.ck[1].size == 0) {
			end = (u8*)rinf.ck[0].addr + rinf.ck[0].size;
		} else {
			end = (u8*)rinf.ck[1].addr + rinf.ck[1].size;
		}
		if (dlmend != end) {
			dlmend = end;
			dlmptr = sfmpv_BsearchDelim(&rinf, SFMPV_DLM_UNIT, &n);
			SFBUF_RingSetDlm(sfd, ibuf, dlmptr, dlmend);
		}
	}
	if (dlmptr == NULL) {
		return sfmpv_CheckViBufSiz(sfd);
	}
	switch (MPV_CheckDelim(dlmptr)) {
		case SFMPV_DLM_GOP:
			if (dlm & SFMPV_DLM_SEQ) {
				ptr = sfmpv_SearchDelim(&rinf, SFMPV_DLM_GOP, &n);
				if (ptr == NULL || ptr == dlmptr) {
					return sfmpv_CheckViBufSiz(sfd);
				}
			}
			break;
		case SFMPV_DLM_PIC:
			if (dlm & (SFMPV_DLM_SEQ | SFMPV_DLM_GOP)) {
				ptr = sfmpv_SearchDelim(&rinf, SFMPV_DLM_PIC, &n);
				if (ptr == NULL || ptr == dlmptr) {
					return sfmpv_CheckViBufSiz(sfd);
				}
			}
			break;
		case SFMPV_DLM_SEQ:
		case SFMPV_DLM_SEQEND:
		default:
			break;
	}
	*size = sfmpv_CalcDistance(&rinf, dlmptr);
	return 0;
}

s32 sfmpv_NeedSafeDlmRefresh(SfmpvRingInf* rinf, s32 dlm, u8* ptr)
{
	u8 buf[4];
	u8* p;
	s32 over;
	s32 n;

	if (ptr == NULL) {
		return 1;
	}
	if (ptr == (u8*)rinf->ck[0].addr) {
		return 1;
	}
	if (ptr >= (u8*)rinf->ck[0].addr && ptr < (u8*)rinf->ck[0].addr + rinf->ck[0].size) {
		over = ptr + 4 - ((u8*)rinf->ck[0].addr + rinf->ck[0].size);
		if (over > 0) {
			if (over > rinf->ck[1].size) {
				return 1;
			}
			memcpy(buf, ptr, 4 - over);
			memcpy(buf + 4 - over, rinf->ck[1].addr, over);
		} else {
			memcpy(buf, ptr, 4);
		}
	} else if (ptr >= (u8*)rinf->ck[1].addr && ptr < (u8*)rinf->ck[1].addr + rinf->ck[1].size) {
		if (ptr + 4 - ((u8*)rinf->ck[1].addr + rinf->ck[1].size) > 0) {
			return 1;
		}
		memcpy(buf, ptr, 4);
	} else {
		return 1;
	}
	switch (MPV_CheckDelim(buf)) {
		case SFMPV_DLM_GOP:
			if (dlm & SFMPV_DLM_SEQ) {
				p = sfmpv_SearchDelim(rinf, SFMPV_DLM_GOP, &n);
				if (p == NULL || p == ptr) {
					return 1;
				}
			}
		case SFMPV_DLM_SEQ:
		case SFMPV_DLM_SEQEND:
			return 0;
		case SFMPV_DLM_PIC:
			if (dlm & (SFMPV_DLM_SEQ | SFMPV_DLM_GOP)) {
				p = sfmpv_SearchDelim(rinf, SFMPV_DLM_PIC, &n);
				if (p == NULL || p == ptr) {
					return 1;
				}
			}
			return 0;
		default:
			return 1;
	}
}

s32 sfmpv_CalcDistance(SfmpvRingInf* rinf, u8* ptr)
{
	if ((u8*)rinf->ck[0].addr <= ptr && ptr < (u8*)rinf->ck[0].addr + rinf->ck[0].size) {
		return ptr - (u8*)rinf->ck[0].addr;
	}
	if ((u8*)rinf->ck[1].addr <= ptr && ptr < (u8*)rinf->ck[1].addr + rinf->ck[1].size) {
		return rinf->ck[0].size + (ptr - (u8*)rinf->ck[1].addr);
	}
	return 0;
}

s32 sfmpv_CheckViBufSiz(SfdObj* sfd)
{
	s32 ibuf;
	s32 siz;

	ibuf = sfd->trn[SFMPV_TRNO_VD].ibuf;
	siz  = SFBUF_GetRingBufSiz(sfd, ibuf);
	if (siz - SFBUF_RingGetDataSiz(sfd, ibuf) < sfd->unk28) {
		return SFLIB_SetErr(sfd, SFMPV_ERR_VIBUFSIZ);
	}
	return 0;
}

u8* sfmpv_SearchDelim(SfmpvRingInf* rinf, s32 kind, s32* dlm)
{
	u8 buf[8];
	u8* ptr;
	u8* p;
	s32 n0;
	s32 n1;
	s32 i;
	s32 d;

	*dlm = 0;
	ptr  = MPV_SearchDelim((u8*)rinf->ck[0].addr, rinf->ck[0].size, kind);
	if (ptr != NULL) {
		*dlm = MPV_CheckDelim(ptr);
		return ptr;
	}
	if (rinf->ck[1].size == 0) {
		return NULL;
	}
	n0 = rinf->ck[0].size < 3 ? rinf->ck[0].size : 3;
	n1 = rinf->ck[1].size < 3 ? rinf->ck[1].size : 3;
	memcpy(buf, (u8*)rinf->ck[0].addr + rinf->ck[0].size - n0, n0);
	memcpy(buf + n0, rinf->ck[1].addr, n1);
	for (p = buf, i = 0; i < n0 + n1 - 3; p++, i++) {
		d = MPV_CheckDelim(p);
		if (d & kind) {
			*dlm = d;
			return (u8*)rinf->ck[0].addr + rinf->ck[0].size - n0 + i;
		}
	}
	ptr = MPV_SearchDelim((u8*)rinf->ck[1].addr, rinf->ck[1].size, kind);
	if (ptr != NULL) {
		*dlm = MPV_CheckDelim(ptr);
		return ptr;
	}
	return NULL;
}

u8* sfmpv_BsearchDelim(SfmpvRingInf* rinf, s32 kind, s32* dlm)
{
	u8 buf[8];
	u8* ptr;
	u8* p;
	s32 n0;
	s32 n1;
	s32 i;
	s32 d;

	*dlm = 0;
	if (rinf->ck[1].size != 0) {
		ptr = MPV_BsearchDelim((u8*)rinf->ck[1].addr + rinf->ck[1].size, rinf->ck[1].size, kind);
		if (ptr != NULL) {
			*dlm = MPV_CheckDelim(ptr);
			return ptr;
		}
		n0 = rinf->ck[0].size < 3 ? rinf->ck[0].size : 3;
		n1 = rinf->ck[1].size < 3 ? rinf->ck[1].size : 3;
		memcpy(buf, (u8*)rinf->ck[0].addr + rinf->ck[0].size - n0, n0);
		memcpy(buf + n0, rinf->ck[1].addr, n1);
		for (p = buf, i = 0; i < n0 + n1 - 3; p++, i++) {
			d = MPV_CheckDelim(p);
			if (d & kind) {
				*dlm = d;
				return (u8*)rinf->ck[0].addr + rinf->ck[0].size - n0 + i;
			}
		}
	}
	ptr = MPV_BsearchDelim((u8*)rinf->ck[0].addr + rinf->ck[0].size, rinf->ck[0].size, kind);
	if (ptr != NULL) {
		*dlm = MPV_CheckDelim(ptr);
		return ptr;
	}
	return NULL;
}

s32 sfmpv_DecodeOneUnit(SfdObj* sfd, s32 size, s32 kind, s32* cont)
{
	SfmpvWork* wk;
	SjObj* sj;
	CriChunk ck;
	s32 ret;

	*cont       = 0;
	wk          = SFMPV_WK(sfd);
	sfd->unk96C = 0;
	if (wk->hdmask != SFMPV_DLM_UNIT) {
		kind &= SFMPV_DLM_UNIT;
	}
	ret = SFBUF_RingGetSj(sfd, sfd->trn[SFMPV_TRNO_VD].ibuf, &sj);
	if (ret != 0) {
		return 0;
	}
	if (kind & (SFMPV_DLM_SEQEND | SFMPV_DLM_SEQ | SFMPV_DLM_GOP)) {
		SFMPVF_SetGopStat(sfd, 1);
	}
	if (kind == SFMPV_DLM_SEQEND) {
		sfmpv_FixedForSeek(sfd);
	}
	if (kind == SFMPV_DLM_SEQEND && SFCON_IsEndcodeSkip(sfd) != 0) {
		if (sfmpv_Concat(sfd, sj) == 0) {
			*cont = 1;
		}
	} else if (kind == SFMPV_DLM_SEQEND && SFCON_IsVideoEndcodeSkip(sfd) != 0) {
		sfmpv_DiscardSec(sfd, (CriStream*)sj);
		*cont = 1;
	} else if (sfmpv_IsTerm(sfd, size, kind) != 0) {
		SFMPVF_TermDec(sfd);
	} else if (size <= 4) {
		sfd->unk96C = 1;
	} else if (kind & (SFMPV_DLM_SEQ | SFMPV_DLM_GOP | SFMPV_DLM_PIC)) {
		sfmpv_PeekChnk(sfd, &ck);
		ret = sfmpv_DecodePicAtr(sfd, &ck, sj, (kind & wk->hdmask) != 0);
		if (ret != 0) {
			return ret;
		}
		if (kind & wk->hdmask) {
			wk->hdmask = SFMPV_DLM_UNIT;
		}
		*cont = 1;
	} else if (kind & SFMPV_DLM_SLICE) {
		if (sfd->tim.unk120 < 0) {
			return 0;
		}
		if (sfmpv_IsSkip(sfd, &ck) != 0) {
			ret = sfmpv_SkipFrm(sfd, sj);
			if (ret == 0) {
				*cont = 1;
			}
		} else {
			ret = sfmpv_DecodeFrm(sfd, sj);
		}
	} else if (kind != SFMPV_DLM_SEQEND) {
		sfmpv_GoDdelim(sfd, size, SFMPV_DLM_UNIT);
		*cont = 1;
	}
	return ret;
}

void sfmpv_PeekChnk(SfdObj* sfd, CriChunk* ck)
{
	SfmpvRingInf rinf;

	if (SFBUF_RingGetRead(sfd, sfd->trn[SFMPV_TRNO_VD].ibuf, &rinf) != 0) {
		ck->addr = NULL;
		ck->size = 0;
		return;
	}
	ck->addr = rinf.ck[0].addr;
	ck->size = rinf.ck[0].size;
}

void sfmpv_FixedForSeek(SfdObj* sfd)
{
	SfmpvTtu* ttu;

	ttu = &sfd->tim.seekttu;
	if (sfd->trn[SFMPV_TRNO_VD].seekpos < 0) {
		sfd->trn[SFMPV_TRNO_VD].seekpos = SFBUF_GetRTot(sfd, sfd->trn[SFMPV_TRNO_VD].ibuf) + 4;
	}
	if (ttu->time < 0) {
		*ttu = sfd->tim.lastttu;
	}
}

s32 sfmpv_Concat(SfdObj* sfd, SjObj* sj)
{
	if (sfmpv_ConcatSub(sfd) == -1) {
		return -1;
	}
	sfmpv_DiscardSec(sfd, (CriStream*)sj);
	return 0;
}

s32 sfmpv_ConcatSub(SfdObj* sfd)
{
	SfmpvWork* wk;
	s32 time;

	wk = SFMPV_WK(sfd);
	if (SFSET_GetCond(sfd, SFMPV_COND_APLAY) == 0) {
		time = sfmpv_CalcVideoTotTime(sfd);
	} else {
		time = sfmpv_CalcAudioTotTime(sfd);
		if (time < 0) {
			return -1;
		}
	}
	if (time > 0) {
		SFCON_UpdateConcatTime(sfd, time);
		wk->concatcnt++;
	}
	SFTIM_InitTtu(&sfd->tim.hdttu, 0x7FFFFFFF);
	SFTIM_InitTtu(&sfd->tim.lastttu, -1);
	wk->hdmask = SFMPV_DLM_SEQ | SFMPV_DLM_SEQEND;
	return 0;
}

s32 sfmpv_CalcVideoTotTime(SfdObj* sfd)
{
	SfmpvTtu* ttu;
	SfmpvTcode tc;
	s32 time;
	s32 tunit;

	ttu = &sfd->tim.lastttu;
	if (sfd->tim.lastttu.valid == 0) {
		return 0;
	}
	tc = ttu->tc;
	tc.fld++;
	SFTIM_Tc2Time(&tc, &time, &tunit);
	return time - sfd->tim.hdttu.time;
}

s32 sfmpv_CalcAudioTotTime(SfdObj* sfd)
{
	s32 smpl;
	s32 rate;
	s32 time;

	if (sfd->creinf->adx != SFD_tr_ad_adxt) {
		smpl = 0;
		rate = 44100;
	} else if (SFCON_ReadTotSmplQue(sfd, &smpl, &rate) == 0) {
		return -1;
	}
	sfd->tim.totsmpl += smpl;
	time = UTY_MulDiv(sfd->tim.totsmpl, sfd->tim.hdttu.tunit, rate) - sfd->tim.unk120;
	if (time < 0) {
		time = 0;
	}
	return time;
}

void sfmpv_DiscardSec(SfdObj* sfd, CriStream* sj)
{
	CriChunk ck;

	for (;;) {
		sj->vtbl->read(sj, 1, 4, &ck);
		if (ck.size != 4 || MPV_CheckDelim((u8*)ck.addr) != SFMPV_DLM_SEQEND) {
			break;
		}
		sj->vtbl->put(sj, 0, &ck);
		sfmpv_AddRtotSj(sfd, 4);
	}
	sj->vtbl->unget(sj, 1, &ck);
}

void sfmpv_AddRtotSj(SfdObj* sfd, s32 n)
{
	SFBUF_AddRtotSj(sfd, sfd->trn[SFMPV_TRNO_VD].ibuf, n);
}

s32 sfmpv_IsTerm(SfdObj* sfd, s32 size, s32 kind)
{
	if (kind == SFMPV_DLM_SEQEND) {
		return 1;
	}
	if (size <= 4 && sfmpv_GetTermSrc(sfd) == 1) {
		return 1;
	}
	return 0;
}

s32 sfmpv_GetTermSrc(SfdObj* sfd)
{
	return SFBUF_GetTermFlg(sfd, sfd->trn[SFMPV_TRNO_VD].ibuf);
}

s32 sfmpv_ChkMpvErr(SfdObj* sfd, s32 err, s32 rtot, s32 code)
{
	switch (err) {
		case 0:
			return 0;
		case -2:
			if (rtot > 0) {
				return 0;
			}
			return SFLIB_SetErr(sfd, -2);
		case -3:
			if (rtot > 0) {
				return 0;
			}
			return SFLIB_SetErr(sfd, -3);
		case -1:
		default:
			return SFLIB_SetErr(sfd, code);
	}
}

s32 sfmpv_DecodePicAtr(SfdObj* sfd, CriChunk* ck, SjObj* sj, s32 first)
{
	SfmpvWork* wk;
	SfmpvPicAtr* atr;
	MPV mpv;
	s32 rtot;
	s32 err;
	s32 ret;
	s32 pts;
	s32 newseq;

	wk  = SFMPV_WK(sfd);
	mpv = wk->mpv;
	atr = &wk->atr;
	MPV_SetPicUsrBuf(mpv, wk->usr.cur, wk->usr.size);
	rtot = fn_80220BF0(sj, 0, 1);
	err  = MPV_DecodePicAtrSj(mpv, sj);
	rtot = fn_80220BF0(sj, 0, 1) - rtot;
	ret  = sfmpv_ChkMpvErr(sfd, err, rtot, SFMPV_ERR_DECHD);
	sfmpv_AddRtotSj(sfd, rtot);
	if (ret != 0) {
		return ret;
	}
	MPV_GetPicUsr(mpv, NULL, &wk->usr.len);
	if (MPV_GetPicAtr(mpv, atr) != 0) {
		return SFLIB_SetErr(sfd, SFMPV_ERR_PICATR);
	}
	if (wk->seqid != atr->seqid) {
		wk->seqid  = atr->seqid;
		wk->newseq = 1;
	} else {
		wk->newseq = 0;
	}
	newseq = wk->newseq;
	sfmpv_ReadPtsQue(sfd, atr, ck, &pts, newseq);
	if (first == 0) {
		return 0;
	}
	sfmpv_ReformTc(sfd, atr, pts, wk->newseq);
	sfmpv_SetHeadTtu(sfd, atr);
	sfmpv_SetDecTtu(sfd, atr);
	return sfmpv_FirstPicAtr(sfd, mpv, atr, ck);
}

void sfmpv_ReadPtsQue(SfdObj* sfd, SfmpvPicAtr* atr, CriChunk* ck, s32* pts, s32 newseq)
{
	SfmpvWork* wk;
	SfptsEnt ent;
	s32 ibuf;
	u8* ptr;

	wk   = SFMPV_WK(sfd);
	ibuf = sfd->trn[SFMPV_TRNO_VD].ibuf;
	*pts = -1;
	ptr  = MPV_SearchDelim((u8*)ck->addr, ck->size, SFMPV_DLM_PIC);
	if (ptr == NULL) {
		return;
	}
	SFPTS_ReadPtsQue(sfd, ibuf, (u32)ptr, &ent);
	if (ent.pts < 0) {
		return;
	}
	*pts = sfmpv_ComplementPts(&sfd->tim, &wk->cpts, atr, &ent, newseq);
}

void sfmpv_InitComplementPts(SfmpvCpts* cpts)
{
	cpts->tref    = 0;
	cpts->ncomp   = 0;
	cpts->maxdiff = 0;
	cpts->ent.pts = -1;
	cpts->ent.adr = 0;
	cpts->ent.len = -1;
}

s32 sfmpv_ComplementPts(SfmpvTim* tim, SfmpvCpts* cpts, SfmpvPicAtr* atr, SfptsEnt* ent, s32 newseq)
{
	s32 tref;
	s32 rate;
	s32 pts;
	s32 diff;

	tref = atr->tref;
	rate = SFTIM_prate[atr->frate];
	if (tim->ptsofs < 0) {
		tim->ptsofs = ent->pts - sfmpv_Nfrm2Pts(tref, rate);
		if (tim->ptsofs < 0) {
			tim->ptsofs = 0;
		}
	}
	pts = ent->pts - tim->ptsofs;
	if (pts < 0) {
		pts = 0;
	}
	if (memcmp(&cpts->ent, ent, 4) != 0) {
		cpts->ent   = *ent;
		cpts->ncomp = 0;
		cpts->tref  = tref;
		if (atr->ptype == SFMPV_PTYPE_B) {
			cpts->maxdiff = 1;
		} else {
			cpts->maxdiff = 0;
		}
	} else {
		if (newseq != 0) {
			cpts->ncomp   = cpts->maxdiff + cpts->ncomp + 1;
			cpts->maxdiff = 0;
			cpts->tref    = 0;
		}
		diff          = tref - cpts->tref;
		cpts->maxdiff = cpts->maxdiff > diff ? cpts->maxdiff : diff;
		pts += sfmpv_Nfrm2Pts(cpts->ncomp + diff, rate);
		if (pts < 0) {
			pts = 0;
		}
	}
	return pts;
}

s32 sfmpv_Nfrm2Pts(s32 nfrm, s32 rate)
{
	return UTY_MulDiv(nfrm, SFMPV_PTS_UNIT, rate);
}

void sfmpv_ReformTc(SfdObj* sfd, SfmpvPicAtr* atr, s32 pts, s32 newseq)
{
	s32 reform;

	reform = SFSET_GetCond(sfd, SFMPV_COND_REFORMTC);
	if (reform == 0) {
		if (pts >= 0 || (newseq != 0 && sfmpv_DetectTcErr(sfd, atr) != 0)) {
			SFSET_SetCond(sfd, SFMPV_COND_REFORMTC, 1);
			reform = 1;
		}
	}
	if (reform == 1) {
		sfmpv_DoReformTc(sfd, atr, pts, newseq);
	}
}

s32 sfmpv_DetectTcErr(SfdObj* sfd, SfmpvPicAtr* atr)
{
	SfmpvTcode tc;
	s32 time;
	s32 last;
	s32 tunit;
	s32 lim;

	if (sfd->tim.lastttu.valid == 0) {
		return 0;
	}
	sfmpv_ReadTcode(atr, &tc);
	SFTIM_Tc2Time(&tc, &time, &tunit);
	SFTIM_Tc2Time(&sfd->tim.lastttu.tc, &last, &tunit);
	lim = tunit * SFSET_GetCond(sfd, SFMPV_COND_TCERRLIM);
	if (time <= last) {
		return 1;
	}
	if (time >= last + lim) {
		return 1;
	}
	return 0;
}

void sfmpv_DoReformTc(SfdObj* sfd, SfmpvPicAtr* atr, s32 pts, s32 newseq)
{
	SfmpvTcode* last;
	SfmpvTcode tc;
	s32 frate;
	s32 drop;
	s32 tref;

	last  = &sfd->tim.lastttu.tc;
	frate = atr->frate;
	drop  = atr->drop;
	tref  = atr->tref;
	if (newseq != 0 && pts >= 0) {
		sfmpv_Pts2Tc(pts, frate, drop, tref, &tc);
		atr->hour = tc.hour;
		atr->min  = tc.min;
		atr->sec  = tc.sec;
		atr->frm  = tc.frm;
		return;
	}
	if (sfd->tim.lastttu.valid == 0) {
		if (sfd->seeinf == NULL) {
			atr->drop = 0;
			atr->hour = 0;
			atr->min  = 0;
			atr->sec  = 0;
			atr->frm  = 0;
		}
	} else if (newseq != 0) {
		sfmpv_NextTc(last, frate, drop, &tc);
		atr->hour = tc.hour;
		atr->min  = tc.min;
		atr->sec  = tc.sec;
		atr->frm  = tc.frm;
	} else {
		atr->hour = last->hour;
		atr->min  = last->min;
		atr->sec  = last->sec;
		atr->frm  = last->frm;
	}
}

void sfmpv_Pts2Tc(s32 pts, s32 prate, s32 drop, s32 tref, SfmpvTcode* tc)
{
	const SfmpvConv* conv;
	s32 rate;
	s32 fps;
	s32 n;
	s32 n10;
	s32 m;
	s32 r;
	s32 hour;
	s32 min;
	s32 sec;
	s32 frm;

	rate = SFTIM_prate[prate];
	fps  = sfmpv_fps_round[prate];
	n    = UTY_MulDivRound(pts, rate, SFMPV_PTS_UNIT) - tref;
	if (n < 0) {
		n = 0;
	}
	if (drop != 0 && (rate == 29970 || rate == 59940)) {
		conv = &sfmpv_conv_59_94;
		if (rate == 29970) {
			conv = &sfmpv_conv_29_97;
		}
		hour = n / conv->nhour;
		n10  = n % conv->nhour % conv->n10min;
		if (n10 < conv->nmin0) {
			m   = 0;
			sec = n10 / conv->nsec;
			frm = n10 % conv->nsec;
		} else {
			m = (n10 - conv->nmin0) / conv->nmin + 1;
			r = (n10 - conv->nmin0) % conv->nmin;
			if (r < conv->nsec0) {
				sec = 0;
				frm = r + conv->drop;
			} else {
				sec = (r - conv->nsec0) / conv->nsec + 1;
				frm = (r - conv->nsec0) % conv->nsec;
			}
		}
		min = m + conv->m10 * (n % conv->nhour / conv->n10min);
	} else {
		hour = n / fps / 60 / 60;
		frm  = n % fps;
		sec  = n / fps % 60;
		min  = n / fps / 60 % 60;
	}
	tc->hour = hour;
	tc->min  = min;
	tc->sec  = sec;
	tc->frm  = frm;
}

void sfmpv_NextTc(SfmpvTcode* tc, s32 prate, s32 drop, SfmpvTcode* next)
{
	s32 fps;
	s32 f;
	s32 s;
	s32 m;
	s32 hour;
	s32 min;
	s32 sec;
	s32 frm;

	fps = sfmpv_fps_round[prate];
	f   = tc->fld + 1;
	f += tc->frm;
	s    = tc->sec + f / fps;
	m    = tc->min + s / 60;
	hour = tc->hour + m / 60;
	min  = m % 60;
	sec  = s % 60;
	frm  = f % fps;
	if (drop != 0 && sec == 0 && min % 10 != 0 && (frm == 0 || frm == 1)) {
		frm = 2;
	}
	next->hour = hour;
	next->min  = min;
	next->sec  = sec;
	next->frm  = frm;
}

void sfmpv_SetHeadTtu(SfdObj* sfd, SfmpvPicAtr* atr)
{
	SfmpvTcode tc;
	s32 time;
	s32 tunit;

	if (sfd->tim.hdttu.valid != 0) {
		return;
	}
	sfmpv_ReadTcode(atr, &tc);
	tc.fld = 0;
	SFTIM_Tc2Time(&tc, &time, &tunit);
	sfd->tim.hdttu.tc    = tc;
	sfd->tim.hdttu.time  = time;
	sfd->tim.hdttu.tunit = tunit;
	sfd->tim.hdttu.valid = 1;
}

void sfmpv_SetDecTtu(SfdObj* sfd, SfmpvPicAtr* atr)
{
	SfmpvTtu* last;
	SfmpvTtu* dec;
	SfmpvTcode tc;
	s32 time;
	s32 tunit;

	last = &sfd->tim.lastttu;
	dec  = &sfd->tim.decttu;
	sfmpv_ReadTcode(atr, &tc);
	SFTIM_Tc2Time(&tc, &time, &tunit);
	dec->tc               = tc;
	dec->time             = time - sfd->tim.hdttu.time;
	dec->tunit            = tunit;
	sfd->tim.decttu.valid = 1;
	if (last->time <= dec->time) {
		*last = *dec;
	}
}

void sfmpv_ReadTcode(SfmpvPicAtr* atr, SfmpvTcode* tc)
{
	tc->prate = atr->frate;
	tc->drop  = atr->drop;
	tc->hour  = atr->hour;
	tc->min   = atr->min;
	tc->sec   = atr->sec;
	tc->frm   = atr->frm;
	tc->fld   = atr->tref;
}

s32 sfmpv_FirstPicAtr(SfdObj* sfd, MPV mpv, SfmpvPicAtr* atr, CriChunk* ck)
{
	SfmpvMvInf* mvinf;
	SfmpvWork* wk;
	s32 fps;
	s32 bitrate;
	s32 unk;
	s32 vbv;
	s32 siz;

	mvinf = &sfd->mvinf;
	wk    = SFMPV_WK(sfd);
	if (sfd->mvinf.fps != 0) {
		return 0;
	}
	if (MPV_GetBitRate(mpv, &fps) != 0) {
		return SFLIB_SetErr(sfd, SFMPV_ERR_FPS);
	}
	MPV_GetVbvBufSiz(mpv, &bitrate, &unk, &vbv);
	if (SFSET_GetCond(sfd, SFMPV_COND_VBVCHK) == 0) {
		wk->vbvsiz = 0;
	} else {
		siz = SFBUF_GetRingBufSiz(sfd, 1);
		if (vbv == -1) {
			vbv = bitrate;
		}
		if (vbv < siz) {
			siz = vbv;
		}
		wk->vbvsiz = siz;
	}
	sfmpv_SetMpvHd(sfd, fps, ck);
	sfmpv_SetMvInf(mvinf, fps, atr, bitrate);
	return sfmpv_ChkBufSiz(sfd, mvinf);
}

void sfmpv_SetMpvHd(SfdObj* sfd, s32 fps, CriChunk* ck)
{
	SfmpvHd* hd;

	hd = sfmpv_GetHd(sfd);
	if (hd == NULL || hd->valid != 0) {
		return;
	}
	hd->shclen = ck->size < (s32)sizeof(hd->shc) ? ck->size : (s32)sizeof(hd->shc);
	MEM_Copy(hd->shc, ck->addr, hd->shclen);
	if (fps == SFMPV_FPS_UNKNOWN) {
		hd->unk4 = 0;
		hd->unk8 = 0;
	} else {
		hd->unk4 = fps * 50;
		hd->unk8 = 1;
	}
	hd->ttu   = sfd->tim.hdttu;
	hd->valid = 1;
}

void sfmpv_SetMvInf(SfmpvMvInf* mvinf, s32 fps, SfmpvPicAtr* atr, s32 bitrate)
{
	mvinf->width   = atr->width;
	mvinf->height  = atr->height;
	mvinf->unk8    = atr->unk8;
	mvinf->unkC    = atr->unkC;
	mvinf->frate   = atr->frate;
	mvinf->fps     = fps;
	mvinf->bitrate = bitrate;
}

s32 sfmpv_ChkBufSiz(SfdObj* sfd, SfmpvMvInf* mvinf)
{
	SfmpvWork* wk;
	SfmpvFrm* frm;
	u8* rbuf;
	s32 nfrm;
	s32 frmsiz;
	s32 maxsiz;
	s32 total;
	s32 siz;
	s32 n;
	s32 i;

	wk     = SFMPV_WK(sfd);
	frm    = wk->frm;
	nfrm   = wk->prm.nfrm;
	frmsiz = SFMPV_FRMSIZ(mvinf->width, mvinf->height);
	maxsiz = SFMPV_FRMSIZ(wk->prm.unk8, wk->prm.unkC);
	if (frmsiz * 2 > maxsiz * 2) {
		return SFLIB_SetErr(sfd, SFMPV_ERR_BUFSIZ);
	}
	rbuf = wk->prm.rbuf;
	if (rbuf == NULL) {
		n = nfrm;
	} else {
		total = nfrm * maxsiz;
		for (n = 0, siz = frmsiz; n < SFMPV_FRM_MAX; n++, siz += frmsiz) {
			if (siz > total) {
				break;
			}
		}
		if (n < nfrm) {
			return SFLIB_SetErr(sfd, SFMPV_ERR_BUFSIZ);
		}
		wk->rfb[0] = wk->prm.buf;
		wk->rfb[1] = (u8*)wk->prm.buf + frmsiz;
		for (i = 0; i < n; i++) {
			wk->buf[i] = rbuf + i * frmsiz;
		}
	}
	SFD_CalcYccPlane(wk->rfb[0], mvinf->width, mvinf->height, &wk->plane[0]);
	SFD_CalcYccPlane(wk->rfb[1], mvinf->width, mvinf->height, &wk->plane[1]);
	if (sfd->unk38 == 3) {
		n        = n < SFMPV_FRM_MAX - 2 ? n : SFMPV_FRM_MAX - 2;
		wk->nfrm = n + 2;
		sfmpv_InitFrmObj(frm, wk->rfb, 2);
		sfmpv_InitFrmObj(frm + 2, wk->buf, n);
		wk->reffrm[0] = SFMPVF_AllocFrm(sfd);
		wk->reffrm[1] = SFMPVF_AllocFrm(sfd);
	} else {
		n        = n < SFMPV_FRM_MAX ? n : SFMPV_FRM_MAX;
		wk->nfrm = n;
		sfmpv_InitFrmObj(frm, wk->buf, n);
	}
	return 0;
}

s32 sfmpv_IsConcatTimeFix(SfdObj* sfd)
{
	return sfd->tim.unk120 >= 0;
}

s32 sfmpv_IsSkip(SfdObj* sfd, CriChunk* ck)
{
	SfmpvWork* wk;
	s32 ptype;
	s32 skip;

	wk = SFMPV_WK(sfd);
	if (SFSET_GetCond(sfd, SFMPV_COND_NOSKIP) == 1) {
		return 1;
	}
	if (SFSET_GetCond(sfd, SFMPV_COND_SKIPOFF) == 1) {
		return 0;
	}
	if (wk->fldfrm != NULL) {
		return 0;
	}
	ptype = wk->atr.ptype;
	if (sfmpv_IsSeekSkip(sfd) != 0) {
		skip = 1;
	} else if (sfmpv_IsPtypeSkip(sfd, ptype) != 0) {
		skip = 1;
	} else if (sfmpv_IsEmptyBpic(sfd, ptype, ck) != 0) {
		skip = 1;
	} else if (sfmpv_IsDefect(sfd, ptype) != 0) {
		skip = 1;
	} else if (sfmpv_IsLate(sfd, ptype) != 0) {
		skip = 1;
	} else {
		skip = 0;
	}
	sfmpv_UpdateDefect(sfd, &wk->atr, skip);
	return skip;
}

s32 sfmpv_IsDefect(SfdObj* sfd, s32 ptype)
{
	s32 ret;

	ret = 0;
	switch (SFMPV_WK(sfd)->defect) {
		case 2:
			if (ptype == SFMPV_PTYPE_P || ptype == SFMPV_PTYPE_B) {
				ret = 1;
			}
			break;
		case 3:
			if (ptype == SFMPV_PTYPE_B) {
				ret = 1;
			}
			break;
		case 4:
			break;
	}
	return ret;
}

void sfmpv_UpdateDefect(SfdObj* sfd, SfmpvPicAtr* atr, s32 skip)
{
	SfmpvWork* wk;
	s32 defect;
	s32 err;
	s32 errtype;

	wk     = SFMPV_WK(sfd);
	defect = wk->defect;
	if (wk->newseq != 0) {
		MPV_GetLinkFlg(wk->mpv, &err, &errtype);
		if (err == 0 && errtype == 1) {
			defect = 2;
		}
		if (err == 1) {
			defect = 5;
		}
	}
	if (skip == 1) {
		if (atr->ptype == SFMPV_PTYPE_I || atr->ptype == SFMPV_PTYPE_P) {
			defect = 2;
		}
	} else if (defect == 2) {
		defect = 3;
	} else if (defect == 3) {
		defect = 5;
	}
	wk->defect = defect;
}

s32 sfmpv_IsSeekSkip(SfdObj* sfd)
{
	SfmpvTtu* ttu;

	ttu = &sfd->tim.decttu;
	if (sfd->seektime2 < 0) {
		return 0;
	}
	if (sfd->tim.startttu.valid != 0) {
		return 0;
	}
	return UTY_CmpTime(sfd->seektime2, sfd->seektunit, ttu->time, ttu->tunit) == 0;
}

s32 sfmpv_IsPtypeSkip(SfdObj* sfd, s32 ptype)
{
	switch (ptype) {
		case SFMPV_PTYPE_I:
			return sfd->cond[SFMPV_COND_PTYPE_I] == 0;
		case SFMPV_PTYPE_P:
			return sfd->cond[SFMPV_COND_PTYPE_P] == 0;
		case SFMPV_PTYPE_B:
			return sfd->cond[SFMPV_COND_PTYPE_B] == 0;
		default:
			return 1;
	}
}

s32 sfmpv_IsEmptyBpic(SfdObj* sfd, s32 ptype, CriChunk* ck)
{
	s32 ret;

	if (ptype != SFMPV_PTYPE_B) {
		return 0;
	}
	if (SFSET_GetCond(sfd, SFMPV_COND_EMPTYB) != 0) {
		return 0;
	}
	ret = MPV_IsEmptyBpic(ck->addr, ck->size, sfd->mvinf.unk8 * sfd->mvinf.unkC);
	if (ret != 0) {
		sfd->nemptyb++;
	}
	return ret;
}

s32 sfmpv_IsLate(SfdObj* sfd, s32 ptype)
{
	SfmpvTim* tim;
	SfmpvWork* wk;
	s32 time;
	s32 tunit;
	s32 now;
	s32 nowunit;
	s32 dnum;
	s32 dden;

	tim = &sfd->tim;
	wk  = SFMPV_WK(sfd);
	if (sfd->tim.startttu.valid == 0) {
		time = 0;
	} else {
		time = tim->unk120 + (tim->decttu.time - tim->startttu.time);
	}
	tunit = tim->decttu.tunit;
	if (tim->isskipfn != NULL) {
		return tim->isskipfn(sfd, ptype, time, tunit);
	}
	if (ptype == SFMPV_PTYPE_I) {
		SFTIM_UpdateItime(tim, time);
	}
	if (ptype == SFMPV_PTYPE_I || ptype == SFMPV_PTYPE_P) {
		time = SFTIM_GetNextItime(tim, time);
	}
	if (SFTIM_GetSpeed(sfd) <= 1000 && wk->nlate >= sfd->cond[SFMPV_COND_MAXLATE]) {
		return 0;
	}
	SFTIM_GetTime(sfd, &now, &nowunit);
	if (now < 0) {
		return 0;
	}
	sfmpv_GetDtime(sfd, &dnum, &dden);
	if (UTY_CmpTime(now, nowunit, time - tunit * dnum / dden, tunit) != 0) {
		return 0;
	}
	wk->nlate++;
	return 1;
}

void sfmpv_GetDtime(SfdObj* sfd, s32* dnum, s32* dden)
{
	*dden = sfd->cond[SFMPV_COND_DTIMEDEN];
	*dnum = sfd->cond[SFMPV_COND_DTIMENUM];
}

s32 sfmpv_SkipFrm(SfdObj* sfd, SjObj* sj)
{
	SfmpvWork* wk;
	MPV mpv;
	s32 ret;
	s32 err;
	s32 rtot;

	wk  = SFMPV_WK(sfd);
	mpv = wk->mpv;
	sfmpv_SetSkipTtu(sfd);
	rtot = fn_80220BF0(sj, 0, 1);
	err  = MPV_SkipFrmSj(mpv, sj);
	rtot = fn_80220BF0(sj, 0, 1) - rtot;
	switch (err) {
		case 0:
			ret = 0;
			break;
		case -2:
			if (rtot > 0) {
				ret = 0;
			} else {
				ret = SFLIB_SetErr(sfd, -2);
			}
			break;
		case -3:
			if (rtot > 0) {
				ret = 0;
			} else {
				ret = SFLIB_SetErr(sfd, -3);
			}
			break;
		case -1:
		default:
			ret = SFLIB_SetErr(sfd, SFMPV_ERR_SKIP);
			break;
	}
	SFBUF_AddRtotSj(sfd, sfd->trn[SFMPV_TRNO_VD].ibuf, rtot);
	if (ret != 0) {
		return ret;
	}
	SFPLY_AddSkipPic(sfd, 1, wk->atr.ptype);
	return 0;
}

void sfmpv_SetSkipTtu(SfdObj* sfd)
{
	if (sfd->tim.decttu.time < sfd->tim.startttu.time) {
		sfd->tim.skipttu = sfd->tim.decttu;
	}
}

s32 sfmpv_DecodeFrm(SfdObj* sfd, SjObj* sj)
{
	SfmpvMpvFrm mfrm;
	SfmpvFrm* frm;
	SfmpvWork* wk;
	SfmpvPicAtr* atr;
	MPV mpv;
	s64 tmr;
	s32 rtot;
	s32 err;
	s32 ret;

	wk  = SFMPV_WK(sfd);
	atr = &wk->atr;
	mpv = wk->mpv;
	if (sfmpv_SetFrmPara(sfd, atr, &mfrm, &frm) != 0) {
		return 0;
	}
	if (wk->usr.len > 0) {
		memcpy(frm->usr->buf, wk->usr.cur, wk->usr.len);
		frm->usr->size = wk->usr.len;
	}
	sfmpv_SetStartTtu(sfd);
	tmr  = UTY_GetTmr();
	rtot = fn_80220BF0(sj, 0, 1);
	err  = MPV_DecodeFrmSj(mpv, sj, &mfrm);
	rtot = fn_80220BF0(sj, 0, 1) - rtot;
	SFTMR_AddTsum(&sfd->tsum[atr->ptype], UTY_GetTmr() - tmr);
	sfd->unk998 += mfrm.unk28;
	sfd->unk99C += mfrm.unk2C;
	switch (err) {
		case 0:
			ret = 0;
			break;
		case -2:
			if (rtot > 0) {
				ret = 0;
			} else {
				ret = SFLIB_SetErr(sfd, -2);
			}
			break;
		case -3:
			if (rtot > 0) {
				ret = 0;
			} else {
				ret = SFLIB_SetErr(sfd, -3);
			}
			break;
		case -1:
		default:
			ret = SFLIB_SetErr(sfd, SFMPV_ERR_DEC);
			break;
	}
	SFBUF_AddRtotSj(sfd, sfd->trn[SFMPV_TRNO_VD].ibuf, rtot);
	if (ret != 0) {
		SFMPVF_FreeFrm(frm);
		return ret;
	}
	if (rtot > 0) {
		SFMPVF_SetGopStat(sfd, 0);
		sfmpv_SetFrmTime(sfd, frm);
		frm->unk18 = wk->concatcnt;
		frm->unk10 = mfrm.unk28;
		frm->unk14 = mfrm.unk2C;
		if (atr->unk34[0] != 3 && wk->fldfrm == NULL) {
			wk->fldfrm = frm;
		} else {
			wk->fldfrm = NULL;
		}
		if (wk->fldfrm == NULL) {
			if (sfd->unk38 == 3 && (atr->ptype == SFMPV_PTYPE_I || atr->ptype == SFMPV_PTYPE_P)) {
				SFMPVF_RefStbyFrm(frm);
			} else {
				SFMPVF_StbyFrm(frm);
			}
			MPV_GetDctCnt(mpv, &sfd->unk954, &sfd->unk958);
			SFPLY_AddDecPic(sfd, 1, atr->ptype);
			wk->nlate = 0;
		}
	} else if (wk->fldfrm == NULL) {
		SFMPVF_FreeFrm(frm);
	}
	return 0;
}

s32 sfmpv_SetFrmPara(SfdObj* sfd, SfmpvPicAtr* atr, SfmpvMpvFrm* mfrm, SfmpvFrm** frm)
{
	SfmpvWork* wk;
	s32 width;
	s32 height;
	s32 ypitch;
	s32 cpitch;
	s32 ysiz;
	s32 csiz;

	wk = SFMPV_WK(sfd);
	if (wk->fldfrm != NULL) {
		*frm = wk->fldfrm;
	} else {
		*frm = SFMPVF_AllocFrm(sfd);
		if (*frm == NULL) {
			sfd->frmerr = 1;
			return -1;
		}
	}
	(*frm)->atr = *atr;
	if (sfd->unk38 == 3) {
		if ((atr->ptype == SFMPV_PTYPE_I || atr->ptype == SFMPV_PTYPE_P) && wk->fldfrm == NULL) {
			SFMPVF_EndRefFrm(wk->reffrm[0]);
			wk->reffrm[0] = wk->reffrm[1];
			wk->reffrm[1] = *frm;
		}
		width               = (atr->width + 15) / 16 * 16;
		height              = (atr->height + 15) / 16 * 16;
		ypitch              = (width + 31) / 32 * 32;
		mfrm->ref[0].ypitch = ypitch;
		cpitch              = (width / 2 + 31) / 32 * 32;
		mfrm->ref[0].cpitch = cpitch;
		ysiz                = height * ypitch;
		csiz                = height / 2 * cpitch;
		mfrm->ref[0].y      = wk->reffrm[0]->buf;
		mfrm->ref[0].cb     = mfrm->ref[0].y + ysiz;
		mfrm->ref[0].cr     = mfrm->ref[0].cb + csiz;
		mfrm->ref[1].ypitch = ypitch;
		mfrm->ref[1].cpitch = cpitch;
		mfrm->ref[1].y      = wk->reffrm[1]->buf;
		mfrm->ref[1].cb     = mfrm->ref[1].y + ysiz;
		mfrm->ref[1].cr     = mfrm->ref[1].cb + csiz;
	} else {
		if (atr->ptype == SFMPV_PTYPE_I || atr->ptype == SFMPV_PTYPE_P) {
			wk->refno[0] ^= 1;
			wk->refno[1] ^= 1;
		}
		mfrm->ref[0] = wk->plane[wk->refno[0]];
		mfrm->ref[1] = wk->plane[wk->refno[1]];
	}
	mfrm->buf   = (*frm)->buf;
	mfrm->atr   = &(*frm)->atr;
	mfrm->unk28 = 0;
	mfrm->unk2C = 0;
	sfd->frmerr = 0;
	return 0;
}

void sfmpv_SetStartTtu(SfdObj* sfd)
{
	SfmpvTtu* ttu;
	SfmpvTtu* dec;
	SfmpvTcode tc;
	s32 time;
	s32 tunit;
	s32 field;

	ttu = &sfd->tim.startttu;
	dec = &sfd->tim.decttu;
	if (sfd->tim.startttu.valid == 0) {
		field = 0;
		tc    = dec->tc;
		switch (SFMPV_WK(sfd)->defect) {
			case 4:
				break;
			case 2:
				field = 1;
				break;
			case 3:
				field = 1;
				break;
		}
		if (field == 0 && sfd->cond[SFMPV_COND_PTYPE_B] != 0) {
			tc.fld = 0;
		}
		SFTIM_Tc2Time(&tc, &time, &tunit);
		ttu->tc    = tc;
		ttu->time  = time - sfd->tim.hdttu.time;
		ttu->tunit = tunit;
		ttu->valid = 1;
	}
}

void sfmpv_SetFrmTime(SfdObj* sfd, SfmpvFrm* frm)
{
	frm->tunit = sfd->tim.decttu.tunit;
	frm->time  = sfd->tim.unk120 + (sfd->tim.decttu.time - sfd->tim.startttu.time);
	frm->unk1C = sfd->tim.decttu.time;
	frm->unk20 = sfd->tim.decttu.time + sfd->tim.unk120;
	if (sfd->tim.maxtime < frm->time) {
		sfd->tim.maxtime  = frm->time;
		sfd->tim.maxtunit = frm->tunit;
	}
}

void sfmpv_GoDdelim(SfdObj* sfd, s32 arg1, s32 kind)
{
	SfmpvRingInf rinf;
	u8* ptr;
	s32 dlm;
	s32 n;

	if (SFBUF_RingGetRead(sfd, sfd->trn[SFMPV_TRNO_VD].ibuf, &rinf) != 0) {
		return;
	}
	if (rinf.ck[0].size == 0) {
		return;
	}
	ptr = sfmpv_SearchDelim(&rinf, kind, &dlm);
	if (ptr == NULL) {
		n = rinf.ck[0].size + rinf.ck[1].size - 3;
		if (n < 0) {
			n = 0;
		}
	} else {
		n = sfmpv_CalcDistance(&rinf, ptr);
	}
	SFBUF_RingAddRead(sfd, sfd->trn[SFMPV_TRNO_VD].ibuf, n);
}

s32 sfmpv_RingAddRead(SfdObj* sfd, s32 n)
{
	s32 err;
	s32 ret;

	err = SFBUF_RingAddRead(sfd, sfd->trn[SFMPV_TRNO_VD].ibuf, n);
	ret = 0;
	if (err != 0) {
		ret = err;
	}
	return ret;
}

s32 SFMPV_Create(SfdObj* sfd)
{
	SfmpvWork* wk;
	MPV mpv;
	s32 ret;

	if (SFSET_GetCond(sfd, SFMPV_COND_VPLAY) == 0) {
		return 0;
	}
	wk            = &sfd->mpvwk;
	SFMPV_WK(sfd) = wk;
	ret           = sfmpv_InitInf(sfd, wk);
	if (ret != 0) {
		return ret;
	}
	mpv = MPV_Create();
	if (mpv == NULL) {
		return SFLIB_SetErr(sfd, SFMPV_ERR_CREATE);
	}
	if (MPV_SetErrFunc(mpv, sfmpv_ErrFn, sfd) != 0) {
		MPV_Destroy(mpv);
		return SFLIB_SetErr(sfd, SFMPV_ERR_ERRFN);
	}
	MPV_SetCond(mpv, 1, SFSET_GetCond(sfd, 0));
	MPV_SetCond(mpv, 2, SFSET_GetCond(sfd, 1));
	MPV_SetCond(mpv, 3, 0);
	MPV_SetCond(mpv, 4, 0);
	MPV_SetCond(mpv, 5, 0);
	MPV_SetCond(mpv, 6, sfd->unk38);
	MPV_SetCond(mpv, 7, 0x7FFFFFFF);
	MPV_SetCond(mpv, 8, 0);
	MPV_SetCond(mpv, 9, 0);
	wk->mpv = mpv;
	return 0;
}

s32 sfmpv_InitInf(SfdObj* sfd, SfmpvWork* wk)
{
	if (sfmpv_CheckMpvPara() != 0) {
		return SFLIB_SetErr(sfd, SFMPV_ERR_PARA);
	}
	wk->prm = sfmpv_para.prm;
	memcpy(wk->rfb, sfmpv_para.rfb, sizeof(wk->rfb));
	memcpy(wk->buf, sfmpv_para.buf, sizeof(wk->buf));
	wk->mpv       = NULL;
	wk->drawfrm   = NULL;
	wk->defect    = 5;
	wk->hdmask    = SFMPV_DLM_SEQ | SFMPV_DLM_SEQEND;
	wk->refno[0]  = 0;
	wk->refno[1]  = 1;
	wk->termdec   = 0;
	wk->gopstat   = 0;
	wk->reffrm[0] = NULL;
	wk->reffrm[1] = NULL;
	wk->fldfrm    = NULL;
	sfmpv_InitFrmObj(wk->frm, wk->buf, SFMPV_FRM_MAX);
	wk->nlate     = 0;
	wk->concatcnt = 0;
	sfmpv_InitPicAtr(&wk->atr);
	wk->seqid  = -1;
	wk->newseq = 0;
	wk->vbvsiz = 0x7FFFFFFF;
	sfmpv_InitComplementPts(&wk->cpts);
	sfmpv_InitPicUsr(&wk->usr);
	wk->frm[0].usr  = &wk->usr.frm[0];
	wk->frm[1].usr  = &wk->usr.frm[1];
	wk->frm[2].usr  = &wk->usr.frm[2];
	wk->frm[3].usr  = &wk->usr.frm[3];
	wk->frm[4].usr  = &wk->usr.frm[4];
	wk->frm[5].usr  = &wk->usr.frm[5];
	wk->frm[6].usr  = &wk->usr.frm[6];
	wk->frm[7].usr  = &wk->usr.frm[7];
	wk->frm[8].usr  = &wk->usr.frm[8];
	wk->frm[9].usr  = &wk->usr.frm[9];
	wk->frm[10].usr = &wk->usr.frm[10];
	wk->frm[11].usr = &wk->usr.frm[11];
	wk->frm[12].usr = &wk->usr.frm[12];
	wk->frm[13].usr = &wk->usr.frm[13];
	wk->frm[14].usr = &wk->usr.frm[14];
	wk->frm[15].usr = &wk->usr.frm[15];
	return 0;
}

s32 sfmpv_CheckMpvPara(void)
{
	SfmpvMpvPrm* prm;
	void** rfb;
	void** buf;
	s32 i;

	prm = &sfmpv_para.prm;
	if (prm->nfrm <= 0 || prm->nfrm > SFMPV_FRM_MAX) {
		return -1;
	}
	if (prm->buf == NULL || prm->rbuf == NULL) {
		rfb = sfmpv_para.rfb;
		if (rfb[0] == NULL) {
			return -1;
		}
		if (rfb[1] == NULL) {
			return -1;
		}
		buf = sfmpv_para.buf;
		for (i = 0; i < prm->nfrm; i++) {
			if (buf[i] == NULL) {
				return -1;
			}
		}
	}
	return 0;
}

void sfmpv_InitFrmObj(SfmpvFrm* frm, void** buf, s32 n)
{
	s32 i;

	for (i = 0; i < n; i++, frm++) {
		frm->stat  = 0;
		frm->buf   = buf[i];
		frm->time  = 0;
		frm->tunit = 1;
		frm->unk10 = 0;
		frm->unk14 = 0;
		frm->unk18 = 0;
		frm->unk1C = 0;
		frm->unk20 = 0;
		sfmpv_InitPicAtr(&frm->atr);
	}
}

void sfmpv_InitPicAtr(SfmpvPicAtr* atr)
{
	UTY_MemsetDword(atr, -1, sizeof(SfmpvPicAtr) / 4);
}

void sfmpv_InitPicUsr(SfmpvPicUsr* usr)
{
	usr->buf          = NULL;
	usr->nfrm         = 0;
	usr->size         = 0;
	usr->cur          = NULL;
	usr->len          = 0;
	usr->frm[0].buf   = NULL;
	usr->frm[0].size  = 0;
	usr->frm[1].buf   = NULL;
	usr->frm[1].size  = 0;
	usr->frm[2].buf   = NULL;
	usr->frm[2].size  = 0;
	usr->frm[3].buf   = NULL;
	usr->frm[3].size  = 0;
	usr->frm[4].buf   = NULL;
	usr->frm[4].size  = 0;
	usr->frm[5].buf   = NULL;
	usr->frm[5].size  = 0;
	usr->frm[6].buf   = NULL;
	usr->frm[6].size  = 0;
	usr->frm[7].buf   = NULL;
	usr->frm[7].size  = 0;
	usr->frm[8].buf   = NULL;
	usr->frm[8].size  = 0;
	usr->frm[9].buf   = NULL;
	usr->frm[9].size  = 0;
	usr->frm[10].buf  = NULL;
	usr->frm[10].size = 0;
	usr->frm[11].buf  = NULL;
	usr->frm[11].size = 0;
	usr->frm[12].buf  = NULL;
	usr->frm[12].size = 0;
	usr->frm[13].buf  = NULL;
	usr->frm[13].size = 0;
	usr->frm[14].buf  = NULL;
	usr->frm[14].size = 0;
	usr->frm[15].buf  = NULL;
	usr->frm[15].size = 0;
}

void sfmpv_ErrFn(void* obj, s32 code)
{
	switch (code) {
		case -3:
		case -2:
		case 0:
			break;
		default:
			SFLIB_SetErr(obj, code);
			break;
	}
}

s32 SFMPV_Destroy(SfdObj* sfd)
{
	SfmpvWork* wk;
	SfmpvPara* para;
	MPV mpv;

	wk   = SFMPV_WK(sfd);
	para = &sfmpv_para;
	mpv  = wk->mpv;
	if (mpv == NULL) {
		return 0;
	}
	para->prm = wk->prm;
	memcpy(para->rfb, wk->rfb, sizeof(para->rfb));
	memcpy(para->buf, wk->buf, sizeof(para->buf));
	if (sfmpv_DestroySub(mpv) != 0) {
		return SFLIB_SetErr(sfd, SFMPV_ERR_DESTROY);
	}
	wk->mpv = NULL;
	return 0;
}

s32 sfmpv_DestroySub(MPV mpv)
{
	return MPV_Destroy(mpv);
}

s32 SFMPV_Standby(SfdObj* sfd)
{
	return 0;
}

s32 SFMPV_Start(SfdObj* sfd)
{
	return 0;
}

s32 SFMPV_Stop(SfdObj* sfd)
{
	if (SFMPV_WK(sfd) == NULL) {
		return 0;
	}
	return 0;
}

s32 SFMPV_Pause(SfdObj* sfd, s32 sw)
{
	return 0;
}

s32 SFMPV_GetWrite(SfdObj* sfd, s32 arg1, s32 arg2)
{
	return SFLIB_SetErr(sfd, SFMPV_ERR_NOTSUP);
}

s32 SFMPV_AddWrite(SfdObj* sfd, s32 arg1, s32 arg2)
{
	return SFLIB_SetErr(sfd, SFMPV_ERR_NOTSUP);
}

s32 SFMPV_GetRead(SfdObj* sfd, SfmpvFrmInf** inf)
{
	SfmpvFrm* frm;
	s32 last;

	if (SFMPVF_GetNumFrm(sfd) == -1) {
		*inf = NULL;
		return 0;
	}
	frm = SFMPVF_HoldFrm(sfd, &last);
	if (frm == NULL) {
		*inf = NULL;
		return 0;
	}
	sfmpv_SetFrmInf(sfd, frm, inf);
	sfd->tim.vtermtime  = (*inf)->unk0[5];
	sfd->tim.vtermtunit = (*inf)->unk0[6];
	return 0;
}

void sfmpv_SetFrmInf(SfdObj* sfd, SfmpvFrm* frm, SfmpvFrmInf** inf)
{
	SfmpvWork* wk;
	SfmpvVfrm* vfrm;

	wk               = SFMPV_WK(sfd);
	vfrm             = sfd->buf[sfd->trn[SFMPV_TRNO_VD].obuf].vfrm;
	*inf             = &vfrm->inf;
	vfrm->stat       = 1;
	wk->drawfrm      = frm;
	(*inf)->unk0[0]  = frm->atr.width;
	(*inf)->unk0[1]  = frm->atr.height;
	(*inf)->unk0[2]  = frm->atr.unk8;
	(*inf)->unk0[3]  = frm->atr.unkC;
	(*inf)->unk0[4]  = frm->atr.ptype;
	(*inf)->unk0[5]  = frm->time;
	(*inf)->unk0[6]  = frm->tunit;
	(*inf)->unk0[7]  = sfd->unk38;
	(*inf)->unk0[8]  = (s32)frm->buf;
	(*inf)->unk0[9]  = frm->unk10;
	(*inf)->unk0[10] = frm->unk14;
	(*inf)->unk0[11] = frm->unk18;
	(*inf)->unk0[12] = frm->unk1C;
	(*inf)->unk0[13] = frm->unk20;
	(*inf)->unk0[14] = (s32)frm->usr;
	(*inf)->unk0[15] = frm->atr.unk34[0];
	(*inf)->unk0[16] = frm->atr.unk34[1];
	(*inf)->unk0[17] = frm->atr.unk34[2];
	(*inf)->unk0[18] = frm->atr.unk34[3];
	(*inf)->unk0[19] = frm->atr.unk34[4];
	(*inf)->unk0[20] = frm->atr.unk34[5];
	(*inf)->unk0[21] = frm->atr.unk34[6];
}

s32 SFMPV_AddRead(SfdObj* sfd, SfmpvFrmInf* inf)
{
	s32 cs;
	s32 ret;

	SFLIB_LockCs(&cs);
	ret = sfmpv_AddReadSub(sfd, inf);
	SFLIB_UnlockCs(&cs);
	return ret;
}

s32 sfmpv_AddReadSub(SfdObj* sfd, SfmpvFrmInf* inf)
{
	SfmpvWork* wk;
	SfmpvVfrm* vfrm;

	wk   = SFMPV_WK(sfd);
	vfrm = sfd->buf[sfd->trn[SFMPV_TRNO_VD].obuf].vfrm;
	if (vfrm->stat != 1) {
		return SFLIB_SetErr(sfd, SFMPV_ERR_FRMSTAT);
	}
	if (&vfrm->inf != inf) {
		return SFLIB_SetErr(sfd, SFMPV_ERR_FRMINF);
	}
	vfrm->stat = 0;
	SFMPVF_EndDrawFrm(wk->drawfrm);
	return 0;
}

s32 SFMPV_Seek(SfdObj* sfd)
{
	SfmpvWork* wk;
	s32 reproc;
	s32 ret;

	reproc = 0;
	wk     = SFMPV_WK(sfd);
	ret    = sfmpv_ReprocessShc(sfd, wk, &reproc);
	if (ret != 0) {
		return ret;
	}
	wk->defect = 2;
	if (reproc == 0 || SFSET_GetCond(sfd, SFMPV_COND_SEEKHD) == 0) {
		wk->hdmask = SFMPV_DLM_SEQ | SFMPV_DLM_SEQEND;
	} else {
		wk->hdmask = SFMPV_DLM_SEQEND | SFMPV_DLM_SEQ | SFMPV_DLM_GOP;
	}
	return 0;
}

s32 sfmpv_ReprocessShc(SfdObj* sfd, SfmpvWork* wk, s32* reproc)
{
	SfmpvHd* hd;
	CriChunk ck;
	s32 hdsiz;
	MPV mpv;

	*reproc = 0;
	hd      = sfmpv_GetHd(sfd);
	if (hd == NULL) {
		return 0;
	}
	if (hd->valid == 0) {
		return 0;
	}
	mpv            = wk->mpv;
	ck.addr        = (s8*)hd->shc;
	sfd->tim.hdttu = hd->ttu;
	ck.size        = hd->shclen;
	if (MPV_DecodePicAtr(mpv, &ck, &hdsiz) != 0) {
		return SFLIB_SetErr(sfd, SFMPV_ERR_REPROC);
	}
	*reproc = 1;
	return 0;
}

SfmpvHd* sfmpv_GetHd(SfdObj* sfd)
{
	SfmpvSeeInf* seeinf;
	SfmpvWork* wk;

	seeinf = sfd->seeinf;
	wk     = SFMPV_WK(sfd);
	if (seeinf == NULL) {
		return NULL;
	}
	if (wk->concatcnt > 0) {
		return NULL;
	}
	return &seeinf->mpvhd;
}
