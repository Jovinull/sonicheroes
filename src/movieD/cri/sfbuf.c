/*
 * CRI Sofdec buffer management (SFBUF) for movieD.
 *
 * A Sofdec handle owns eight buffers: three ring buffers backed by stream
 * joints (system, video and audio input), two video frame buffers, two audio
 * ring buffers and one user output buffer. SFBUF builds them from the
 * creation parameters and gives the transfer modules a common interface to
 * read and advance them. The SFBUF_* and sfbuf_* function names are
 * CORROBORATED by the PS2 build symbols and relocations. The layouts are
 * partial views; field names are inferred from use.
 *
 * Open differences (the unit is NonMatching): SFBUF_RingGetDataSiz and
 * SFBUF_RingGetFreeSiz initialize the second size as a copy of the first;
 * sfbuf_RingAddSub and SFBUF_RingAddRead assign other registers to the
 * inlined sfbuf_ResetConti; sfbuf_InitRingSj loads the buffer size before it
 * computes the buffer address; SFBUF_InitHn swaps the registers of the type
 * and set flag of the third ring buffer.
 */
#include "types.h"
#include "cri/sj.h"

/* Number of buffers of a handle. */
#define SFBUF_NUM 8

/* Buffer types. */
#define SFBUF_TYPE_VFRM  1
#define SFBUF_TYPE_ARING 2
#define SFBUF_TYPE_UOSJ  3
#define SFBUF_TYPE_NONE  4
#define SFBUF_TYPE_RING  5

/* Number of video frames of a handle. */
#define SFBUF_NFRM 16

/* Transfer interface numbers (see sftrn.c). */
#define SFBUF_TRIF_VFRM_GETREAD 11
#define SFBUF_TRIF_VFRM_ADDREAD 12

/* Transfer module numbers (see sftrn.c). */
#define SFBUF_TRNO_SYS  1
#define SFBUF_TRNO_ADEC 2
#define SFBUF_TRNO_VDEC 3

/* Default transfer type of a buffer. */
#define SFBUF_TRTYP_DEF 9

/* Size of the extra area of the video input ring buffer. */
#define SFBUF_VBUF_XSIZ 0x800

/* SFLIB_SetErr codes. */
#define SFBUF_ERR_NOTSET  0xFF000401
#define SFBUF_ERR_AWOVER  0xFF000406
#define SFBUF_ERR_AROVER  0xFF000407
#define SFBUF_ERR_SUPSJ   0xFF000408
#define SFBUF_ERR_NOTNONE 0xFF000409
#define SFBUF_ERR_INITHN  0xFF00040A
#define SFBUF_ERR_RINGADD 0xFF00040B

/* Stream joint description of a ring buffer (0x18 bytes). */
typedef struct SfbufSjInf {
	s32 unk0;      /* 0x00 */
	CriStream* sj; /* 0x04 */
	s8* buf;       /* 0x08 */
	s32 bsize;     /* 0x0C */
	s32 xsize;     /* 0x10 (extra area) */
	s32 unk14;     /* 0x14 */
} SfbufSjInf;

/* Presentation time queue (see sfpts.c). */
typedef struct SfbufPtsQue {
	u8 unk0[0x14];
} SfbufPtsQue;

/* Ring buffer. */
typedef struct SfbufRing {
	SfbufSjInf sjinf; /* 0x00 */
	s8* dlmptr;       /* 0x18 (last delimiter) */
	s32 dlmsiz;       /* 0x1C */
	s32 wtot;         /* 0x20 (total bytes written) */
	s32 rtot;         /* 0x24 (total bytes read) */
	SfbufPtsQue ptsq; /* 0x28 */
} SfbufRing;

/* Video frame (partial, 0x5C bytes). */
typedef struct SfbufFrm {
	s32 stat; /* 0x00 */
	u8 unk4[0x58];
} SfbufFrm;

/* Video frame buffer. */
typedef struct SfbufVfrm {
	s8* buf;       /* 0x00 */
	s32 bsize;     /* 0x04 */
	s32 unk8;      /* 0x08 */
	s32 unkC;      /* 0x0C */
	SfbufFrm* frm; /* 0x10 */
} SfbufVfrm;

/* Audio ring buffer. */
typedef struct SfbufAring {
	s8* buf;   /* 0x00 */
	s32 bsize; /* 0x04 */
	s32 sfreq; /* 0x08 */
	s32 bps;   /* 0x0C (bits per sample) */
	s32 nch;   /* 0x10 */
	s8* lbuf;  /* 0x14 */
	s8* rbuf;  /* 0x18 */
	s32 nsmpl; /* 0x1C (samples per channel) */
	s32 wpos;  /* 0x20 */
	s32 rpos;  /* 0x24 */
	s32 wtot;  /* 0x28 */
	s32 rtot;  /* 0x2C */
} SfbufAring;

/* User output channel. */
typedef struct SfbufUoch {
	s32 unk0; /* 0x00 */
	s32 unk4; /* 0x04 */
	s32 unk8; /* 0x08 */
	s32 unkC; /* 0x0C */
} SfbufUoch;

/* User output buffer. */
typedef struct SfbufUoSj {
	SfbufUoch ch[3]; /* 0x00 */
} SfbufUoSj;

