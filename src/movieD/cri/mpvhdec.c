/*
 * CRI MPV header decoding for movieD.
 *
 * Moves a stream joint to the next MPEG video start code and decodes the
 * sequence, GOP, picture, extension and user data headers in front of a
 * picture into the handle: picture size and rate, time code, picture type
 * and motion vector ranges, quantiser matrices, the decoder functions that
 * fit them and the user data, which is copied to the user data stream joints
 * and buffer of the handle. The MPV_*, MPVHDEC_* and mpvhdec_* names and
 * their order are CORROBORATED by the PS2 build symbols (the GameCube code
 * emits the functions in reverse order; the PS2 MPVHDEC_Init has no GameCube
 * code, and the name of mpvhdec_RecoverSj, the start code search with a mask
 * found where the PS2 build places that function, is a HYPOTHESIS). The
 * slice decoding functions fn_17_18620, fn_17_18188 and fn_17_183B0 and the
 * helpers fn_17_19818, fn_17_198BC and fn_17_198EC are GameCube-only and
 * keep their address names, as do the decoder core functions and tables used
 * here. The slice functions decode pictures, but are kept in this file
 * because they share its bit reader and sit with its functions. Header
 * layouts follow ISO/IEC 11172-2 and 13818-2; the offsets and error codes are
 * VERIFIED from the retail code.
 */
#include "types.h"
#include "cri/mpv.h"
#include "cri/sjmem.h"

#define MPVHDEC_ERR_DECODE 0xFF03020C

/* MPV_DecodePicAtrSj results when no picture start code is found. */
#define MPVHDEC_ERR_NODLM   -2 /* no start code, or a pending error is not skipped */
#define MPVHDEC_ERR_SKIPDLM -3 /* no start code after an error */
#define MPVHDEC_ERR_EXTRA   -3 /* extra_information_picture past the chunk */

/* All start code kinds. */
#define MPVHDEC_DLM_ALL -1

/* Picture coding types. */
#define MPVHDEC_PTYPE_P 2
#define MPVHDEC_PTYPE_B 3

/* cond[6] value of the default decoder functions. */
#define MPVHDEC_FN_DEFAULT 3

/* Largest picture, in macroblocks, with a macroblock position table. */
#define MPVHDEC_MBPOS_MAX 0x654

/* STCCODE value that disables the user data decoder functions. */
#define MPVHDEC_STC_OFF 8

/*
 * Bit reader, started after the start code at sc: cur holds the unread bits of the current word left-aligned,
 * pos counts the bits of that word already read, nxt is the next word and p
 * points to the word after it.
 */
#define MPVHDEC_BS_INIT(sc)                                                                        \
	p   = (u32*)((u32)(sc) & ~3);                                                                  \
	pos = ((u32)(sc) - (u32)p) * 8;                                                                \
	p++;                                                                                           \
	cur = *p++;                                                                                    \
	if (pos >= 32) {                                                                               \
		pos -= 32;                                                                                 \
		cur = *p++;                                                                                \
	}                                                                                              \
	if (pos != 0) {                                                                                \
		cur <<= pos;                                                                               \
	}                                                                                              \
	nxt = *p++

#define MPVHDEC_BS_GET(v, n)                                                                       \
	if (pos >= 32 - (n)) {                                                                         \
		pos -= 32 - (n);                                                                           \
		if (pos != 0) {                                                                            \
			cur |= nxt >> ((n) - pos);                                                             \
			v   = cur >> (32 - (n));                                                               \
			cur = nxt << pos;                                                                      \
		} else {                                                                                   \
			v   = cur >> (32 - (n));                                                               \
			cur = nxt;                                                                             \
		}                                                                                          \
		nxt = *p++;                                                                                \
	} else {                                                                                       \
		v = cur >> (32 - (n));                                                                     \
		pos += (n);                                                                                \
		cur <<= (n);                                                                               \
	}

