/*
 * CRI MPV macroblock layer of the GameCube decoder for movieD.
 *
 * Decodes the slices of a picture: macroblock addresses, types, motion
 * vectors and coded block patterns, calls the coefficient decoders and the
 * inverse DCT, and writes the predicted and reconstructed macroblocks to the
 * picture buffers. The GameCube decoder has no PS2 counterpart (the PS2
 * build decodes with its IPU), so the functions keep their address names and
 * the file name is inferred. The bit stream syntax follows ISO/IEC 11172-2;
 * offsets, tables and error codes are VERIFIED from the retail code.
 */
#include "types.h"
#include "cri/mpv.h"
#include "cri/sj.h"

typedef struct {
	s32 quot;
	s32 rem;
} div_t;

div_t div(s32 num, s32 den);
void* memcpy(void* dst, const void* src, u32 n);
void UTY_MemcpyDword(void* dst, const void* src, u32 n);

/* Shapes of the MpvObj decoder functions called here. */
typedef void (*MpvMbPosFn)(MPV mpv, s32 mbaddr, MpvMbPos* pos, MpvPlane* pl);
typedef void (*MpvMbFn)(MPV mpv);
typedef s32 (*MpvBlkFn)(MPV mpv, MpvBlk* blk);
typedef void (*MpvMcFn)(MpvMc* mc);
typedef void (*MpvCbFn)(s32 obj);
typedef void (*MpvSkipFn)(MPV mpv, s32 n);

/* Tables and work areas of the library, at the start of the locked cache. */
typedef struct MpvVlcTbl {
	void* tbl; /* 0x0 */
	s32 bits;  /* 0x4 */
} MpvVlcTbl;

typedef struct MpvLcTbl {
	u16 mask[16]; /* 0x000 */
	s8 scan[64];  /* 0x020 (zigzag scan in the inverse DCT order) */
	u8 unk60[0x160 - 0x60];
	u8 unk160[0x20];  /* 0x160 */
	MpvVlcTbl vlc[6]; /* 0x180 */
} MpvLcTbl;

/* Rest of the GameCube decoder core. */
void fn_17_11454(s8* src, s8* dst);
void fn_17_115A4(s8* blkst);
void fn_17_11950(s8* blkst);
void fn_17_1BE48(MpvMc* mc);
void fn_17_1BF78(MpvMc* mc);
void fn_17_1C364(MpvMc* mc);
void fn_17_1C694(MpvMc* mc);
void fn_17_1CAE4(MpvMc* mc);
void fn_17_2F0D0(MpvMc* mc);

void fn_17_13DEC(u8* work);
void fn_17_1689C(MpvMv* mv);
void fn_17_16888(MPV mpv);
s32 fn_17_166EC(MpvBs* bs, MpvMv* mv, s32* out, s32* pred);

extern s16* lbl_17_bss_69E4; /* coded_block_pattern */
extern s16* lbl_17_bss_69E8; /* motion_code, long codes */
extern s16* lbl_17_bss_69EC; /* motion_code, short codes */
extern s16* lbl_17_bss_69F0; /* macroblock_type of B pictures */
extern s16* lbl_17_bss_69F4; /* macroblock_type of P pictures */
extern s16* lbl_17_bss_69F8; /* macroblock_address_increment of B pictures */
extern s16* lbl_17_bss_69FC;
extern s16* lbl_17_bss_6A00; /* macroblock_address_increment of P pictures */
extern s16* lbl_17_bss_6A04;
extern s16* lbl_17_bss_6A08; /* macroblock_address_increment of I and D pictures */
extern s16* lbl_17_bss_6A0C;
extern u8* lbl_17_bss_69BC;
extern u8* lbl_17_bss_69C0;
extern u8* lbl_17_bss_69C4;
extern u8* lbl_17_bss_69C8;
extern u8* lbl_17_bss_69CC;
extern u8* lbl_17_bss_69D0;

/* Clears the 0x100 bytes of the coefficients of one block at p, advancing p. */
#define MPVDEC_CLR_BLK(p)                                                                          \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0;                                                                                  \
	*(p)++ = 0.0

/* Stores the eight rows of the 8x8 block at s from d on, pitch bytes apart,
   advancing s. */
#define MPVDEC_PUT_BLK(d, s, pitch)                                                                \
	*(f64*)(d) = *(s)++;                                                                           \
	(d) += (pitch);                                                                                \
	*(f64*)(d) = *(s)++;                                                                           \
	(d) += (pitch);                                                                                \
	*(f64*)(d) = *(s)++;                                                                           \
	(d) += (pitch);                                                                                \
	*(f64*)(d) = *(s)++;                                                                           \
	(d) += (pitch);                                                                                \
	*(f64*)(d) = *(s)++;                                                                           \
	(d) += (pitch);                                                                                \
	*(f64*)(d) = *(s)++;                                                                           \
	(d) += (pitch);                                                                                \
	*(f64*)(d) = *(s)++;                                                                           \
	(d) += (pitch);                                                                                \
	*(f64*)(d) = *(s)++

/* Same for the two blocks at sl and sr side by side, advancing sl and sr. */
#define MPVDEC_PUT_BLK2(dl, dr, sl, sr, pitch)                                                     \
	*(f64*)(dl) = *(sl)++;                                                                         \
	*(f64*)(dr) = *(sr)++;                                                                         \
	(dl) += (pitch);                                                                               \
	(dr) += (pitch);                                                                               \
	*(f64*)(dl) = *(sl)++;                                                                         \
	*(f64*)(dr) = *(sr)++;                                                                         \
	(dl) += (pitch);                                                                               \
	(dr) += (pitch);                                                                               \
	*(f64*)(dl) = *(sl)++;                                                                         \
	*(f64*)(dr) = *(sr)++;                                                                         \
	(dl) += (pitch);                                                                               \
	(dr) += (pitch);                                                                               \
	*(f64*)(dl) = *(sl)++;                                                                         \
	*(f64*)(dr) = *(sr)++;                                                                         \
	(dl) += (pitch);                                                                               \
	(dr) += (pitch);                                                                               \
	*(f64*)(dl) = *(sl)++;                                                                         \
	*(f64*)(dr) = *(sr)++;                                                                         \
	(dl) += (pitch);                                                                               \
	(dr) += (pitch);                                                                               \
	*(f64*)(dl) = *(sl)++;                                                                         \
	*(f64*)(dr) = *(sr)++;                                                                         \
	(dl) += (pitch);                                                                               \
	(dr) += (pitch);                                                                               \
	*(f64*)(dl) = *(sl)++;                                                                         \
	*(f64*)(dr) = *(sr)++;                                                                         \
	(dl) += (pitch);                                                                               \
	(dr) += (pitch);                                                                               \
	*(f64*)(dl) = *(sl)++;                                                                         \
	*(f64*)(dr) = *(sr)++