/* One buffer of a handle (0x74 bytes). */
typedef struct SfbufBuf {
	s32 type;    /* 0x00 */
	s32 setflg;  /* 0x04 */
	s32 prepflg; /* 0x08 */
	s32 termflg; /* 0x0C */
	union {
		SfbufRing ring;
		SfbufVfrm vfrm;
		SfbufAring aring;
		SfbufUoSj uo;
	} u;       /* 0x10 */
	s32 trtyp; /* 0x4C */
	s32 unk50; /* 0x50 */
	u8 unk54[0x20];
} SfbufBuf;

/* Sofdec handle (partial). */
typedef struct SfdObj {
	u8 unk0[0x44];
	s32 svrreq; /* 0x0044 (server run requested) */
	u8 unk48[0x1140 - 0x48];
	SfbufBuf buf[SFBUF_NUM];  /* 0x1140 */
	SfbufFrm frm[SFBUF_NFRM]; /* 0x14E0 */
} SfdObj;

/* Creation parameters (partial, see sfply.c). */
typedef struct SfbufCrePara {
	u32 unk0;             /* 0x00 */
	s8* buf;              /* 0x04 */
	s32 bsize[SFBUF_NUM]; /* 0x08 */
	s32 sctsize;          /* 0x28 */
} SfbufCrePara;

/* Data of a ring buffer (0x1C bytes). */
typedef struct SfbufRingInf {
	CriChunk ck[2]; /* 0x00 */
	s32 unk10;      /* 0x10 */
	s32 unk14;      /* 0x14 */
	s32 unk18;      /* 0x18 */
} SfbufRingInf;

/* Data of an audio ring buffer (0x2C bytes). */
typedef struct SfbufAringInf {
	s32 sfreq;     /* 0x00 */
	s32 bps;       /* 0x04 */
	s32 nch;       /* 0x08 */
	s32 nsmpl[2];  /* 0x0C */
	s8* ptr[2][2]; /* 0x14 */
	s32 wtot;      /* 0x24 */
	s32 rtot;      /* 0x28 */
} SfbufAringInf;

/*
 * Buffer idx of a handle. Retail code adds the byte offset of the buffer to
 * the address of the array (HYPOTHESIS: an address macro of this shape).
 */
#define SFBUF_GET_BUF(sfd, idx) ((SfbufBuf*)((s8*)(sfd)->buf + (idx) * sizeof(SfbufBuf)))

/* Address of a sample of one channel. */
#define SFBUF_SMPL_PTR(buf, bps, pos) (((bps) <= 8) ? (buf) + (pos) : (buf) + (pos) * 2)

s32 SFLIB_SetErr(SfdObj* sfd, s32 code);
void SFLIB_LockCs(void* cs);
void SFLIB_UnlockCs(void* cs);
void SFPTS_InitPtsQue(SfbufPtsQue* que);
s32 SFTRN_CallTrtTrif(SfdObj* sfd, s32 trno, s32 no, s32 arg1, s32 arg2);
s32 SFTRN_IsSetup(SfdObj* sfd, s32 trno);