#define MPVHDEC_BS_GET1(v)                                                                         \
	v = cur >> 31;                                                                                 \
	if (pos == 31) {                                                                               \
		cur = nxt;                                                                                 \
		pos = 0;                                                                                   \
		nxt = *p++;                                                                                \
	} else {                                                                                       \
		cur <<= 1;                                                                                 \
		pos++;                                                                                     \
	}

#define MPVHDEC_BS_SKIP(n)                                                                         \
	pos += (n);                                                                                    \
	if (pos >= 32) {                                                                               \
		pos -= 32;                                                                                 \
		cur = nxt << pos;                                                                          \
		nxt = *p++;                                                                                \
	} else {                                                                                       \
		cur <<= (n);                                                                               \
	}

/* Same bit reader, started at the start code at sc. */
#define MPVHDEC_BS_INIT_SC(sc)                                                                     \
	p   = (u32*)((u32)(sc) & ~3);                                                                  \
	pos = ((u32)(sc) - (u32)p) * 8;                                                                \
	cur = *p++ << pos;                                                                             \
	nxt = *p++;                                                                                    \
	if (pos >= 32) {                                                                               \
		pos -= 32;                                                                                 \
		cur = nxt << pos;                                                                          \
		nxt = *p++;                                                                                \
	}

#define MPVHDEC_BS_GET32(v)                                                                        \
	if (pos != 0) {                                                                                \
		v   = cur | (nxt >> (32 - pos));                                                           \
		cur = nxt << pos;                                                                          \
	} else {                                                                                       \
		v   = cur;                                                                                 \
		cur = nxt;                                                                                 \
	}                                                                                              \
	nxt = *p++

/* Byte position of the bit reader. */
#define MPVHDEC_BS_PTR() ((u8*)(p - 2) + ((pos + 7) >> 3))

/*
 * Gives back the part of the header chunk after the bit reader, keeping the
 * bit offset of its first byte.
 */
#define MPVHDEC_BS_END(mpv, sj)                                                                    \
	(mpv)->bitofs = pos & 7;                                                                       \
	fn_80221824(&(mpv)->ck, (u8*)(p - 2) + ((pos - (mpv)->bitofs + 7) >> 3) - (u8*)(mpv)->ck.addr, \
	    &(mpv)->ck, &rest);                                                                        \
	(sj)->vtbl->put((sj), 0, &(mpv)->ck);                                                          \
	(sj)->vtbl->unget((sj), 1, &rest)

/* GameCube decoder core (address names, no PS2 counterpart). */
void fn_17_14228(void);
void fn_17_142D4(void);
void fn_17_1474C(void);
void fn_17_147C8(void);
void fn_17_14818(void);
void fn_17_14948(void);
void fn_17_15728(void);
void fn_17_157AC(void);
void fn_17_1580C(void);
void fn_17_1586C(void);
void fn_17_15A44(void);
void fn_17_15A80(void);
void fn_17_15D30(void);
void fn_17_160D8(void);
void fn_17_168B4(void);
void fn_17_16E60(void);
void fn_17_20090(void);
void fn_17_2010C(void);
void fn_17_2015C(void);
void fn_17_20768(void);
void fn_17_20FEC(void);
void fn_17_210C4(void);
void fn_17_21178(void);
void fn_17_213A8(void);
void fn_17_21644(void);
void fn_17_25ADC(void);
void fn_17_29D0C(void);
void fn_17_16888(MPV mpv);
void fn_17_1689C(MpvMv* mv);
s32 fn_17_2F104(MPV mpv, CriStream* sj);

/* Default intra quantiser matrix and zigzag scan of the decoder core. */
extern u8 lbl_17_bss_4E88[64];
extern s8 lbl_17_bss_4EC8[64];

/* Decoder core tables selected by the IDCPREC user data (purpose inferred). */
extern void* lbl_17_bss_69D4;
extern void* lbl_17_bss_69D8;
extern void* lbl_17_bss_69DC;
extern void* lbl_17_bss_69E0;

void UTY_MemcpyDword(void* dst, const void* src, u32 n);
void UTY_MemsetDword(void* dst, s32 val, u32 n);
void* memcpy(void* dst, const void* src, u32 n);
s32 strncmp(const char* lhs, const char* rhs, u32 n);
s32 atoi(const char* str);