/* Bit reader of the slice data, in the locals cur, nxt, pos and p (see MpvBs). */
#define MPVDEC_BS_SKIP(n)                                                                          \
	pos += (n);                                                                                    \
	if (pos >= 32) {                                                                               \
		pos -= 32;                                                                                 \
		cur = nxt << pos;                                                                          \
		nxt = *p++;                                                                                \
	} else {                                                                                       \
		cur <<= (n);                                                                               \
	}

/* Starts the bit reader at bit ofs of the byte at adr. */
#define MPVDEC_BS_INIT(adr, ofs)                                                                   \
	p   = (u32*)((u32)(adr) & ~3);                                                                 \
	pos = ((u32)(adr) - (u32)p) * 8;                                                               \
	cur = p[0];                                                                                    \
	nxt = p[1];                                                                                    \
	p += 2;                                                                                        \
	cur <<= pos;                                                                                   \
	MPVDEC_BS_SKIP(ofs)

#define MPVDEC_BS_PEEK(v, n)                                                                       \
	v = cur >> (32 - (n));                                                                         \
	if (pos > 32 - (n)) {                                                                          \
		v |= nxt >> (64 - (n) - pos);                                                              \
	}

#define MPVDEC_BS_GET(v, n)                                                                        \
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

#define MPVDEC_BS_GET1(v)                                                                          \
	v = cur >> 31;                                                                                 \
	if (pos == 31) {                                                                               \
		cur = nxt;                                                                                 \
		pos = 0;                                                                                   \
		nxt = *p++;                                                                                \
	} else {                                                                                       \
		cur <<= 1;                                                                                 \
		pos++;                                                                                     \
	}

#define MPVDEC_BS_SAVE(bs)                                                                         \
	(bs)->cur = cur;                                                                               \
	(bs)->nxt = nxt;                                                                               \
	(bs)->pos = pos;                                                                               \
	(bs)->ptr = p

#define MPVDEC_BS_LOAD(bs)                                                                         \
	cur = (bs)->cur;                                                                               \
	nxt = (bs)->nxt;                                                                               \
	pos = (bs)->pos;                                                                               \
	p   = (bs)->ptr

/* Bytes of the slice chunk before the bit reader, ofs being pos & 7. */
#define MPVDEC_BS_USED(mpv, ofs) ((u8*)(p - 2) + ((pos - (ofs) + 7) >> 3) - (u8*)(mpv)->ck.addr)

/*
 * Gives back the chunk before the bit reader and gets the rest of the slice
 * data, keeping the bit offset ofs.
 */
#define MPVDEC_BS_REFILL(mpv, sj, ofs)                                                             \
	fn_80221824(&(mpv)->ck, MPVDEC_BS_USED(mpv, ofs), &(mpv)->ck, &next);                          \
	(sj)->vtbl->put((sj), 0, &(mpv)->ck);                                                          \
	(sj)->vtbl->unget((sj), 1, &next);                                                             \
	(sj)->vtbl->read((sj), 1, 0x7FFFFFFF, &(mpv)->ck);                                             \
	MPVDEC_BS_INIT((mpv)->ck.addr, ofs)

/* Gives back the chunk before the bit reader, keeping its bit offset. */
#define MPVDEC_BS_END(mpv, sj)                                                                     \
	(mpv)->bitofs = pos & 7;                                                                       \
	fn_80221824(&(mpv)->ck, MPVDEC_BS_USED(mpv, (mpv)->bitofs), &(mpv)->ck, &rest);                \
	(sj)->vtbl->put((sj), 0, &(mpv)->ck);                                                          \
	(sj)->vtbl->unget((sj), 1, &rest)

/*
 * macroblock_address_increment: adds it to mpv->mbaddr, sets mpv->mbtype
 * from the same table entry and gives the number of macroblocks advanced in
 * n, or -2 past the last macroblock or on an invalid code. The codes of n
 * bits starting with zeros up to bit hi are in tlong, the others in tshort.
 */
#define MPVDEC_DEC_MBA(mpv, n, nb, hi, tshort, tlong)                                              \
	prev = (mpv)->mbaddr;                                                                          \
	for (;;) {                                                                                     \
		MPVDEC_BS_PEEK(v, nb);                                                                     \
		if ((v >> (hi)) == 0) {                                                                    \
			e = (tlong)[v];                                                                        \
		} else {                                                                                   \
			e = (tshort)[v >> 6];                                                                  \
		}                                                                                          \
		MPVDEC_BS_SKIP(e & 0xF);                                                                   \
		inc = (u8)(e >> 2) >> 2;                                                                   \
		if (inc == MPVDEC_MBA_STUFFING) {                                                          \
			continue;                                                                              \
		}                                                                                          \
		if (inc == MPVDEC_MBA_ESCAPE) {                                                            \
			(mpv)->mbaddr += 33;                                                                   \
			continue;                                                                              \
		}                                                                                          \
		if (inc == MPVDEC_MBA_INVALID) {                                                           \
			n = MPVDEC_ERR_MBA;                                                                    \
			break;                                                                                 \
		}                                                                                          \
		(mpv)->mbaddr += inc;                                                                      \
		(mpv)->mbtype = e >> 10;                                                                   \
		if ((mpv)->mbaddr > (mpv)->lastmb) {                                                       \
			n = MPVDEC_ERR_MBA;                                                                    \
		} else {                                                                                   \
			n = (mpv)->mbaddr - prev;                                                              \
		}                                                                                          \
		break;                                                                                     \
	}

/*
 * Decodes a variable length code of up to n bits with the table tbl, whose
 * entries hold the length in the low byte: macroblock_type goes to
 * mpv->mbtype and coded_block_pattern to the top of mpv->cbp.
 */
#define MPVDEC_DEC_MBTYPE(mpv, n, tbl)                                                             \
	MPVDEC_BS_PEEK(c, n);                                                                          \
	e             = (tbl)[c];                                                                      \
	(mpv)->mbtype = e >> 8;                                                                        \
	MPVDEC_BS_SKIP(e & 0xFF)

#define MPVDEC_DEC_CBP(mpv, tbl)                                                                   \
	MPVDEC_BS_PEEK(c, 9);                                                                          \
	e          = (tbl)[c];                                                                         \
	(mpv)->cbp = (e >> 4) << 20;                                                                   \
	MPVDEC_BS_SKIP(e & 0xFF)

/* Calls the cond[8] function every cond[7] macroblocks. */
#define MPVDEC_CALL_MBCB(mpv)                                                                      \
	if (--(mpv)->mbcnt <= 0) {                                                                     \
		(mpv)->mbcnt = (mpv)->cond[7];                                                             \
		((MpvCbFn)(mpv)->cond[8])((mpv)->cond[9]);                                                 \
	}