void SFBUF_Init(void);
void SFBUF_Finish(void);
s32 SFBUF_InitHn(SfdObj* sfd, SfbufBuf* bufs, SfbufCrePara* cpara);
void sfbuf_MakeBufPtr(s8** ptrs, s32* bsize, s8* buf);
s32 sfbuf_InitRingSj(SfbufBuf* bufs, s8** ptrs, s32* bsize, s32 idx, s32 xsize);
CriStream* sfbuf_CreateSj(SfbufSjInf* sjinf, s8* buf, s32 bsize, s32 xsize);
void SFBUF_DestroySj(SfdObj* sfd);
void sfbuf_DestroySjSub(SfdObj* sfd, s32 idx);
void sfbuf_InitVfrmBuf(SfdObj* sfd, SfbufBuf* bufs, s8** ptrs, s32* bsize, s32 idx);
void sfbuf_InitAringBuf(SfbufBuf* bufs, s8** ptrs, s32* bsize, s32 idx);
void SFBUF_FixAringBuf(SfdObj* sfd, s32 idx, s32 bps, s32 nch, s32 sfreq);
void sfbuf_InitUoSjBuf(SfbufBuf* bufs, s8** ptrs, s32* bsize, s32 idx);
void sfbuf_InitBufData(SfbufBuf* buf, s32 type, s32 setflg);
void sfbuf_InitUoSj(SfbufUoSj* uo);
s32 SFBUF_SetSupplySj(SfdObj* sfd, SfbufSjInf* sjinf);
s32 sfbuf_ChkSupSj(SfbufSjInf* sjinf);
s32 sfbuf_SetSupplySjSub(SfdObj* sfd, SfbufSjInf* sjinf, s32 idx);
void sfbuf_SetSupSj(SfbufRing* ring, SfbufSjInf* sjinf, SfbufBuf* buf, s32 setflg);
void sfbuf_InitConti(SfbufRing* ring);
void SFBUF_SetUoch(SfdObj* sfd, s32 idx, s32 ch, SfbufUoch* uoch);
void SFBUF_GetUoch(SfdObj* sfd, s32 idx, s32 ch, SfbufUoch* uoch);
void SFBUF_GetRingSj(SfdObj* sfd, s32 idx, CriStream** sj);
s32 SFBUF_RingGetWrite(SfdObj* sfd, s32 idx, SfbufRingInf* rinf);
s32 SFBUF_RingGetRead(SfdObj* sfd, s32 idx, SfbufRingInf* rinf);
s32 sfbuf_RingGetSub(SfdObj* sfd, s32 idx, SfbufRingInf* rinf, s32 id);
s32 SFBUF_RingAddWrite(SfdObj* sfd, s32 idx, s32 nbyte);
s32 SFBUF_RingAddRead(SfdObj* sfd, s32 idx, s32 nbyte);
s32 sfbuf_RingAddSub(SfdObj* sfd, s32 idx, s32 nbyte, s32 id);
void sfbuf_ResetConti(SfbufRing* ring);
s32 sfbuf_PeekChunk(CriStream* sj, s32 id, CriChunk* ck0, CriChunk* ck1);
s32 sfbuf_MoveChunk(CriStream* sj, s32 id, s32 nbyte);
void SFBUF_RingGetDlm(SfdObj* sfd, s32 idx, s8** dlmptr, s32* dlmsiz);
void SFBUF_RingSetDlm(SfdObj* sfd, s32 idx, s8* dlmptr, s32 dlmsiz);
s32 SFBUF_GetRingBufSiz(SfdObj* sfd, s32 idx);
s32 SFBUF_GetRTot(SfdObj* sfd, s32 idx);
s32 SFBUF_GetWTot(SfdObj* sfd, s32 idx);
s32 SFBUF_RingGetSj(SfdObj* sfd, s32 idx, CriStream** sj);
void SFBUF_AddRtotSj(SfdObj* sfd, s32 idx, s32 nbyte);
s32 SFBUF_AringGetWrite(SfdObj* sfd, s32 idx, SfbufAringInf* ainf);
s32 SFBUF_AringAddWrite(SfdObj* sfd, s32 idx, s32 nsmpl);
s32 SFBUF_AringGetRead(SfdObj* sfd, s32 idx, SfbufAringInf* ainf);
s32 SFBUF_AringAddRead(SfdObj* sfd, s32 idx, s32 nsmpl);
s32 SFBUF_VfrmGetWrite(SfdObj* sfd, s32 idx, void* frm);
s32 SFBUF_VfrmAddWrite(SfdObj* sfd, s32 idx, s32 nfrm);
s32 SFBUF_VfrmGetRead(SfdObj* sfd, s32 idx, void* frm);
s32 SFBUF_VfrmAddRead(SfdObj* sfd, s32 idx, s32 nfrm);
void SFBUF_SetPrepFlg(SfdObj* sfd, s32 idx, s32 flg);
s32 SFBUF_GetPrepFlg(SfdObj* sfd, s32 idx);
void SFBUF_SetTermFlg(SfdObj* sfd, s32 idx, s32 flg);
s32 SFBUF_GetTermFlg(SfdObj* sfd, s32 idx);
s32 SFBUF_RingGetDataSiz(SfdObj* sfd, s32 idx);
s32 SFBUF_RingGetFreeSiz(SfdObj* sfd, s32 idx);

void SFBUF_Init(void) { }

void SFBUF_Finish(void) { }

s32 SFBUF_InitHn(SfdObj* sfd, SfbufBuf* bufs, SfbufCrePara* cpara)
{
	s8* ptrs[SFBUF_NUM];
	s32 ret0;
	s32 ret1;
	s32 ret2;

	sfbuf_MakeBufPtr(ptrs, cpara->bsize, cpara->buf);
	ret0 = sfbuf_InitRingSj(bufs, ptrs, cpara->bsize, 0, cpara->bsize[0] % cpara->sctsize);
	ret1 = sfbuf_InitRingSj(bufs, ptrs, cpara->bsize, 1, SFBUF_VBUF_XSIZ);
	ret2 = sfbuf_InitRingSj(bufs, ptrs, cpara->bsize, 2, 0);
	if (ret0 != 0 || ret1 != 0 || ret2 != 0) {
		return SFLIB_SetErr(sfd, SFBUF_ERR_INITHN);
	}
	sfbuf_InitVfrmBuf(sfd, bufs, ptrs, cpara->bsize, 3);
	sfbuf_InitAringBuf(bufs, ptrs, cpara->bsize, 4);
	sfbuf_InitVfrmBuf(sfd, bufs, ptrs, cpara->bsize, 5);
	sfbuf_InitAringBuf(bufs, ptrs, cpara->bsize, 6);
	sfbuf_InitUoSjBuf(bufs, ptrs, cpara->bsize, 7);
	return 0;
}

void sfbuf_MakeBufPtr(s8** ptrs, s32* bsize, s8* buf)
{
	s32 i;

	for (i = 0; i < SFBUF_NUM; i++) {
		ptrs[i] = buf;
		buf += bsize[i];
	}
}

s32 sfbuf_InitRingSj(SfbufBuf* bufs, s8** ptrs, s32* bsize, s32 idx, s32 xsize)
{
	s32 type;
	s32 setflg;
	SfbufBuf* buf;
	SfbufSjInf sjinf;

	buf = &bufs[idx];
	if (bsize[idx] == 0) {
		setflg = 0;
		type   = SFBUF_TYPE_NONE;
	} else {
		setflg = 1;
		type   = SFBUF_TYPE_RING;
		if (sfbuf_CreateSj(&sjinf, ptrs[idx], bsize[idx], xsize) == NULL) {
			return -1;
		}
		sfbuf_SetSupSj(&buf->u.ring, &sjinf, buf, 1);
	}
	sfbuf_InitBufData(buf, type, setflg);
	return 0;
}