/* Decoder functions by picture type, and by [cond[6] != 3][picture type]. */
static const MpvFn mpvhdec_picfn[5] = {
	NULL,
	fn_17_16E60,
	fn_17_168B4,
	fn_17_160D8,
	fn_17_15D30,
};
static const MpvFn mpvhdec_fn298[2][5] = {
	{ NULL, NULL, fn_17_20768, fn_17_2015C, NULL },
	{ NULL, NULL, fn_17_14948, fn_17_14818, NULL },
};

/* Macroblock functions with and without the macroblock position table. */
static const MpvFn mpvhdec_mbfn[2]     = { fn_17_2010C, fn_17_147C8 };
static const MpvFn mpvhdec_mbfn_big[2] = { fn_17_20090, fn_17_1474C };

static const MpvFn mpvhdec_fn2A4[2][2][5] = {
	{
	    { NULL, fn_17_213A8, fn_17_213A8, fn_17_213A8, fn_17_213A8 },
	    { NULL, fn_17_15A80, fn_17_15A80, fn_17_15A44, fn_17_15A80 },
	},
	{
	    { NULL, fn_17_213A8, fn_17_213A8, fn_17_213A8, fn_17_213A8 },
	    { NULL, fn_17_15A44, fn_17_15A44, fn_17_15A44, fn_17_15A44 },
	},
};
static const MpvFn mpvhdec_fn2B0[2][5] = {
	{ NULL, NULL, fn_17_21178, fn_17_21178, NULL },
	{ NULL, NULL, fn_17_1586C, fn_17_1580C, NULL },
};
static const MpvFn mpvhdec_fn2AC[2][5] = {
	{ NULL, NULL, NULL, fn_17_210C4, NULL },
	{ NULL, NULL, NULL, fn_17_157AC, NULL },
};
static const MpvFn mpvhdec_fn2B4[2][5] = {
	{ NULL, NULL, NULL, fn_17_20FEC, NULL },
	{ NULL, NULL, NULL, fn_17_15728, NULL },
};

s32 mpvhdec_GetCurDelim(CriStream* sj);
s32 mpvhdec_GetCodec(MPV mpv, CriChunk* ck);
s32 mpvhdec_DecShcSj(MPV mpv, CriStream* sj);
void fn_17_198EC(MPV mpv);
void fn_17_198BC(MPV mpv);
void fn_17_19818(MPV mpv);
s32 mpvhdec_DecGscSj(MPV mpv, CriStream* sj);
s32 mpvhdec_DecPscSj(MPV mpv, CriStream* sj);
s32 mpvhdec_DecEscSj(MPV mpv, CriStream* sj);
s32 mpvhdec_DecUdscSj(MPV mpv, CriStream* sj);
s32 mpvhdec_AnalyUd(MPV mpv, u8* buf, s32 len);
s32 mpvhdec_DecSeqUdsc(MPV mpv, u8* buf, s32 len);
s32 fn_17_18620(MPV mpv, CriStream* sj);
s32 mpvhdec_RecoverSj(MPV mpv, s32 mask, CriStream* sj);
s32 fn_17_183B0(CriStream* sj, s32 id, s32 len);
void fn_17_18188(MPV mpv, CriStream* sj);

void MPV_SetUsrSj(MPV mpv, s32 sc, CriStream* sj, MpvUsrFn func, void* obj)
{
	MpvUsrSj* usr;

	usr       = &mpv->usrsj[sc];
	usr->sj   = sj;
	usr->func = func;
	usr->obj  = obj;
}

void MPV_SetPicUsrBuf(MPV mpv, u8* buf, s32 siz)
{
	mpv->picusr    = buf;
	mpv->picusrsiz = siz;
	mpv->picusrlen = 0;
}

void MPV_GetPicUsr(MPV mpv, u8** buf, s32* len)
{
	if (buf != NULL) {
		*buf = mpv->picusr;
	}
	if (len != NULL) {
		*len = mpv->picusrlen;
	}
}