/* Macroblock address increment codes beyond 1 to 33. */
#define MPVDEC_MBA_STUFFING 0x22
#define MPVDEC_MBA_ESCAPE   0x23
#define MPVDEC_MBA_INVALID  0x24

/* Error of MPVDEC_DEC_MBA. */
#define MPVDEC_ERR_MBA (-2)

/* MpvObj.mbtype flags. */
#define MPVDEC_MB_INTRA   0x01
#define MPVDEC_MB_PATTERN 0x02
#define MPVDEC_MB_BWD     0x04
#define MPVDEC_MB_FWD     0x08
#define MPVDEC_MB_QUANT   0x10
#define MPVDEC_MB_TYPE    0x20 /* macroblock_type known from the address code */

/* Bit masks of 16 to 1 bits. */
static const u16 mpvdec_mask[16] = {
	0xFFFF,
	0x7FFF,
	0x3FFF,
	0x1FFF,
	0x0FFF,
	0x07FF,
	0x03FF,
	0x01FF,
	0x00FF,
	0x007F,
	0x003F,
	0x001F,
	0x000F,
	0x0007,
	0x0003,
	0x0001,
};

/* Zigzag scan order (ISO/IEC 11172-2 2.4.4.1). */
static const s8 mpvdec_zigzag[64] = {
	0,
	1,
	8,
	16,
	9,
	2,
	3,
	10,
	17,
	24,
	32,
	25,
	18,
	11,
	4,
	5,
	12,
	19,
	26,
	33,
	40,
	48,
	41,
	34,
	27,
	20,
	13,
	6,
	7,
	14,
	21,
	28,
	35,
	42,
	49,
	56,
	57,
	50,
	43,
	36,
	29,
	22,
	15,
	23,
	30,
	37,
	44,
	51,
	58,
	59,
	52,
	45,
	38,
	31,
	39,
	46,
	53,
	60,
	61,
	54,
	47,
	55,
	62,
	63,
};

/* Default intra quantiser matrix (ISO/IEC 11172-2 2.4.3.2). */
static const u8 mpvdec_iqmat[64] = {
	8,
	16,
	19,
	22,
	26,
	27,
	29,
	34,
	16,
	16,
	22,
	24,
	27,
	29,
	34,
	37,
	19,
	22,
	26,
	27,
	29,
	34,
	34,
	38,
	22,
	22,
	26,
	27,
	29,
	34,
	37,
	40,
	22,
	26,
	27,
	29,
	32,
	35,
	40,
	48,
	26,
	27,
	29,
	32,
	35,
	40,
	48,
	58,
	26,
	27,
	29,
	34,
	38,
	46,
	56,
	69,
	27,
	29,
	35,
	38,
	46,
	56,
	69,
	83,
};

static const u8 mpvdec_tbl160[0x20] = {
	5,
	4,
	3,
	3,
	2,
	2,
	2,
	2,
	1,
	1,
	1,
	1,
	1,
	1,
	1,
	1,
};

/* Motion compensation functions by [cond[3] != 0][half pel y][half pel x]. */
MpvMcFn lbl_17_bss_4F08[2][4];
/* Zigzag scan in the inverse DCT order. */
s8 lbl_17_bss_4EC8[64];
/* Default intra quantiser matrix in the inverse DCT order. */
u8 lbl_17_bss_4E88[64];

/* Slice data of an I picture. */
void fn_17_16E60(MPV mpv, CriStream* sj)
{
	CriChunk next;
	CriChunk rest;
	u32 cur;
	u32 nxt;
	s32 pos;
	u32* p;
	u32 v;
	u32 e;
	s32 inc;
	s32 prev;
	u32 n;
	s32 ofs;

	sj->vtbl->read(sj, 1, 0x7FFFFFFF, &mpv->ck);
	MPVDEC_BS_INIT(mpv->ck.addr, mpv->bitofs);
	for (;;) {
		MPVDEC_BS_PEEK(v, 23);
		if (v == 0) {
			break;
		}
		MPVDEC_DEC_MBA(mpv, n, 12, 8, lbl_17_bss_6A08, lbl_17_bss_6A0C);
		if (n == MPVDEC_ERR_MBA) {
			break;
		}
		if (mpv->mbtype & MPVDEC_MB_QUANT) {
			MPVDEC_BS_GET(v, 5);
			mpv->qscale = v;
		}
		MPVDEC_BS_SAVE(&mpv->bs);
		((MpvMbFn)mpv->fn29C)(mpv);
		((MpvMbFn)mpv->fn2A4)(mpv);
		MPVDEC_CALL_MBCB(mpv);
		MPVDEC_BS_LOAD(&mpv->bs);
		ofs = pos & 7;
		if (mpv->ck.size - MPVDEC_BS_USED(mpv, ofs) <= 0x800) {
			MPVDEC_BS_REFILL(mpv, sj, ofs);
		}
	}
	MPVDEC_BS_END(mpv, sj);
	MPV_GoNextDelimSj(sj);
}

/* Slice data of a P picture. */
void fn_17_168B4(MPV mpv, CriStream* sj)
{
	CriChunk next;
	CriChunk rest;
	s32 pos;
	u32 cur;
	u32 nxt;
	u32* p;
	u32 v;
	u32 c;
	u32 e;
	s32 inc;
	s32 prev;
	u32 n;
	s32 first;
	s32 err;
	s32 ofs;

	first = 1;
	sj->vtbl->read(sj, 1, 0x7FFFFFFF, &mpv->ck);
	MPVDEC_BS_INIT(mpv->ck.addr, mpv->bitofs);
	for (;;) {
		MPVDEC_BS_PEEK(v, 23);
		if (v == 0) {
			break;
		}
		MPVDEC_DEC_MBA(mpv, n, 11, 7, lbl_17_bss_6A00, lbl_17_bss_6A04);
		if (n == MPVDEC_ERR_MBA) {
			break;
		}
		if (first == 0 && n > 1) {
			((MpvSkipFn)mpv->fn298)(mpv, n);
			fn_17_1689C(&mpv->fwd);
			fn_17_16888(mpv);
		}
		if (!(mpv->mbtype & MPVDEC_MB_TYPE)) {
			MPVDEC_DEC_MBTYPE(mpv, 5, lbl_17_bss_69F4);
		}
		if (mpv->mbtype & MPVDEC_MB_QUANT) {
			MPVDEC_BS_GET(v, 5);
			mpv->qscale = v;
		}
		if (mpv->mbtype & MPVDEC_MB_FWD) {
			MPVDEC_BS_SAVE(&mpv->bs);
			err = fn_17_166EC(&mpv->bs, &mpv->fwd, &mpv->fwd.x, &mpv->fwd.predx);
			err |= fn_17_166EC(&mpv->bs, &mpv->fwd, &mpv->fwd.y, &mpv->fwd.predy);
			MPVDEC_BS_LOAD(&mpv->bs);
			if (err != 0) {
				break;
			}
		} else {
			fn_17_1689C(&mpv->fwd);
		}
		if (mpv->mbtype & MPVDEC_MB_PATTERN) {
			MPVDEC_DEC_CBP(mpv, lbl_17_bss_69E4);
		} else {
			mpv->cbp = 0;
		}
		MPVDEC_BS_SAVE(&mpv->bs);
		if (mpv->mbtype & MPVDEC_MB_INTRA) {
			((MpvMbFn)mpv->fn29C)(mpv);
			((MpvMbFn)mpv->fn2A4)(mpv);
		} else {
			if (mpv->cbp != 0) {
				((MpvMbFn)mpv->fn2A0)(mpv);
			}
			((MpvMbFn)mpv->fn2B0)(mpv);
			fn_17_16888(mpv);
		}
		MPVDEC_CALL_MBCB(mpv);
		MPVDEC_BS_LOAD(&mpv->bs);
		ofs = pos & 7;
		if (mpv->ck.size - MPVDEC_BS_USED(mpv, ofs) <= 0x800) {
			MPVDEC_BS_REFILL(mpv, sj, ofs);
		}
		first = 0;
	}
	MPVDEC_BS_END(mpv, sj);
	MPV_GoNextDelimSj(sj);
}