CriStream* sfbuf_CreateSj(SfbufSjInf* sjinf, s8* buf, s32 bsize, s32 xsize)
{
	sjinf->unk0  = 0;
	sjinf->buf   = buf;
	sjinf->bsize = bsize - xsize;
	if (sjinf->bsize <= 0) {
		return NULL;
	}
	sjinf->xsize = xsize;
	sjinf->unk14 = 0;
	sjinf->sj    = fn_80221300(sjinf->buf, sjinf->bsize, sjinf->xsize);
	return sjinf->sj;
}

void SFBUF_DestroySj(SfdObj* sfd)
{
	sfbuf_DestroySjSub(sfd, 0);
	sfbuf_DestroySjSub(sfd, 1);
	sfbuf_DestroySjSub(sfd, 2);
}

void sfbuf_DestroySjSub(SfdObj* sfd, s32 idx)
{
	SfbufBuf* buf;
	SfbufRing* ring;

	buf  = SFBUF_GET_BUF(sfd, idx);
	ring = &buf->u.ring;
	if (buf->type == SFBUF_TYPE_RING && ring->sjinf.sj != NULL) {
		ring->sjinf.sj->vtbl->destroy(ring->sjinf.sj);
		ring->sjinf.sj = NULL;
	}
}

void sfbuf_InitVfrmBuf(SfdObj* sfd, SfbufBuf* bufs, s8** ptrs, s32* bsize, s32 idx)
{
	SfbufBuf* buf;
	long i; /* long, as the guarded unrolled loop shows (see sfxcnv.c) */

	buf = &bufs[idx];
	sfbuf_InitBufData(buf, SFBUF_TYPE_VFRM, bsize[idx] != 0);
	buf->u.vfrm.buf   = ptrs[idx];
	buf->u.vfrm.bsize = bsize[idx];
	buf->u.vfrm.unk8  = 0;
	buf->u.vfrm.unkC  = 0;
	buf->u.vfrm.frm   = sfd->frm;
	for (i = 0; i < SFBUF_NFRM; i++) {
		buf->u.vfrm.frm[i].stat = 0;
	}
}

void sfbuf_InitAringBuf(SfbufBuf* bufs, s8** ptrs, s32* bsize, s32 idx)
{
	SfbufBuf* buf;

	buf = &bufs[idx];
	sfbuf_InitBufData(buf, SFBUF_TYPE_ARING, bsize[idx] != 0);
	buf->u.aring.buf   = ptrs[idx];
	buf->u.aring.bsize = bsize[idx];
	buf->u.aring.sfreq = 0;
	buf->u.aring.bps   = 0;
	buf->u.aring.nch   = 0;
	buf->u.aring.lbuf  = NULL;
	buf->u.aring.rbuf  = NULL;
	buf->u.aring.nsmpl = 0;
	buf->u.aring.wpos  = 0;
	buf->u.aring.rpos  = 0;
	buf->u.aring.wtot  = 0;
	buf->u.aring.rtot  = 0;
}

void SFBUF_FixAringBuf(SfdObj* sfd, s32 idx, s32 bps, s32 nch, s32 sfreq)
{
	SfbufAring* aring;
	s8* ptr;
	s32 bsize;

	aring = &SFBUF_GET_BUF(sfd, idx)->u.aring;
	ptr   = aring->buf;
	bsize = aring->bsize;
	if (nch > 1) {
		bsize /= nch;
	}
	aring->bps   = bps;
	aring->nch   = nch;
	aring->sfreq = sfreq;
	aring->lbuf  = ptr;
	aring->rbuf  = ptr + bsize;
	aring->nsmpl = bsize / ((bps + 7) / 8);
}

void sfbuf_InitUoSjBuf(SfbufBuf* bufs, s8** ptrs, s32* bsize, s32 idx)
{
	SfbufBuf* buf;

	buf = &bufs[idx];
	sfbuf_InitBufData(buf, SFBUF_TYPE_UOSJ, 1);
	sfbuf_InitUoSj(&buf->u.uo);
}

void sfbuf_InitBufData(SfbufBuf* buf, s32 type, s32 setflg)
{
	buf->type    = type;
	buf->setflg  = setflg;
	buf->prepflg = 0;
	buf->termflg = 0;
	buf->trtyp   = SFBUF_TRTYP_DEF;
	buf->unk50   = SFBUF_TRTYP_DEF;
}

void sfbuf_InitUoSj(SfbufUoSj* uo)
{
	s32 i;

	for (i = 0; i < 3; i++) {
		uo->ch[i].unk0 = 0;
		uo->ch[i].unk4 = 0;
		uo->ch[i].unk8 = 0;
		uo->ch[i].unkC = 0;
	}
}

s32 SFBUF_SetSupplySj(SfdObj* sfd, SfbufSjInf* sjinf)
{
	s32 idx;

	if (sfbuf_ChkSupSj(sjinf) != 0) {
		return SFLIB_SetErr(sfd, SFBUF_ERR_SUPSJ);
	}
	if (SFTRN_IsSetup(sfd, SFBUF_TRNO_SYS) != 0) {
		idx = 0;
	} else if (SFTRN_IsSetup(sfd, SFBUF_TRNO_ADEC) != 0) {
		idx = 1;
	} else if (SFTRN_IsSetup(sfd, SFBUF_TRNO_VDEC) != 0) {
		idx = 2;
	} else {
		idx = 0;
	}
	return sfbuf_SetSupplySjSub(sfd, sjinf, idx);
}