s32 MPV_DecodePicAtrSj(MPV mpv, CriStream* sj)
{
	CriChunk ck;
	s32 err;
	s32 dlm;

	if (MPVLIB_CheckHn(mpv) != 0) {
		return MPVERR_SetCode(NULL, MPVHDEC_ERR_DECODE);
	}
	mpv->picusrlen = 0;
	sj->vtbl->read(sj, 1, 0x7FFFFFFF, &ck);
	sj->vtbl->unget(sj, 1, &ck);
	if (mpvhdec_GetCodec(mpv, &ck) == MPV_CODEC_ALT) {
		return fn_17_2F104(mpv, sj);
	}
	for (;;) {
		err = mpvhdec_RecoverSj(mpv, MPVHDEC_DLM_ALL, sj);
		if (err != 0) {
			return MPVERR_SetCode(mpv, err);
		}
		dlm = mpvhdec_GetCurDelim(sj);
		if (dlm == 0 || (dlm & (MPV_DLM_SLICE | MPV_DLM_SLICE1))) {
			break;
		}
		switch (dlm) {
			case MPV_DLM_SEQ:
				mpvhdec_DecShcSj(mpv, sj);
				break;
			case MPV_DLM_GOP:
				mpvhdec_DecGscSj(mpv, sj);
				break;
			case MPV_DLM_PIC:
				mpvhdec_DecPscSj(mpv, sj);
				break;
			case MPV_DLM_EXT:
				mpvhdec_DecEscSj(mpv, sj);
				break;
			case MPV_DLM_UD:
				mpvhdec_DecUdscSj(mpv, sj);
				break;
		}
	}
	return err;
}

s32 mpvhdec_GetCurDelim(CriStream* sj)
{
	CriChunk ck;

	sj->vtbl->read(sj, 1, 0x7FFFFFFF, &ck);
	sj->vtbl->unget(sj, 1, &ck);
	if (ck.size < 4) {
		return 0;
	}
	return MPV_CheckDelim((u8*)ck.addr);
}

s32 MPV_DecodePicAtr(MPV mpv, CriChunk* ck, s32* nbyte)
{
	s32 ret;
	CriStream* sj;

	sj = fn_80220A04(ck->addr, ck->size);
	if (sj == NULL) {
		return -1;
	}
	ret    = MPV_DecodePicAtrSj(mpv, sj);
	*nbyte = ck->size - sj->vtbl->get(sj, 1);
	sj->vtbl->destroy(sj);
	return ret;
}

s32 mpvhdec_GetCodec(MPV mpv, CriChunk* ck)
{
	u8* ptr;
	s32 dlm;

	if (mpv->codec != MPV_CODEC_UNKNOWN) {
		return mpv->codec;
	}
	ptr = MPV_SearchDelim((u8*)ck->addr, ck->size, MPV_DLM_SEQ);
	if (ptr == NULL) {
		return mpv->codec;
	}
	ptr += 4;
	ptr = MPV_SearchDelim(ptr, ck->size - (ptr - (u8*)ck->addr), MPVHDEC_DLM_ALL);
	if (ptr == NULL) {
		return mpv->codec;
	}
	dlm = MPV_CheckDelim(ptr);
	if (dlm & MPV_DLM_EXT) {
		mpv->codec = MPV_CODEC_ALT;
	} else if (dlm != 0) {
		mpv->codec = MPV_CODEC_MPEG1;
	}
	return mpv->codec;
}