void fn_17_1689C(MpvMv* mv)
{
	mv->predx = 0;
	mv->predy = 0;
	mv->x     = 0;
	mv->y     = 0;
}

void fn_17_16888(MPV mpv)
{
	mpv->dcpred[0] = 0x400;
	mpv->dcpred[2] = 0x400;
	mpv->dcpred[1] = 0x400;
}

/*
 * motion_code and motion_r of one vector component: sets *out to the
 * vector (doubled for full pel vectors) and updates the predictor *pred.
 * Gives -1 on an invalid code.
 */
s32 fn_17_166EC(MpvBs* bs, MpvMv* mv, s32* out, s32* pred)
{
	s32 pos;
	u32 cur;
	u32 nxt;
	u32* p;
	s32 err;
	u32 v;
	s32 code;
	s32 e;
	s32 rsize;
	s32 shift;
	u32 r;
	s32 d;

	err   = 0;
	pos   = bs->pos;
	cur   = bs->cur;
	nxt   = bs->nxt;
	p     = bs->ptr;
	rsize = mv->rsize;
	shift = mv->shift;
	MPVDEC_BS_PEEK(v, 11);
	if ((v >> 7) == 0) {
		e = lbl_17_bss_69EC[v];
	} else {
		e = lbl_17_bss_69E8[v >> 6];
	}
	code = (s8)e;
	if (code == 0x7F) {
		err = -1;
	} else {
		MPVDEC_BS_SKIP((e >> 8) & 0xFF);
		if (code == 0) {
			*out = *pred;
		} else {
			if (rsize != 0) {
				MPVDEC_BS_GET(r, rsize);
				d = mv->f - 1 - r;
				code <<= rsize;
				if (code > 0) {
					code -= d;
				} else {
					code += d;
				}
			}
			code += *pred;
			*out  = (code << shift) >> shift;
			*pred = *out;
		}
		if (mv->fullpel) {
			*out <<= 1;
		}
	}
	bs->cur = cur;
	bs->nxt = nxt;
	bs->pos = pos;
	bs->ptr = p;
	return err;
}

/* Slice data of a B picture. */
void fn_17_160D8(MPV mpv, CriStream* sj)
{
	CriChunk next;
	CriChunk rest;
	s32 pos;
	u32 cur;
	u32 nxt;
	u32* p;
	u32 v;
	u32 c;
	u32 e;
	s32 inc;
	s32 prev;
	u32 n;
	s32 first;
	s32 err;
	s32 ofs;

	first = 1;
	sj->vtbl->read(sj, 1, 0x7FFFFFFF, &mpv->ck);
	MPVDEC_BS_INIT(mpv->ck.addr, mpv->bitofs);
	for (;;) {
		MPVDEC_BS_PEEK(v, 23);
		if (v == 0) {
			break;
		}
		MPVDEC_DEC_MBA(mpv, n, 11, 7, lbl_17_bss_69F8, lbl_17_bss_69FC);
		if (n == MPVDEC_ERR_MBA) {
			break;
		}
		if (first == 0 && n > 1) {
			((MpvSkipFn)mpv->fn298)(mpv, n);
			fn_17_16888(mpv);
		}
		if (!(mpv->mbtype & MPVDEC_MB_TYPE)) {
			MPVDEC_DEC_MBTYPE(mpv, 6, lbl_17_bss_69F0);
		}
		if (mpv->mbtype & MPVDEC_MB_QUANT) {
			MPVDEC_BS_GET(v, 5);
			mpv->qscale = v;
		}
		if (mpv->mbtype & MPVDEC_MB_FWD) {
			MPVDEC_BS_SAVE(&mpv->bs);
			err = fn_17_166EC(&mpv->bs, &mpv->fwd, &mpv->fwd.x, &mpv->fwd.predx);
			err |= fn_17_166EC(&mpv->bs, &mpv->fwd, &mpv->fwd.y, &mpv->fwd.predy);
			MPVDEC_BS_LOAD(&mpv->bs);
			if (err != 0) {
				break;
			}
		}
		if (mpv->mbtype & MPVDEC_MB_BWD) {
			MPVDEC_BS_SAVE(&mpv->bs);
			err = fn_17_166EC(&mpv->bs, &mpv->bwd, &mpv->bwd.x, &mpv->bwd.predx);
			err |= fn_17_166EC(&mpv->bs, &mpv->bwd, &mpv->bwd.y, &mpv->bwd.predy);
			MPVDEC_BS_LOAD(&mpv->bs);
			if (err != 0) {
				break;
			}
		}
		if (mpv->mbtype & MPVDEC_MB_PATTERN) {
			MPVDEC_DEC_CBP(mpv, lbl_17_bss_69E4);
		} else {
			mpv->cbp = 0;
		}
		MPVDEC_BS_SAVE(&mpv->bs);
		if (mpv->mbtype & MPVDEC_MB_INTRA) {
			((MpvMbFn)mpv->fn29C)(mpv);
			((MpvMbFn)mpv->fn2A4)(mpv);
			fn_17_1689C(&mpv->fwd);
			fn_17_1689C(&mpv->bwd);
		} else {
			mpv->fn2A8 = (&mpv->fn2A8)[(mpv->mbtype & (MPVDEC_MB_FWD | MPVDEC_MB_BWD)) >> 2];
			if (mpv->cbp != 0) {
				((MpvMbFn)mpv->fn2A0)(mpv);
			}
			((MpvMbFn)mpv->fn2A8)(mpv);
			fn_17_16888(mpv);
		}
		MPVDEC_CALL_MBCB(mpv);
		MPVDEC_BS_LOAD(&mpv->bs);
		ofs = pos & 7;
		if (mpv->ck.size - MPVDEC_BS_USED(mpv, ofs) <= 0x800) {
			MPVDEC_BS_REFILL(mpv, sj, ofs);
		}
		first = 0;
	}
	MPVDEC_BS_END(mpv, sj);
	MPV_GoNextDelimSj(sj);
}