s32 sfbuf_ChkSupSj(SfbufSjInf* sjinf)
{
	if (sjinf->sj == NULL) {
		return -1;
	}
	if (sjinf->unk0 == 0) {
		if (sjinf->buf == NULL) {
			return -1;
		}
		if (sjinf->bsize <= 0) {
			return -1;
		}
		if (sjinf->unk14 > 0) {
			return -1;
		}
	}
	return 0;
}

s32 sfbuf_SetSupplySjSub(SfdObj* sfd, SfbufSjInf* sjinf, s32 idx)
{
	SfbufBuf* buf;
	SfbufRing* ring;
	s32 setflg;

	buf  = SFBUF_GET_BUF(sfd, idx);
	ring = &buf->u.ring;
	if (buf->type != SFBUF_TYPE_NONE) {
		return SFLIB_SetErr(sfd, SFBUF_ERR_NOTNONE);
	}
	setflg = sjinf->sj != NULL;
	sfbuf_SetSupSj(ring, sjinf, buf, setflg);
	return 0;
}

void sfbuf_SetSupSj(SfbufRing* ring, SfbufSjInf* sjinf, SfbufBuf* buf, s32 setflg)
{
	s8 cs[4];

	SFLIB_LockCs(cs);
	buf->setflg  = setflg;
	ring->sjinf  = *sjinf;
	ring->dlmptr = NULL;
	ring->dlmsiz = 0;
	ring->wtot   = 0;
	ring->rtot   = 0;
	SFPTS_InitPtsQue(&ring->ptsq);
	SFLIB_UnlockCs(cs);
}

void sfbuf_InitConti(SfbufRing* ring)
{
	ring->sjinf.unk0 = 0;
	ring->sjinf.sj   = NULL;
}

void SFBUF_SetUoch(SfdObj* sfd, s32 idx, s32 ch, SfbufUoch* uoch)
{
	SFBUF_GET_BUF(sfd, idx)->u.uo.ch[ch] = *uoch;
}

void SFBUF_GetUoch(SfdObj* sfd, s32 idx, s32 ch, SfbufUoch* uoch)
{
	*uoch = SFBUF_GET_BUF(sfd, idx)->u.uo.ch[ch];
}

void SFBUF_GetRingSj(SfdObj* sfd, s32 idx, CriStream** sj)
{
	*sj = sfd->buf[idx].u.ring.sjinf.sj;
}

s32 SFBUF_RingGetWrite(SfdObj* sfd, s32 idx, SfbufRingInf* rinf)
{
	return sfbuf_RingGetSub(sfd, idx, rinf, 0);
}

s32 SFBUF_RingGetRead(SfdObj* sfd, s32 idx, SfbufRingInf* rinf)
{
	return sfbuf_RingGetSub(sfd, idx, rinf, 1);
}

s32 sfbuf_RingGetSub(SfdObj* sfd, s32 idx, SfbufRingInf* rinf, s32 id)
{
	SfbufBuf* buf;
	CriStream* sj;
	CriChunk ck0;
	CriChunk ck1;
	s8 cs[4];

	rinf->ck[0].addr = NULL;
	rinf->ck[0].size = 0;
	rinf->ck[1].addr = NULL;
	rinf->ck[1].size = 0;
	rinf->unk10      = 0;
	rinf->unk14      = 0;
	rinf->unk18      = 0;
	buf              = SFBUF_GET_BUF(sfd, idx);
	sj               = buf->u.ring.sjinf.sj;
	if (buf->setflg == 0 || sj == NULL) {
		return 0;
	}
	SFLIB_LockCs(cs);
	sfbuf_PeekChunk(sj, id, &ck0, &ck1);
	rinf->ck[0].addr = ck0.addr;
	rinf->ck[0].size = ck0.size;
	rinf->ck[1].addr = ck1.addr;
	rinf->ck[1].size = ck1.size;
	SFLIB_UnlockCs(cs);
	return 0;
}

s32 SFBUF_RingAddWrite(SfdObj* sfd, s32 idx, s32 nbyte)
{
	return sfbuf_RingAddSub(sfd, idx, nbyte, 0);
}

s32 SFBUF_RingAddRead(SfdObj* sfd, s32 idx, s32 nbyte)
{
	return sfbuf_RingAddSub(sfd, idx, nbyte, 1);
}

s32 sfbuf_RingAddSub(SfdObj* sfd, s32 idx, s32 nbyte, s32 id)
{
	SfbufBuf* buf;
	s32 rest;
	s32 ret;
	SfbufRing* ring;
	s8 cs[4];
	s32 n;
	CriStream* sj;

	buf  = SFBUF_GET_BUF(sfd, idx);
	ret  = 0;
	ring = &buf->u.ring;
	sj   = buf->u.ring.sjinf.sj;
	if (nbyte == 0) {
		return 0;
	}
	if (buf->setflg == 0 || sj == NULL) {
		return 0;
	}
	SFLIB_LockCs(cs);
	n = sfbuf_MoveChunk(sj, id, nbyte);
	if (n < nbyte) {
		rest = nbyte - n;
		if (sfbuf_MoveChunk(sj, id, rest) < rest) {
			ret = SFLIB_SetErr(sfd, SFBUF_ERR_RINGADD);
		}
	}
	if (id == 1 && idx == 1) {
		sfbuf_ResetConti(ring);
	}
	if (id == 1) {
		if (ring->rtot >= 0) {
			ring->rtot += nbyte;
		}
	} else {
		if (ring->wtot >= 0) {
			ring->wtot += nbyte;
		}
	}
	sfd->svrreq = 1;
	SFLIB_UnlockCs(cs);
	return ret;
}