s32 mpvhdec_DecShcSj(MPV mpv, CriStream* sj)
{
	CriChunk rest;
	u32* p;
	s32 pos;
	u32 cur;
	u32 nxt;
	u32 v;
	s32 i;

	mpv->lastsc = MPV_SC_SEQ;
	sj->vtbl->read(sj, 1, 0x7FFFFFFF, &mpv->ck);
	MPVHDEC_BS_INIT(mpv->ck.addr);
	MPVHDEC_BS_GET(mpv->atr.width, 12);
	MPVHDEC_BS_GET(mpv->atr.height, 12);
	MPVHDEC_BS_GET(mpv->aspect, 4);
	MPVHDEC_BS_GET(v, 4);
	mpv->atr.frate = v;
	MPVHDEC_BS_GET(mpv->bitrate, 18);
	MPVHDEC_BS_SKIP(1);
	MPVHDEC_BS_GET(mpv->vbvsiz, 10);
	MPVHDEC_BS_GET1(mpv->cpf);
	MPVHDEC_BS_GET1(v);
	if (v != 0) {
		for (i = 0; i < 64; i++) {
			MPVHDEC_BS_GET(v, 8);
			mpv->iqmat[lbl_17_bss_4EC8[i]] = v;
		}
	} else {
		fn_17_198EC(mpv);
	}
	MPVHDEC_BS_GET1(v);
	if (v != 0) {
		for (i = 0; i < 64; i++) {
			MPVHDEC_BS_GET(v, 8);
			mpv->nqmat[lbl_17_bss_4EC8[i]] = v;
		}
	} else {
		fn_17_198BC(mpv);
	}
	mpv->atr.mbw = (mpv->atr.width + 15) >> 4;
	mpv->atr.mbh = (mpv->atr.height + 15) >> 4;
	mpv->lastmb  = mpv->atr.mbh * mpv->atr.mbw - 1;
	fn_17_19818(mpv);
	MPVHDEC_BS_END(mpv, sj);
	return 0;
}

void fn_17_198EC(MPV mpv)
{
	UTY_MemcpyDword(mpv->iqmat, lbl_17_bss_4E88, sizeof(mpv->iqmat) / 4);
}

void fn_17_198BC(MPV mpv)
{
	UTY_MemsetDword(mpv->nqmat, 0x10101010, sizeof(mpv->nqmat) / 4);
}

void fn_17_19818(MPV mpv)
{
	u8* pos;
	u8* end;
	s32 y;
	s32 x;
	s32 mbw;
	s32 alt;

	mbw = mpv->atr.mbw;
	alt = mpv->cond[6] != MPVHDEC_FN_DEFAULT;
	if (mbw * mpv->atr.mbh < MPVHDEC_MBPOS_MAX) {
		pos = mpv->mbpos;
		y   = 0;
		end = pos + sizeof(mpv->mbpos);
		x   = 0;
		for (; pos < end; pos += 2) {
			if (x >= mbw) {
				x = 0;
				y++;
			}
			pos[0] = y;
			pos[1] = x;
			x++;
		}
		mpv->mbfn = mpvhdec_mbfn[alt];
	} else {
		mpv->mbfn = mpvhdec_mbfn_big[alt];
	}
}

s32 mpvhdec_DecGscSj(MPV mpv, CriStream* sj)
{
	CriChunk rest;
	u32* p;
	s32 pos;
	u32 cur;
	u32 nxt;
	u32 v;

	mpv->lastsc = MPV_SC_GOP;
	mpv->atr.seqid++;
	sj->vtbl->read(sj, 1, 0x7FFFFFFF, &mpv->ck);
	MPVHDEC_BS_INIT(mpv->ck.addr);
	MPVHDEC_BS_GET(v, 25);
	mpv->atr.frm  = v & 0x3F;
	mpv->atr.sec  = (v >> 6) & 0x3F;
	mpv->atr.min  = (v >> 13) & 0x3F;
	mpv->atr.hour = (v >> 19) & 0x1F;
	mpv->atr.drop = v >> 24;
	MPVHDEC_BS_GET1(mpv->closedgop);
	MPVHDEC_BS_GET1(mpv->brokenlink);
	MPVHDEC_BS_END(mpv, sj);
	return 0;
}