/* Slice data of a D picture (DC coefficients only). */
void fn_17_15D30(MPV mpv, CriStream* sj)
{
	CriChunk next;
	CriChunk rest;
	u32 cur;
	u32 nxt;
	s32 pos;
	u32* p;
	u32 v;
	u32 e;
	s32 inc;
	s32 prev;
	u32 n;
	s32 ofs;

	sj->vtbl->read(sj, 1, 0x7FFFFFFF, &mpv->ck);
	MPVDEC_BS_INIT(mpv->ck.addr, mpv->bitofs);
	for (;;) {
		MPVDEC_BS_PEEK(v, 23);
		if (v == 0) {
			break;
		}
		MPVDEC_DEC_MBA(mpv, n, 12, 8, lbl_17_bss_6A08, lbl_17_bss_6A0C);
		if (n == MPVDEC_ERR_MBA) {
			break;
		}
		MPVDEC_BS_SAVE(&mpv->bs);
		((MpvMbFn)mpv->fn29C)(mpv);
		((MpvMbFn)mpv->fn2A4)(mpv);
		MPVDEC_CALL_MBCB(mpv);
		MPVDEC_BS_LOAD(&mpv->bs);
		MPVDEC_BS_GET1(v);
		if (v != 1) {
			break;
		}
		ofs = pos & 7;
		if (mpv->ck.size - MPVDEC_BS_USED(mpv, ofs) <= 0x800) {
			MPVDEC_BS_REFILL(mpv, sj, ofs);
		}
	}
	MPVDEC_BS_END(mpv, sj);
	MPV_GoNextDelimSj(sj);
}

void fn_17_15CE8(void)
{
	lbl_17_bss_4F08[0][0] = fn_17_1C694;
	lbl_17_bss_4F08[0][1] = fn_17_1BF78;
	lbl_17_bss_4F08[0][2] = fn_17_1C364;
	lbl_17_bss_4F08[0][3] = fn_17_1BE48;
	lbl_17_bss_4F08[1][0] = fn_17_1C694;
	lbl_17_bss_4F08[1][1] = fn_17_1BF78;
	lbl_17_bss_4F08[1][2] = fn_17_1C364;
	lbl_17_bss_4F08[1][3] = fn_17_1C364;
}

void fn_17_15CA0(void)
{
	lbl_17_bss_4F08[0][0] = fn_17_1C694;
	lbl_17_bss_4F08[0][1] = fn_17_1BF78;
	lbl_17_bss_4F08[0][2] = fn_17_1C364;
	lbl_17_bss_4F08[0][3] = fn_17_1BE48;
	lbl_17_bss_4F08[1][0] = fn_17_1C694;
	lbl_17_bss_4F08[1][1] = fn_17_1BF78;
	lbl_17_bss_4F08[1][2] = fn_17_1C364;
	lbl_17_bss_4F08[1][3] = fn_17_1C364;
}

void fn_17_15BBC(MPV mpv)
{
	MpvBlkDst* blk;
	u8* buf;
	s32 mode;
	s32 i;

	blk  = mpv->ibuf.blk;
	buf  = mpv->bufCC0;
	mode = 4;
	if (mpv->cond[5] == 0) {
		mode = -1;
	}
	mpv->ibuf.unk0 = mode;
	for (i = 0; i < 6; i++) {
		blk[i].ptr = buf;
	}
	for (i = 0; i < 6; i++) {
		blk[i].pitch = 8;
	}
}

void fn_17_15C14(MPV mpv)
{
	fn_17_1CAE4(&mpv->mc);
	fn_17_2F0D0(&mpv->mc);
	fn_17_15BBC(mpv);
}

void fn_17_15B7C(MPV mpv)
{
	MpvBlkDst* blk;
	s32 mode;
	s32 i;

	blk  = mpv->idst.blk;
	mode = 4;
	if (mpv->cond[5] == 0) {
		mode = -1;
	}
	mpv->idst.unk0 = mode;
	for (i = 0; i < 2; i++) {
		blk[i].pitch = mpv->frm.ref[1].cpitch;
	}
	for (i = 2; i < 6; i++) {
		blk[i].pitch = mpv->frm.ref[1].ypitch;
	}
}

void fn_17_15B5C(MPV mpv)
{
	s32 mode;

	mode = 4;
	if (mpv->cond[5] == 0) {
		mode = -1;
	}
	mpv->ibuf.unk0 = mode;
	mpv->idst.unk0 = mode;
}

/*
 * Writes the inverse DCT output of the six blocks through the clip table to
 * their destinations and copies each block to out.
 */
void fn_17_158E8(s16* coef, u8* out, MpvBlkTbl* tbl, u8* clip)
{
	MpvBlkDst* blk;
	s32 i;
	s32 j;
	u8* s;
	s32 pitch;
	u8* d;

	blk = tbl->blk;
	for (i = 6; i > 0; i--) {
		d     = blk->ptr;
		pitch = blk->pitch;
		s     = d;
		blk++;
		for (j = 0; j < 8; j++) {
			d[0] = clip[coef[0]];
			d[1] = clip[coef[1]];
			d[2] = clip[coef[2]];
			d[3] = clip[coef[3]];
			d[4] = clip[coef[4]];
			d[5] = clip[coef[5]];
			d[6] = clip[coef[6]];
			d[7] = clip[coef[7]];
			coef += 8;
			d += pitch;
		}
		pitch &= ~7;
		for (j = 0; j < 8; j++) {
			((f64*)out)[j] = *(f64*)s;
			s += pitch;
		}
		out += 0x40;
	}
}

void fn_17_15A44(MPV mpv)
{
	u8* out;

	out          = mpv->frm.buf;
	mpv->frm.buf = out + 0x180;
	fn_17_158E8((s16*)mpv->buf340, out, &mpv->ibuf, mpv->clip);
}