void sfbuf_ResetConti(SfbufRing* ring)
{
	CriChunk ck0;
	CriChunk ck1;

	sfbuf_PeekChunk(ring->sjinf.sj, 1, &ck0, &ck1);
	if ((ring->dlmptr < ck0.addr || ring->dlmptr >= ck0.addr + ck0.size)
	    && (ring->dlmptr < ck1.addr || ring->dlmptr >= ck1.addr + ck1.size)) {
		ring->dlmptr = NULL;
		ring->dlmsiz = 0;
	}
}

s32 sfbuf_PeekChunk(CriStream* sj, s32 id, CriChunk* ck0, CriChunk* ck1)
{
	s32 n;

	n = sj->vtbl->get(sj, id);
	sj->vtbl->read(sj, id, 0x7FFFFFFF, ck0);
	if (ck0->size < n) {
		sj->vtbl->read(sj, id, 0x7FFFFFFF, ck1);
		sj->vtbl->unget(sj, id, ck1);
	} else {
		ck1->addr = NULL;
		ck1->size = 0;
	}
	sj->vtbl->unget(sj, id, ck0);
	return n;
}

s32 sfbuf_MoveChunk(CriStream* sj, s32 id, s32 nbyte)
{
	s32 oid;
	CriChunk ck;

	oid = (id == 0) ? 1 : 0;
	sj->vtbl->read(sj, id, nbyte, &ck);
	sj->vtbl->put(sj, oid, &ck);
	return ck.size;
}

void SFBUF_RingGetDlm(SfdObj* sfd, s32 idx, s8** dlmptr, s32* dlmsiz)
{
	SfbufBuf* buf;
	s8 cs[4];

	buf = SFBUF_GET_BUF(sfd, idx);
	SFLIB_LockCs(cs);
	*dlmptr = buf->u.ring.dlmptr;
	*dlmsiz = buf->u.ring.dlmsiz;
	SFLIB_UnlockCs(cs);
}

void SFBUF_RingSetDlm(SfdObj* sfd, s32 idx, s8* dlmptr, s32 dlmsiz)
{
	SfbufBuf* buf;
	s8 cs[4];

	buf = SFBUF_GET_BUF(sfd, idx);
	SFLIB_LockCs(cs);
	buf->u.ring.dlmptr = dlmptr;
	buf->u.ring.dlmsiz = dlmsiz;
	SFLIB_UnlockCs(cs);
}

s32 SFBUF_GetRingBufSiz(SfdObj* sfd, s32 idx)
{
	return sfd->buf[idx].u.ring.sjinf.bsize;
}

s32 SFBUF_GetRTot(SfdObj* sfd, s32 idx)
{
	return sfd->buf[idx].u.ring.rtot;
}

s32 SFBUF_GetWTot(SfdObj* sfd, s32 idx)
{
	SfbufBuf* buf;
	CriStream* sj;
	s32 wtot;
	s32 rtot;
	s8 cs[4];

	buf = SFBUF_GET_BUF(sfd, idx);
	SFLIB_LockCs(cs);
	wtot = buf->u.ring.wtot;
	rtot = buf->u.ring.rtot;
	if (wtot == 0 && rtot != 0) {
		sj   = buf->u.ring.sjinf.sj;
		wtot = rtot + sj->vtbl->get(sj, 1);
	}
	if (wtot < 0) {
		wtot = 0x7FFFFFFF;
	}
	SFLIB_UnlockCs(cs);
	return wtot;
}

s32 SFBUF_RingGetSj(SfdObj* sfd, s32 idx, CriStream** sj)
{
	SfbufBuf* buf;

	buf = SFBUF_GET_BUF(sfd, idx);
	*sj = NULL;
	if (buf->setflg == 0) {
		return SFLIB_SetErr(sfd, SFBUF_ERR_NOTSET);
	}
	*sj = buf->u.ring.sjinf.sj;
	return 0;
}

void SFBUF_AddRtotSj(SfdObj* sfd, s32 idx, s32 nbyte)
{
	SfbufBuf* buf;

	buf = SFBUF_GET_BUF(sfd, idx);
	if (buf->u.ring.rtot >= 0) {
		buf->u.ring.rtot += nbyte;
	}
}