s32 mpvhdec_DecPscSj(MPV mpv, CriStream* sj)
{
	CriChunk rest;
	u32* p;
	s32 pos;
	u32 cur;
	u32 nxt;
	u32 v;
	s32 ptype;
	s32 alt;
	s32 mode;

	mpv->lastsc = MPV_SC_PIC;
	sj->vtbl->read(sj, 1, 0x7FFFFFFF, &mpv->ck);
	MPVHDEC_BS_INIT(mpv->ck.addr);
	MPVHDEC_BS_GET(mpv->atr.tref, 10);
	MPVHDEC_BS_GET(v, 3);
	mpv->atr.ptype = v;
	MPVHDEC_BS_GET(mpv->vbvdelay, 16);
	ptype = mpv->atr.ptype;
	if (ptype == MPVHDEC_PTYPE_P || ptype == MPVHDEC_PTYPE_B) {
		MPVHDEC_BS_GET1(mpv->fwd.fullpel);
		MPVHDEC_BS_GET(v, 3);
		v              = v - 1;
		mpv->fwd.rsize = v;
		mpv->fwd.shift = 27 - v;
		mpv->fwd.f     = 1 << v;
	}
	if (ptype == MPVHDEC_PTYPE_B) {
		MPVHDEC_BS_GET1(mpv->bwd.fullpel);
		MPVHDEC_BS_GET(v, 3);
		v              = v - 1;
		mpv->bwd.rsize = v;
		mpv->bwd.shift = 27 - v;
		mpv->bwd.f     = 1 << v;
	}
	alt        = mpv->cond[6] != MPVHDEC_FN_DEFAULT;
	mode       = mpv->cond[4];
	mpv->picfn = mpvhdec_picfn[ptype];
	mpv->fn298 = mpvhdec_fn298[alt][ptype];
	mpv->fn29C = fn_17_142D4;
	mpv->fn2A0 = fn_17_14228;
	mpv->fn2A4 = mpvhdec_fn2A4[mode][alt][ptype];
	mpv->fn2AC = mpvhdec_fn2AC[alt][ptype];
	mpv->fn2B0 = mpvhdec_fn2B0[alt][ptype];
	mpv->fn2B4 = mpvhdec_fn2B4[alt][ptype];
	mpv->fn2A8 = mpv->fn2B0;
	/* extra_bit_picture and extra_information_picture */
	for (;;) {
		if ((cur >> 31) == 0) {
			MPVHDEC_BS_SKIP(1);
			break;
		}
		MPVHDEC_BS_SKIP(9);
		if (mpv->ck.size <= MPVHDEC_BS_PTR() - (u8*)mpv->ck.addr) {
			return MPVHDEC_ERR_EXTRA;
		}
	}
	MPVHDEC_BS_END(mpv, sj);
	return 0;
}

s32 mpvhdec_DecEscSj(MPV mpv, CriStream* sj)
{
	CriChunk rest;
	u32* p;
	s32 pos;
	u32 cur;
	u32 nxt;

	sj->vtbl->read(sj, 1, 0x7FFFFFFF, &mpv->ck);
	MPVHDEC_BS_INIT(mpv->ck.addr);
	MPVHDEC_BS_END(mpv, sj);
	MPV_GoNextDelimSj(sj);
	return 0;
}

s32 mpvhdec_DecUdscSj(MPV mpv, CriStream* sj)
{
	CriChunk rest;
	u32* p;
	s32 pos;
	u32 cur;
	u32 nxt;
	s32 ret;

	sj->vtbl->read(sj, 1, 0x7FFFFFFF, &mpv->ck);
	MPVHDEC_BS_INIT(mpv->ck.addr);
	ret = mpvhdec_AnalyUd(mpv, (u8*)mpv->ck.addr, mpv->ck.size);
	MPVHDEC_BS_END(mpv, sj);
	MPV_GoNextDelimSj(sj);
	return ret;
}