void fn_17_15A80(MPV mpv)
{
	MpvMbPos pos;
	MpvBlkTbl* tbl;
	MpvPlane* pl;
	u8* out;
	s32 row;

	tbl          = &mpv->idst;
	pl           = &mpv->frm.ref[1];
	out          = mpv->frm.buf;
	mpv->frm.buf = out + 0x180;
	((MpvMbPosFn)mpv->mbfn)(mpv, mpv->mbaddr, &pos, pl);
	row             = pl->ypitch * 8;
	tbl->blk[0].ptr = pl->cb + pos.c;
	tbl->blk[1].ptr = pl->cr + pos.c;
	tbl->blk[2].ptr = pl->y + pos.y;
	tbl->blk[3].ptr = tbl->blk[2].ptr + 8;
	tbl->blk[4].ptr = tbl->blk[2].ptr + row;
	tbl->blk[5].ptr = tbl->blk[4].ptr + 8;
	fn_17_158E8((s16*)mpv->buf340, out, tbl, mpv->clip);
}

/* Writes the 0x180 byte macroblock at mb to the picture pl at pos. */
void fn_17_14E60(f64* mb, MpvMbPos* pos, MpvPlane* pl)
{
	u8* d;
	u8* d2;
	f64* sl;
	f64* sr;
	s32 pitch;

	pitch = pl->cpitch & ~7;
	sl    = mb;
	d     = pl->cb + pos->c;
	MPVDEC_PUT_BLK(d, sl, pitch);
	d = pl->cr + pos->c;
	MPVDEC_PUT_BLK(d, sl, pitch);
	pitch = pl->ypitch & ~7;
	d     = pl->y + pos->y;
	d2    = d + 8;
	sr    = sl + 8;
	MPVDEC_PUT_BLK2(d, d2, sl, sr, pitch);
	d += pitch;
	d2 += pitch;
	sl += 8;
	sr += 8;
	MPVDEC_PUT_BLK2(d, d2, sl, sr, pitch);
}

/*
 * Averages the two predictions of a macroblock, adds the inverse DCT output
 * of the coded blocks and copies each block to out.
 */
void fn_17_150C4(u8* out, MpvAdd* add, s32 cbp)
{
	u8* d;
	u8* s;
	u8* clip;
	s16* coef;
	s32 i;
	s32 j;

	coef = add->coef;
	d    = add->dst;
	s    = add->src;
	clip = add->clip;
	for (i = 0; i < 6; i++) {
		if (cbp >= 0) {
			coef += 64;
			for (j = 0; j < 8; j++) {
				d[0] = (d[0] + s[0] + 1) >> 1;
				d[1] = (d[1] + s[1] + 1) >> 1;
				d[2] = (d[2] + s[2] + 1) >> 1;
				d[3] = (d[3] + s[3] + 1) >> 1;
				d[4] = (d[4] + s[4] + 1) >> 1;
				d[5] = (d[5] + s[5] + 1) >> 1;
				d[6] = (d[6] + s[6] + 1) >> 1;
				d[7] = (d[7] + s[7] + 1) >> 1;
				s += 8;
				d += 8;
			}
		} else {
			for (j = 0; j < 8; j++) {
				d[0] = clip[coef[0] + ((d[0] + s[0] + 1) >> 1)];
				d[1] = clip[coef[1] + ((d[1] + s[1] + 1) >> 1)];
				d[2] = clip[coef[2] + ((d[2] + s[2] + 1) >> 1)];
				d[3] = clip[coef[3] + ((d[3] + s[3] + 1) >> 1)];
				d[4] = clip[coef[4] + ((d[4] + s[4] + 1) >> 1)];
				d[5] = clip[coef[5] + ((d[5] + s[5] + 1) >> 1)];
				d[6] = clip[coef[6] + ((d[6] + s[6] + 1) >> 1)];
				d[7] = clip[coef[7] + ((d[7] + s[7] + 1) >> 1)];
				coef += 8;
				s += 8;
				d += 8;
			}
		}
		((f64*)out)[0] = ((f64*)d)[-8];
		((f64*)out)[1] = ((f64*)d)[-7];
		((f64*)out)[2] = ((f64*)d)[-6];
		((f64*)out)[3] = ((f64*)d)[-5];
		((f64*)out)[4] = ((f64*)d)[-4];
		((f64*)out)[5] = ((f64*)d)[-3];
		((f64*)out)[6] = ((f64*)d)[-2];
		((f64*)out)[7] = ((f64*)d)[-1];
		out += 0x40;
		cbp <<= 1;
	}
}

/* Adds the inverse DCT output of the coded blocks to the prediction. */
void fn_17_15380(u8* out, MpvAdd* add, s32 cbp)
{
	u8* d;
	s16* coef;
	u8* clip;
	s32 i;
	s32 j;

	coef = add->coef;
	d    = add->dst;
	clip = add->clip;
	for (i = 0; i < 6; i++) {
		if (cbp >= 0) {
			coef += 64;
		} else {
			for (j = 0; j < 8; j++) {
				d[0] = clip[d[0] + coef[0]];
				d[1] = clip[d[1] + coef[1]];
				d[2] = clip[d[2] + coef[2]];
				d[3] = clip[d[3] + coef[3]];
				d[4] = clip[d[4] + coef[4]];
				d[5] = clip[d[5] + coef[5]];
				d[6] = clip[d[6] + coef[6]];
				d[7] = clip[d[7] + coef[7]];
				coef += 8;
				d += 8;
			}
			d -= 0x40;
		}
		((f64*)out)[0] = ((f64*)d)[0];
		((f64*)out)[1] = ((f64*)d)[1];
		((f64*)out)[2] = ((f64*)d)[2];
		((f64*)out)[3] = ((f64*)d)[3];
		((f64*)out)[4] = ((f64*)d)[4];
		((f64*)out)[5] = ((f64*)d)[5];
		((f64*)out)[6] = ((f64*)d)[6];
		((f64*)out)[7] = ((f64*)d)[7];
		d += 0x40;
		out += 0x40;
		cbp <<= 1;
	}
}

void fn_17_1534C(MPV mpv, MpvAdd* add)
{
	u8* out;

	out          = mpv->frm.buf;
	mpv->frm.buf = out + 0x180;
	fn_17_150C4(out, add, mpv->cbp);
}

void fn_17_154B8(MPV mpv, MpvAdd* add)
{
	u8* out;

	out          = mpv->frm.buf;
	mpv->frm.buf = out + 0x180;
	fn_17_15380(out, add, mpv->cbp);
}