s32 SFBUF_AringGetWrite(SfdObj* sfd, s32 idx, SfbufAringInf* ainf)
{
	SfbufBuf* buf;
	SfbufAring* aring;
	s32 sfreq;
	s32 bps;
	s32 nch;
	s8* lbuf;
	s8* rbuf;
	s32 nsmpl;
	s32 wpos;
	s32 rpos;
	s32 wtot;
	s32 rtot;
	s8 cs[4];

	buf = SFBUF_GET_BUF(sfd, idx);
	if (buf->setflg == 0) {
		return SFLIB_SetErr(sfd, SFBUF_ERR_NOTSET);
	}
	aring = &buf->u.aring;
	SFLIB_LockCs(cs);
	sfreq = aring->sfreq;
	bps   = aring->bps;
	nch   = aring->nch;
	lbuf  = aring->lbuf;
	rbuf  = aring->rbuf;
	nsmpl = aring->nsmpl;
	wpos  = aring->wpos;
	rpos  = aring->rpos;
	wtot  = aring->wtot;
	rtot  = aring->rtot;
	SFLIB_UnlockCs(cs);
	ainf->sfreq = sfreq;
	ainf->bps   = bps;
	ainf->nch   = nch;
	ainf->wtot  = wtot;
	ainf->rtot  = rtot;
	if (wtot >= rtot + nsmpl) {
		ainf->nsmpl[0]  = 0;
		ainf->ptr[0][0] = SFBUF_SMPL_PTR((s8*)NULL, bps, 0);
		ainf->ptr[0][1] = SFBUF_SMPL_PTR((s8*)NULL, bps, 0);
		ainf->nsmpl[1]  = 0;
		ainf->ptr[1][0] = SFBUF_SMPL_PTR((s8*)NULL, bps, 0);
		ainf->ptr[1][1] = SFBUF_SMPL_PTR((s8*)NULL, bps, 0);
	} else if (wpos < rpos) {
		ainf->nsmpl[0]  = rpos - wpos;
		ainf->ptr[0][0] = SFBUF_SMPL_PTR(lbuf, bps, wpos);
		ainf->ptr[0][1] = SFBUF_SMPL_PTR(rbuf, bps, wpos);
		ainf->nsmpl[1]  = 0;
		ainf->ptr[1][0] = SFBUF_SMPL_PTR((s8*)NULL, bps, 0);
		ainf->ptr[1][1] = SFBUF_SMPL_PTR((s8*)NULL, bps, 0);
	} else {
		ainf->nsmpl[0]  = nsmpl - wpos;
		ainf->ptr[0][0] = SFBUF_SMPL_PTR(lbuf, bps, wpos);
		ainf->ptr[0][1] = SFBUF_SMPL_PTR(rbuf, bps, wpos);
		ainf->nsmpl[1]  = rpos;
		ainf->ptr[1][0] = SFBUF_SMPL_PTR(lbuf, bps, 0);
		ainf->ptr[1][1] = SFBUF_SMPL_PTR(rbuf, bps, 0);
	}
	return 0;
}

s32 SFBUF_AringAddWrite(SfdObj* sfd, s32 idx, s32 nsmpl)
{
	SfbufBuf* buf;
	s32 ret;
	SfbufAring* aring;
	s8 cs[4];

	buf = SFBUF_GET_BUF(sfd, idx);
	ret = 0;
	if (nsmpl == 0) {
		return 0;
	}
	if (buf->setflg == 0) {
		return SFLIB_SetErr(sfd, SFBUF_ERR_NOTSET);
	}
	aring = &buf->u.aring;
	SFLIB_LockCs(cs);
	aring->wpos += nsmpl;
	if (aring->wpos >= aring->nsmpl) {
		aring->wpos -= aring->nsmpl;
	}
	aring->wtot += nsmpl;
	if (aring->wtot > aring->rtot + aring->nsmpl) {
		ret = SFLIB_SetErr(sfd, SFBUF_ERR_AWOVER);
	}
	sfd->svrreq = 1;
	SFLIB_UnlockCs(cs);
	return ret;
}

s32 SFBUF_AringGetRead(SfdObj* sfd, s32 idx, SfbufAringInf* ainf)
{
	SfbufBuf* buf;
	SfbufAring* aring;
	s32 sfreq;
	s32 bps;
	s32 nch;
	s8* lbuf;
	s8* rbuf;
	s32 nsmpl;
	s32 wpos;
	s32 rpos;
	s32 wtot;
	s32 rtot;
	s8 cs[4];

	buf = SFBUF_GET_BUF(sfd, idx);
	if (buf->setflg == 0) {
		return SFLIB_SetErr(sfd, SFBUF_ERR_NOTSET);
	}
	aring = &buf->u.aring;
	SFLIB_LockCs(cs);
	sfreq = aring->sfreq;
	bps   = aring->bps;
	nch   = aring->nch;
	lbuf  = aring->lbuf;
	rbuf  = aring->rbuf;
	nsmpl = aring->nsmpl;
	wpos  = aring->wpos;
	rpos  = aring->rpos;
	wtot  = aring->wtot;
	rtot  = aring->rtot;
	SFLIB_UnlockCs(cs);
	ainf->sfreq = sfreq;
	ainf->bps   = bps;
	ainf->nch   = nch;
	ainf->wtot  = wtot;
	ainf->rtot  = rtot;
	if (wtot <= rtot) {
		ainf->nsmpl[0]  = 0;
		ainf->ptr[0][0] = SFBUF_SMPL_PTR((s8*)NULL, bps, 0);
		ainf->ptr[0][1] = SFBUF_SMPL_PTR((s8*)NULL, bps, 0);
		ainf->nsmpl[1]  = 0;
		ainf->ptr[1][0] = SFBUF_SMPL_PTR((s8*)NULL, bps, 0);
		ainf->ptr[1][1] = SFBUF_SMPL_PTR((s8*)NULL, bps, 0);
	} else if (rpos < wpos) {
		ainf->nsmpl[0]  = wpos - rpos;
		ainf->ptr[0][0] = SFBUF_SMPL_PTR(lbuf, bps, rpos);
		ainf->ptr[0][1] = SFBUF_SMPL_PTR(rbuf, bps, rpos);
		ainf->nsmpl[1]  = 0;
		ainf->ptr[1][0] = SFBUF_SMPL_PTR((s8*)NULL, bps, 0);
		ainf->ptr[1][1] = SFBUF_SMPL_PTR((s8*)NULL, bps, 0);
	} else {
		ainf->nsmpl[0]  = nsmpl - rpos;
		ainf->ptr[0][0] = SFBUF_SMPL_PTR(lbuf, bps, rpos);
		ainf->ptr[0][1] = SFBUF_SMPL_PTR(rbuf, bps, rpos);
		ainf->nsmpl[1]  = wpos;
		ainf->ptr[1][0] = SFBUF_SMPL_PTR(lbuf, bps, 0);
		ainf->ptr[1][1] = SFBUF_SMPL_PTR(rbuf, bps, 0);
	}
	return 0;
}