s32 mpvhdec_AnalyUd(MPV mpv, u8* buf, s32 len)
{
	CriChunk ck0;
	CriChunk ck1;
	CriStream* usrsj;
	s32 sc;
	s32 n;
	s32 ret;
	s32 err;

	ret = 0;
	err = 0;
	n   = 4;
	sc  = mpv->lastsc;
	for (; n < len - 3; n++) {
		if (MPV_CheckDelim(buf + n) != 0) {
			break;
		}
	}
	if (n == len - 3) {
		err = -1;
	}
	if (sc == MPV_SC_SEQ) {
		ret = mpvhdec_DecSeqUdsc(mpv, buf, n);
	}
	usrsj = mpv->usrsj[sc].sj;
	if (usrsj != NULL) {
		usrsj->vtbl->read(usrsj, 0, n, &ck0);
		memcpy(ck0.addr, buf, ck0.size);
		usrsj->vtbl->put(usrsj, 1, &ck0);
		if (ck0.size < n) {
			usrsj->vtbl->read(usrsj, 0, n - ck0.size, &ck1);
			memcpy(ck1.addr, buf + ck0.size, ck1.size);
			usrsj->vtbl->put(usrsj, 1, &ck1);
		}
		if (mpv->usrsj[sc].func != NULL) {
			mpv->usrsj[sc].func(mpv->usrsj[sc].obj, sc);
		}
	}
	if (sc == MPV_SC_PIC && mpv->picusr != NULL) {
		mpv->picusrlen = n < mpv->picusrsiz ? n : mpv->picusrsiz;
		memcpy(mpv->picusr, buf, mpv->picusrlen);
	}
	if (ret != 0) {
		err = ret;
	}
	return err;
}

s32 mpvhdec_DecSeqUdsc(MPV mpv, u8* buf, s32 len)
{
	char* str;
	s32 ret;
	s32 i;

	ret = 0;
	for (i = 0; i < len - 4; i++) {
		str = (char*)&buf[i + 4];
		if (strncmp(str, "IDCPREC", 7) == 0) {
			if (atoi(str + 16) == 0) {
				mpv->unk12E4 = 0;
			} else {
				mpv->unk12E4 = 3;
			}
		}
		if (strncmp(str, "STCCODE", 7) == 0) {
			mpv->unk12D8 = atoi(str + 16);
			mpv->unk12DC = atoi(str + 24);
			mpv->unk12E0 = atoi(str + 32);
		}
		if (MPV_CheckDelim((u8*)str) != 0) {
			break;
		}
	}
	if (mpv->unk12E4 == 0) {
		mpv->unk12E8 = fn_17_25ADC;
		mpv->unk12F8 = lbl_17_bss_69E0;
		mpv->unk12FC = lbl_17_bss_69DC;
	} else {
		mpv->unk12E8 = fn_17_29D0C;
		mpv->unk12F8 = lbl_17_bss_69D8;
		mpv->unk12FC = lbl_17_bss_69D4;
	}
	if (mpv->unk12D8 == MPVHDEC_STC_OFF) {
		ret = -1;
	} else {
		if (mpv->unk12E4 == 0) {
			mpv->unk12E8 = fn_17_25ADC;
		} else {
			mpv->unk12E8 = fn_17_29D0C;
		}
		mpv->unk12EC = fn_17_21644;
	}
	return ret;
}

s32 MPVHDEC_GoNextDelim(u8** ptr, s32* len, s32* nbyte)
{
	u8* dlmp;
	s32 dlm;
	s32 n;

	dlmp = MPV_SearchDelim(*ptr, *len, MPVHDEC_DLM_ALL);
	if (dlmp == NULL) {
		n   = *len;
		dlm = 0;
	} else {
		dlm = MPV_CheckDelim(dlmp);
		n   = dlmp - *ptr;
	}
	*ptr += n;
	*len -= n;
	*nbyte += n;
	return dlm;
}

s32 MPV_GoNextDelimSj(CriStream* sj)
{
	CriChunk ck;
	CriChunk rest;
	u8* ptr;
	s32 dlm;

	for (;;) {
		sj->vtbl->read(sj, 1, 0x7FFFFFFF, &ck);
		if (ck.size < 4) {
			sj->vtbl->unget(sj, 1, &ck);
			dlm = 0;
			break;
		}
		ptr = MPV_SearchDelim((u8*)ck.addr, ck.size, MPVHDEC_DLM_ALL);
		if (ptr == NULL) {
			fn_80221824(&ck, ck.size - 3, &ck, &rest);
			sj->vtbl->put(sj, 0, &ck);
			sj->vtbl->unget(sj, 1, &rest);
		} else {
			dlm = MPV_CheckDelim(ptr);
			fn_80221824(&ck, ptr - (u8*)ck.addr, &ck, &rest);
			sj->vtbl->put(sj, 0, &ck);
			sj->vtbl->unget(sj, 1, &rest);
			break;
		}
	}
	return dlm;
}