/* Predicts a macroblock from the reference picture ref with the vector of mv. */
void fn_17_154EC(MPV mpv, u8* dst, MpvMbPos* pos, MpvPlane* ref, MpvMv* mv)
{
	s32 chx;
	s32 yhx;
	s32 cpitch;
	s32 ypitch;
	s32 coff;
	s32 yoff;
	MpvMc* mc;
	MpvMcFn cfn;
	MpvMcFn yfn;
	s32 mode;
	s32 cx;
	s32 cy;
	u8* src;

	mode   = mpv->cond[3];
	ypitch = ref->ypitch;
	cpitch = ref->cpitch;
	((MpvMbPosFn)mpv->mbfn)(mpv, mpv->mbaddr, pos, ref);
	cx   = mv->x / 2;
	cy   = mv->y / 2;
	chx  = cx & 1;
	yhx  = mv->x & 1;
	cfn  = lbl_17_bss_4F08[mode][((cy & 1) << 1) + chx];
	yfn  = lbl_17_bss_4F08[mode][((mv->y & 1) << 1) + yhx];
	coff = pos->c + ((cx >> 1) + (cy >> 1) * cpitch);
	yoff = pos->y + ((mv->x >> 1) + (mv->y >> 1) * ypitch);
	mc   = &mpv->mc;

	mc->pitch = cpitch;
	mc->dst   = dst;
	src       = ref->cb + coff;
	mc->src   = src;
	src += (mode ? chx : 0);
	mc->src2 = src + cpitch;
	cfn(mc);
	mc->dst = dst + 0x40;
	src     = ref->cr + coff;
	mc->src = src;
	src += (mode ? chx : 0);
	mc->src2 = src + cpitch;
	cfn(mc);

	mc->pitch = ypitch;
	mc->dst   = dst + 0x80;
	src       = ref->y + yoff;
	mc->src   = src;
	src += (mode ? yhx : 0);
	mc->src2 = src + ypitch;
	yfn(mc);
	mc->dst = dst + 0xC0;
	mc->src += 8;
	mc->src2 += 8;
	yfn(mc);
	mc->dst = dst + 0x100;
	mc->src += (ypitch - 1) * 8;
	mc->src2 += (ypitch - 1) * 8;
	yfn(mc);
	mc->dst = dst + 0x140;
	mc->src += 8;
	mc->src2 += 8;
	yfn(mc);
}

/* Bidirectionally predicted macroblock. */
void fn_17_15728(MPV mpv)
{
	MpvMbPos pos;
	MpvPlane* ref;
	MpvAdd* add;
	u8* out;

	ref = mpv->frm.ref;
	add = &mpv->add;
	fn_17_154EC(mpv, add->dst, &pos, &ref[0], &mpv->fwd);
	fn_17_154EC(mpv, add->src, &pos, &ref[1], &mpv->bwd);
	out          = mpv->frm.buf;
	mpv->frm.buf = out + 0x180;
	fn_17_150C4(out, add, mpv->cbp);
}

/* Backward predicted macroblock. */
void fn_17_157AC(MPV mpv)
{
	MpvMbPos pos;
	MpvAdd* add;
	u8* out;

	add = &mpv->add;
	fn_17_154EC(mpv, add->dst, &pos, &mpv->frm.ref[1], &mpv->bwd);
	out          = mpv->frm.buf;
	mpv->frm.buf = out + 0x180;
	fn_17_15380(out, add, mpv->cbp);
}

/* Forward predicted macroblock of a B picture. */
void fn_17_1580C(MPV mpv)
{
	MpvMbPos pos;
	MpvAdd* add;
	u8* out;

	add = &mpv->add;
	fn_17_154EC(mpv, add->dst, &pos, &mpv->frm.ref[0], &mpv->fwd);
	out          = mpv->frm.buf;
	mpv->frm.buf = out + 0x180;
	fn_17_15380(out, add, mpv->cbp);
}

/* Forward predicted macroblock of a P picture, also written to the picture. */
void fn_17_1586C(MPV mpv)
{
	MpvMbPos pos;
	MpvPlane* ref;
	MpvAdd* add;
	u8* out;

	ref = mpv->frm.ref;
	add = &mpv->add;
	fn_17_154EC(mpv, add->dst, &pos, &ref[0], &mpv->fwd);
	out          = mpv->frm.buf;
	mpv->frm.buf = out + 0x180;
	fn_17_15380(out, add, mpv->cbp);
	fn_17_14E60((f64*)add->dst, &pos, &ref[1]);
}

/* Copies an 8x8 block from mc->src through tmp to mc->cpydst. */
u8* fn_17_14898(MpvMc* mc, f64* tmp)
{
	u8* s;
	f64* d;
	s32 pitch;
	s32 i;

	s     = mc->src;
	pitch = mc->cpypitch & ~7;
	for (i = 0; i < 8; i++) {
		tmp[i] = *(f64*)s;
		s += pitch;
	}
	d    = (f64*)mc->cpydst;
	d[0] = tmp[0];
	d[1] = tmp[1];
	d[2] = tmp[2];
	d[3] = tmp[3];
	d[4] = tmp[4];
	d[5] = tmp[5];
	d[6] = tmp[6];
	d[7] = tmp[7];
	return (u8*)(d + 8);
}

/* Skipped macroblocks of a P picture: copies them from the reference. */
void fn_17_14948(MPV mpv, s32 n)
{
	s32 row;
	f64* tmp;
	MpvPlane* ref;
	MpvPlane* cur;
	s32 cpitch;
	s32 ypitch;
	MpvMbPos pos;
	MpvMc* mc;
	u8* out;

	ref          = mpv->frm.ref;
	tmp          = (f64*)mpv->bufCC0;
	out          = mpv->frm.buf;
	ypitch       = ref->ypitch;
	cpitch       = ref->cpitch;
	mpv->frm.buf = out + (n - 1) * 0x180;
	row          = (ypitch - 1) * 8;
	mc           = &mpv->mc;
	cur          = &ref[1];
	while (--n != 0) {
		((MpvMbPosFn)mpv->mbfn)(mpv, mpv->mbaddr - n, &pos, ref);
		mc->cpypitch = cpitch;
		mc->cpydst   = out;
		mc->src      = ref->cb + pos.c;
		mc->cpydst   = fn_17_14898(mc, tmp);
		tmp += 8;
		mc->src = ref->cr + pos.c;
		out     = fn_17_14898(mc, tmp);
		tmp += 8;
		mc->cpypitch = ypitch;
		mc->cpydst   = out;
		mc->src      = ref->y + pos.y;
		mc->cpydst   = fn_17_14898(mc, tmp);
		tmp += 8;
		mc->src += 8;
		mc->cpydst = fn_17_14898(mc, tmp);
		tmp += 8;
		mc->src += row;
		mc->cpydst = fn_17_14898(mc, tmp);
		tmp += 8;
		mc->src += 8;
		out = fn_17_14898(mc, tmp);
		tmp = (f64*)mpv->bufCC0;
		fn_17_14E60(tmp, &pos, cur);
	}
}

/* Skipped macroblocks of a B picture. */
void fn_17_14818(MPV mpv, s32 n)
{
	s32 last;
	s32 i;
	MpvMbFn fn;

	last     = mpv->mbaddr;
	mpv->cbp = 0;
	fn       = (MpvMbFn)mpv->fn2A8;
	for (i = last - n + 1; i < last; i++) {
		mpv->mbaddr = i;
		fn(mpv);
	}
	mpv->mbaddr = last;
}