s32 SFBUF_AringAddRead(SfdObj* sfd, s32 idx, s32 nsmpl)
{
	SfbufBuf* buf;
	s32 ret;
	SfbufAring* aring;
	s8 cs[4];

	buf = SFBUF_GET_BUF(sfd, idx);
	ret = 0;
	if (nsmpl == 0) {
		return 0;
	}
	if (buf->setflg == 0) {
		return SFLIB_SetErr(sfd, SFBUF_ERR_NOTSET);
	}
	aring = &buf->u.aring;
	SFLIB_LockCs(cs);
	aring->rpos += nsmpl;
	if (aring->rpos >= aring->nsmpl) {
		aring->rpos -= aring->nsmpl;
	}
	aring->rtot += nsmpl;
	if (aring->rtot > aring->wtot) {
		ret = SFLIB_SetErr(sfd, SFBUF_ERR_AROVER);
	}
	sfd->svrreq = 1;
	SFLIB_UnlockCs(cs);
	return ret;
}

s32 SFBUF_VfrmGetWrite(SfdObj* sfd, s32 idx, void* frm)
{
	return 0;
}

s32 SFBUF_VfrmAddWrite(SfdObj* sfd, s32 idx, s32 nfrm)
{
	sfd->svrreq = 1;
	return 0;
}

s32 SFBUF_VfrmGetRead(SfdObj* sfd, s32 idx, void* frm)
{
	SfbufBuf* buf;

	buf = SFBUF_GET_BUF(sfd, idx);
	if (buf->setflg == 0) {
		return SFTRN_CallTrtTrif(sfd, buf->trtyp, SFBUF_TRIF_VFRM_GETREAD, (s32)frm, 0);
	}
	return 0;
}

s32 SFBUF_VfrmAddRead(SfdObj* sfd, s32 idx, s32 nfrm)
{
	s32 ret;
	SfbufBuf* buf;

	ret = 0;
	buf = SFBUF_GET_BUF(sfd, idx);
	if (buf->setflg == 0) {
		ret = SFTRN_CallTrtTrif(sfd, buf->trtyp, SFBUF_TRIF_VFRM_ADDREAD, nfrm, 0);
	}
	sfd->svrreq = 1;
	return ret;
}

void SFBUF_SetPrepFlg(SfdObj* sfd, s32 idx, s32 flg)
{
	sfd->buf[idx].prepflg = flg;
}

s32 SFBUF_GetPrepFlg(SfdObj* sfd, s32 idx)
{
	return sfd->buf[idx].prepflg;
}

void SFBUF_SetTermFlg(SfdObj* sfd, s32 idx, s32 flg)
{
	sfd->buf[idx].termflg = flg;
}

s32 SFBUF_GetTermFlg(SfdObj* sfd, s32 idx)
{
	return sfd->buf[idx].termflg;
}

s32 SFBUF_RingGetDataSiz(SfdObj* sfd, s32 idx)
{
	SfbufBuf* buf;
	CriStream* sj;
	CriChunk ck1;
	CriChunk ck0;
	s32 siz0;
	s32 siz1;
	s8 cs[4];

	buf  = SFBUF_GET_BUF(sfd, idx);
	siz0 = 0;
	siz1 = 0;
	sj   = buf->u.ring.sjinf.sj;
	if (buf->setflg != 0 && sj != NULL) {
		SFLIB_LockCs(cs);
		sfbuf_PeekChunk(sj, 1, &ck0, &ck1);
		siz0 = ck0.size;
		siz1 = ck1.size;
		SFLIB_UnlockCs(cs);
	}
	return siz0 + siz1;
}

s32 SFBUF_RingGetFreeSiz(SfdObj* sfd, s32 idx)
{
	SfbufBuf* buf;
	CriStream* sj;
	CriChunk ck0;
	CriChunk ck1;
	s32 siz0;
	s32 siz1;
	s8 cs[4];

	siz0 = 0;
	buf  = SFBUF_GET_BUF(sfd, idx);
	siz1 = 0;
	sj   = buf->u.ring.sjinf.sj;
	if (buf->setflg != 0 && sj != NULL) {
		SFLIB_LockCs(cs);
		sfbuf_PeekChunk(sj, 0, &ck0, &ck1);
		siz0 = ck0.size;
		siz1 = ck1.size;
		SFLIB_UnlockCs(cs);
	}
	return siz0 + siz1;
}