/* Decodes the slices of the current picture (GameCube only). */
s32 fn_17_18620(MPV mpv, CriStream* sj)
{
	CriChunk ck;
	s32 err;

	mpv->unk12F4 = mpv->cond[7];
	for (;;) {
		err = mpvhdec_RecoverSj(mpv, MPVHDEC_DLM_ALL, sj);
		if (err != 0) {
			return MPVERR_SetCode(mpv, err);
		}
		sj->vtbl->read(sj, 1, 0x7FFFFFFF, &ck);
		sj->vtbl->unget(sj, 1, &ck);
		if (ck.size < 4 || !(MPV_CheckDelim((u8*)ck.addr) & MPV_DLM_SLICE)) {
			break;
		}
		fn_17_18188(mpv, sj);
	}
	return 0;
}

/*
 * Moves sj to the next start code of a kind in mask. The name follows the
 * PS2 function at this place of the file (HYPOTHESIS).
 */
s32 mpvhdec_RecoverSj(MPV mpv, s32 mask, CriStream* sj)
{
	s32 skip;
	s32 err;
	s32 ret;
	s32 dlm;

	skip = mpv->cond[1];
	if (mpv->unk12C0 != 0) {
		mpv->unk12C0 = 0;
		mpv->unk12C4++;
		mpv->err.unkC++;
		if (skip == 0) {
			return MPVHDEC_ERR_NODLM;
		}
		mpv->err.unk10++;
	}
	ret = MPVHDEC_ERR_SKIPDLM;
	if (skip == 0) {
		ret = MPVHDEC_ERR_NODLM;
	}
	err = ret;
	do {
		dlm = MPV_GoNextDelimSj(sj);
		if (dlm == 0) {
			break;
		}
		if (dlm & mask) {
			err = 0;
			break;
		}
	} while (fn_17_183B0(sj, 1, 4) == 4);
	return err;
}

/* Moves up to len bytes from lane id of sj to the other lane (GameCube only). */
s32 fn_17_183B0(CriStream* sj, s32 id, s32 len)
{
	CriChunk ck;
	s32 to;

	to = (id == 0) ? 1 : 0;
	sj->vtbl->read(sj, id, len, &ck);
	sj->vtbl->put(sj, to, &ck);
	return ck.size;
}

/* Decodes a slice header, then the slice (GameCube only). */
void fn_17_18188(MPV mpv, CriStream* sj)
{
	CriChunk rest;
	u32* p;
	s32 pos;
	u32 cur;
	u32 nxt;
	u32 v;

	sj->vtbl->read(sj, 1, 0x7FFFFFFF, &mpv->ck);
	MPVHDEC_BS_INIT_SC(mpv->ck.addr);
	MPVHDEC_BS_GET32(v);
	mpv->mbaddr = ((u8)v - 1) * mpv->atr.mbw - 1;
	MPVHDEC_BS_GET(mpv->qscale, 5);
	fn_17_1689C(&mpv->fwd);
	fn_17_1689C(&mpv->bwd);
	fn_17_16888(mpv);
	/* extra_bit_slice and extra_information_slice */
	for (;;) {
		if ((cur >> 31) == 0) {
			MPVHDEC_BS_SKIP(1);
			break;
		}
		MPVHDEC_BS_SKIP(9);
		if (mpv->ck.size <= MPVHDEC_BS_PTR() - (u8*)mpv->ck.addr) {
			return;
		}
	}
	MPVHDEC_BS_END(mpv, sj);
	((void (*)(MPV, CriStream*))mpv->picfn)(mpv, sj);
}