/* Macroblock position from the position table of the handle. */
void fn_17_147C8(MPV mpv, s32 mbaddr, MpvMbPos* pos, MpvPlane* pl)
{
	s8* rc;
	s32 row;
	s32 col;
	s32 cpitch;
	s32 ypitch;

	rc     = (s8*)&mpv->mbpos[mbaddr * 2];
	cpitch = pl->cpitch;
	ypitch = pl->ypitch;
	row    = rc[0];
	col    = rc[1];
	pos->c = col * 8 + row * 8 * cpitch;
	pos->y = col * 16 + row * 16 * ypitch;
}

/* Macroblock position computed from the picture width. */
void fn_17_1474C(MPV mpv, s32 mbaddr, MpvMbPos* pos, MpvPlane* pl)
{
	div_t rc;
	s32 cpitch;
	s32 ypitch;

	rc     = div(mbaddr, mpv->atr.mbw);
	cpitch = pl->cpitch;
	ypitch = pl->ypitch;
	pos->c = rc.rem * 8 + rc.quot * 8 * cpitch;
	pos->y = rc.rem * 16 + rc.quot * 16 * ypitch;
}

/* Splits a motion vector in half pels into its integer and half pel parts. */
void fn_17_14728(s32 x, s32 y, s32* out)
{
	out[0] = x >> 1;
	out[1] = y >> 1;
	out[2] = x & 1;
	out[3] = y & 1;
}

/* Coefficients and inverse DCT of an intra macroblock. */
s32 fn_17_142D4(MPV mpv)
{
	MpvBlk* blk;
	f64* coef;
	s8* st;

	coef = (f64*)mpv->buf640;
	MPVDEC_CLR_BLK(coef);
	MPVDEC_CLR_BLK(coef);
	MPVDEC_CLR_BLK(coef);
	MPVDEC_CLR_BLK(coef);
	MPVDEC_CLR_BLK(coef);
	MPVDEC_CLR_BLK(coef);
	blk           = &mpv->blk;
	st            = mpv->dec.blkst;
	blk->qscale   = mpv->qscale;
	blk->qmat     = mpv->iqmat;
	blk->nonintra = 0;
	blk->dctbl    = mpv->dctbl_y;
	blk->dcpred   = &mpv->dcpred[0];
	blk->coef     = (s32*)mpv->buf640;
	st[0]         = ((MpvBlkFn)mpv->intrafn)(mpv, blk);
	blk->coef     = (s32*)(mpv->buf640 + 0x100);
	st[1]         = ((MpvBlkFn)mpv->intrafn)(mpv, blk);
	blk->coef     = (s32*)(mpv->buf640 + 0x200);
	st[2]         = ((MpvBlkFn)mpv->intrafn)(mpv, blk);
	blk->coef     = (s32*)(mpv->buf640 + 0x300);
	st[3]         = ((MpvBlkFn)mpv->intrafn)(mpv, blk);
	blk->dctbl    = mpv->dctbl_c;
	blk->dcpred   = &mpv->dcpred[1];
	blk->coef     = (s32*)(mpv->buf640 + 0x400);
	st[4]         = ((MpvBlkFn)mpv->intrafn)(mpv, blk);
	blk->dcpred   = &mpv->dcpred[2];
	blk->coef     = (s32*)(mpv->buf640 + 0x500);
	st[5]         = ((MpvBlkFn)mpv->intrafn)(mpv, blk);
	fn_17_11950(st);
	return 0;
}

/* Coefficients and inverse DCT of the coded blocks of a non-intra macroblock. */
s32 fn_17_14228(MPV mpv)
{
	s8* st;
	u8* coef;
	s32 cbp;
	s32 i;
	MpvBlk* blk;
	s8* blkst;

	blkst         = mpv->dec.blkst;
	i             = 0;
	blk           = &mpv->blk;
	coef          = (u8*)mpv;
	st            = blkst;
	blk->qscale   = mpv->qscale;
	blk->qmat     = mpv->nqmat;
	blk->nonintra = 1;
	cbp           = mpv->cbp << 2;
	mpv->dec.cbp  = cbp;
	do {
		if (cbp < 0) {
			blk->coef = (s32*)(coef + 0x640);
			*st       = ((MpvBlkFn)mpv->interfn)(mpv, blk);
		}
		i++;
		cbp <<= 1;
		coef += 0x100;
		st++;
	} while (i < 6);
	fn_17_115A4(blkst);
	return 0;
}

void fn_17_13F20(u8* work)
{
	s8 idx[64];
	s8 perm[64];
	s32 i;

	for (i = 0; i < 64; i++) {
		idx[i] = i;
	}
	fn_17_11454(idx, perm);
	for (i = 0; i < 64; i++) {
		lbl_17_bss_4EC8[i]       = perm[mpvdec_zigzag[i]];
		lbl_17_bss_4E88[perm[i]] = mpvdec_iqmat[i];
	}
	fn_17_13DEC(work);
}

void fn_17_13F1C(void) { }

s32 fn_17_13F08(MPV mpv)
{
	return mpv->unk12C0 != 0;
}

s32 fn_17_13F00(MPV mpv)
{
	return mpv->unk12C4;
}

void fn_17_13DEC(u8* work)
{
	MpvLcTbl* lc;
	void* dst;

	lc  = (MpvLcTbl*)work;
	dst = lc->scan;
	if (dst != NULL) {
		UTY_MemcpyDword(dst, lbl_17_bss_4EC8, sizeof(lc->scan) / 4);
	}
	dst = lc->mask;
	if (dst != NULL) {
		UTY_MemcpyDword(dst, mpvdec_mask, sizeof(lc->mask) / 4);
	}
	memcpy(lc->unk160, mpvdec_tbl160, sizeof(lc->unk160));
	lc->vlc[0].tbl  = lbl_17_bss_69BC - 0x10;
	lc->vlc[0].bits = 0x15;
	lc->vlc[1].tbl  = lbl_17_bss_69C0 - 0x20;
	lc->vlc[1].bits = 0x13;
	lc->vlc[2].tbl  = lbl_17_bss_69C4 - 0x20;
	lc->vlc[2].bits = 0x12;
	lc->vlc[3].tbl  = lbl_17_bss_69C8 - 0x20;
	lc->vlc[3].bits = 0x11;
	lc->vlc[4].tbl  = lbl_17_bss_69CC - 0x20;
	lc->vlc[4].bits = 0x10;
	lc->vlc[5].tbl  = lbl_17_bss_69D0 - 0x20;
	lc->vlc[5].bits = 0xF;
}
