/*
 * CRI MPEG system stream header decoder (MPSDEC) for movieD.
 *
 * Decodes the MPEG-1 pack, system and packet headers at the start of a
 * buffer into a parser handle with a 32-bit big-endian bit reader. The
 * MPS_DecHd, MPS_SetPketLenField, MPSDEC_* and mpsdec_* names and their
 * order are CORROBORATED by the PS2 build symbols (the GameCube code emits
 * them in reverse order). The bit reader macros are inferred from the
 * generated code.
 */
#include "types.h"
#include "cri/mps.h"

/* MPSLIB_SetErr codes. */
#define MPSDEC_ERR_DECHD   0xFF020301
#define MPSDEC_ERR_PKETLEN 0xFF020302

/* Packet length field width selected by MPS_SetPketLenField. */
#define MPSDEC_PKETLEN_16 2

/* Packet stream ids. */
#define MPSDEC_ID_PRIVATE1  0xBD
#define MPSDEC_ID_PADDING   0xBE
#define MPSDEC_ID_PRIVATE2  0xBF
#define MPSDEC_ID_AUDIO_MIN 0xC0
#define MPSDEC_ID_AUDIO_MAX 0xDF
#define MPSDEC_ID_VIDEO_MIN 0xE0
#define MPSDEC_ID_VIDEO_MAX 0xEF

/* Packet types (MpsPketHd.type). */
#define MPSDEC_TYPE_AUDIO   0
#define MPSDEC_TYPE_VIDEO   1
#define MPSDEC_TYPE_PRIVATE 2
#define MPSDEC_TYPE_PADDING 3
#define MPSDEC_TYPE_OTHER   4

/*
 * Bit reader: cur holds the unread bits of the current word left-aligned,
 * pos counts the bits of that word already read, nxt is the next word and p
 * points to the word after it.
 */
#define MPSDEC_BS_INIT(data)                                                                       \
	adr = (u32)(data);                                                                             \
	p   = (u32*)(adr & ~3);                                                                        \
	pos = adr - (u32)p;                                                                            \
	pos *= 8;                                                                                      \
	cur = p[0];                                                                                    \
	nxt = p[1];                                                                                    \
	p += 2;                                                                                        \
	cur <<= pos

#define MPSDEC_BS_GET(v, n)                                                                        \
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
		cur <<= (n);                                                                               \
		pos += (n);                                                                                \
	}

/* Two-bit read: the only unaligned case left is one bit in the next word. */
#define MPSDEC_BS_GET2(v)                                                                          \
	if (pos >= 30) {                                                                               \
		pos -= 30;                                                                                 \
		if (pos != 0) {                                                                            \
			cur |= nxt >> 1;                                                                       \
			v   = cur >> 30;                                                                       \
			cur = nxt << 1;                                                                        \
		} else {                                                                                   \
			v   = cur >> 30;                                                                       \
			cur = nxt;                                                                             \
		}                                                                                          \
		nxt = *p++;                                                                                \
	} else {                                                                                       \
		v = cur >> 30;                                                                             \
		cur <<= 2;                                                                                 \
		pos += 2;                                                                                  \
	}

#define MPSDEC_BS_GET32(v)                                                                         \
	if (pos != 0) {                                                                                \
		v   = cur | (nxt >> (32 - pos));                                                           \
		cur = nxt << pos;                                                                          \
	} else {                                                                                       \
		v   = cur;                                                                                 \
		cur = nxt;                                                                                 \
	}                                                                                              \
	nxt = *p++

#define MPSDEC_BS_GET1(v)                                                                          \
	v = cur >> 31;                                                                                 \
	if (pos == 31) {                                                                               \
		cur = nxt;                                                                                 \
		pos = 0;                                                                                   \
		nxt = *p++;                                                                                \
	} else {                                                                                       \
		cur <<= 1;                                                                                 \
		pos++;                                                                                     \
	}

#define MPSDEC_BS_SKIP(n)                                                                          \
	pos += (n);                                                                                    \
	if (pos >= 32) {                                                                               \
		pos -= 32;                                                                                 \
		cur = nxt << pos;                                                                          \
		nxt = *p++;                                                                                \
	} else {                                                                                       \
		cur <<= (n);                                                                               \
	}

#define MPSDEC_BS_PEEK(v, n)                                                                       \
	v = cur >> (32 - (n));                                                                         \
	if (pos > 32 - (n)) {                                                                          \
		v |= nxt >> (64 - (n) - pos);                                                              \
	}

/* Byte position of the bit reader. */
#define MPSDEC_BS_PTR() ((u8*)(p - 2) + ((pos + 7) >> 3))

void MPSDEC_Init(void) { }

void MPSDEC_Finish(void) { }

s32 MPS_SetPketLenField(MPS mps, s32 sw)
{
	if (MPSLIB_CheckHn(mps) != 0) {
		return MPSLIB_SetErr(NULL, MPSDEC_ERR_PKETLEN);
	}
	mps->lenfld = sw;
	return 0;
}

void mpsdec_DecPackHd(MpsPackHd* pack, u8* data, s32* hdsiz);
void mpsdec_DecSysHd(MpsSysHd* sys, u8* data, s32* hdsiz);
void mpsdec_DecPketHd(MpsPketHd* pket, u8* data, s32* hdsiz, s32 lenfld);
s32 mpsdec_DecOneHd(MPS mps, u8* data, s32 len, s32* hdsiz, s32* kind);

s32 MPS_DecHd(MPS mps, u8* data, s32 len, s32* hdsiz, s32* kind)
{
	s32 siz;
	s32 dlm;
	s32 cont;
	s32 no;

	*hdsiz = 0;
	*kind  = 0;
	if (MPSLIB_CheckHn(mps) != 0) {
		return MPSLIB_SetErr(NULL, MPSDEC_ERR_DECHD);
	}
	while (len >= 4) {
		cont = mpsdec_DecOneHd(mps, data, len, &siz, &dlm);
		*kind |= dlm;
		data += siz;
		len -= siz;
		*hdsiz += siz;
		if (cont == 0) {
			break;
		}
	}
	if (*kind & MPS_DLM_SYS) {
		if (mps->lastsys.nastm != 0) {
			no = 0;
		} else if (mps->lastsys.nvstm != 0) {
			no = 1;
		} else {
			no = 2;
		}
		mps->sys[no] = mps->lastsys;
	}
	return 0;
}

s32 mpsdec_DecOneHd(MPS mps, u8* data, s32 len, s32* hdsiz, s32* kind)
{
	s32 cont;

	cont   = 0;
	*hdsiz = 0;
	*kind  = MPSDEL_CheckDelim(data);
	switch (*kind) {
		case MPS_DLM_END:
			break;
		case MPS_DLM_PACK:
			mpsdec_DecPackHd(&mps->pack, data, hdsiz);
			cont = 1;
			break;
		case MPS_DLM_SYS:
			mpsdec_DecSysHd(&mps->lastsys, data, hdsiz);
			cont = 1;
			break;
		case MPS_DLM_PKET:
			mpsdec_DecPketHd(&mps->pket, data, hdsiz, mps->lenfld);
			break;
	}
	return cont;
}

void mpsdec_DecPackHd(MpsPackHd* pack, u8* data, s32* hdsiz)
{
	u32 adr;
	u32* p;
	s32 pos;
	u32 cur;
	u32 nxt;
	u32 id;
	u32 scr0;
	u32 scr1;
	u32 scr2;
	u32 mux;

	adr = (u32)(data + 4);
	p   = (u32*)(adr & ~3);
	pos = (adr - (u32)p) * 8;
	cur = p[0];
	nxt = p[1];
	p += 2;
	cur <<= pos;
	MPSDEC_BS_GET2(id);
	MPSDEC_BS_SKIP(2);
	MPSDEC_BS_GET(scr0, 3);
	MPSDEC_BS_SKIP(1);
	MPSDEC_BS_GET(scr1, 15);
	MPSDEC_BS_SKIP(1);
	MPSDEC_BS_GET(scr2, 15);
	MPSDEC_BS_SKIP(1);
	MPSDEC_BS_SKIP(1);
	MPSDEC_BS_GET(mux, 22);
	pack->mpeg1   = id == 0;
	pack->scr     = (scr0 << 28 | scr1 << 13) | scr2 >> 2;
	pack->muxrate = mux;
	*hdsiz        = 12;
}

void mpsdec_DecSysHd(MpsSysHd* sys, u8* data, s32* hdsiz)
{
	u32 adr;
	s32 pos;
	u32* p;
	u32 cur;
	u32 nxt;
	u8* ptr;

	MPSDEC_BS_INIT(data + 4);
	MPSDEC_BS_GET(sys->hdlen, 16);
	MPSDEC_BS_SKIP(1);
	MPSDEC_BS_GET(sys->ratebound, 22);
	MPSDEC_BS_SKIP(1);
	MPSDEC_BS_GET(sys->nastm, 6);
	MPSDEC_BS_GET1(sys->fixed);
	MPSDEC_BS_GET1(sys->csps);
	MPSDEC_BS_GET1(sys->alock);
	MPSDEC_BS_GET1(sys->vlock);
	MPSDEC_BS_SKIP(1);
	MPSDEC_BS_GET(sys->nvstm, 5);
	MPSDEC_BS_SKIP(8);
	for (;;) {
		if (cur >> 31 == 0) {
			break;
		}
		MPSDEC_BS_SKIP(24);
	}
	ptr    = MPSDEC_BS_PTR();
	*hdsiz = ptr - data;
	if (MPSDEL_CheckDelim(ptr) == 0 && MPSDEL_CheckDelim(ptr + 1) == MPS_DLM_PKET) {
		*hdsiz += 1;
	}
}

void mpsdec_DecPketHd(MpsPketHd* pket, u8* data, s32* hdsiz, s32 lenfld)
{
	u32 adr;
	s32 pos;
	u32 cur;
	u32 nxt;
	u32* p;
	s32 id;
	s32 type;
	s32 ch;
	s32 siz;
	u32 v;
	s32 scale;
	u32 bufsiz;
	u32 ts0;
	u32 ts1;
	u32 ts2;

	MPSDEC_BS_INIT(data + 3);
	MPSDEC_BS_GET(id, 8);
	pket->stmid = id;
	if (id >= MPSDEC_ID_VIDEO_MIN && id <= MPSDEC_ID_VIDEO_MAX) {
		ch   = id - MPSDEC_ID_VIDEO_MIN;
		type = MPSDEC_TYPE_VIDEO;
	} else if (id >= MPSDEC_ID_AUDIO_MIN && id <= MPSDEC_ID_AUDIO_MAX) {
		ch   = id - MPSDEC_ID_AUDIO_MIN;
		type = MPSDEC_TYPE_AUDIO;
	} else if (id == MPSDEC_ID_PRIVATE1) {
		type = MPSDEC_TYPE_PRIVATE;
		ch   = 1;
	} else if (id == MPSDEC_ID_PRIVATE2) {
		type = MPSDEC_TYPE_PRIVATE;
		ch   = 2;
	} else if (id == MPSDEC_ID_PADDING) {
		type = MPSDEC_TYPE_PADDING;
		ch   = 0;
	} else {
		type = MPSDEC_TYPE_OTHER;
		ch   = 0;
	}
	pket->type = type;
	pket->ch   = ch;
	if (lenfld == MPSDEC_PKETLEN_16) {
		MPSDEC_BS_GET(pket->pketlen, 16);
		siz = 6;
	} else {
		MPSDEC_BS_GET32(pket->pketlen);
		siz = 8;
	}
	if (id == MPSDEC_ID_PRIVATE2 || id == MPSDEC_ID_PADDING) {
		*hdsiz    = siz;
		pket->len = pket->pketlen;
		return;
	}
	for (;;) {
		MPSDEC_BS_PEEK(v, 8);
		if (v != 0xFF) {
			break;
		}
		MPSDEC_BS_SKIP(8);
	}
	MPSDEC_BS_PEEK(v, 2);
	if (v == 1) {
		MPSDEC_BS_SKIP(2);
		MPSDEC_BS_GET1(scale);
		MPSDEC_BS_GET(bufsiz, 13);
		bufsiz <<= 7;
		if (scale != 0) {
			bufsiz <<= 3;
		}
		pket->bufsiz = bufsiz;
	}
	MPSDEC_BS_PEEK(v, 4);
	if (v == 2) {
		MPSDEC_BS_SKIP(4);
		MPSDEC_BS_GET(ts0, 3);
		MPSDEC_BS_SKIP(1);
		MPSDEC_BS_GET(ts1, 15);
		MPSDEC_BS_SKIP(1);
		MPSDEC_BS_GET(ts2, 15);
		MPSDEC_BS_SKIP(1);
		pket->pts = (ts0 << 28 | ts1 << 13) | ts2 >> 2;
		pket->dts = -1;
	} else if (v == 3) {
		MPSDEC_BS_SKIP(4);
		MPSDEC_BS_GET(ts0, 3);
		MPSDEC_BS_SKIP(1);
		MPSDEC_BS_GET(ts1, 15);
		MPSDEC_BS_SKIP(1);
		MPSDEC_BS_GET(ts2, 15);
		MPSDEC_BS_SKIP(1);
		pket->pts = (ts0 << 28 | ts1 << 13) | ts2 >> 2;
		MPSDEC_BS_SKIP(4);
		MPSDEC_BS_GET(ts0, 3);
		MPSDEC_BS_SKIP(1);
		MPSDEC_BS_GET(ts1, 15);
		MPSDEC_BS_SKIP(1);
		MPSDEC_BS_GET(ts2, 15);
		MPSDEC_BS_SKIP(1);
		pket->dts = (ts0 << 28 | ts1 << 13) | ts2 >> 2;
	} else {
		MPSDEC_BS_SKIP(8);
		pket->pts = -1;
		pket->dts = -1;
	}
	*hdsiz    = MPSDEC_BS_PTR() - data;
	pket->len = pket->pketlen + siz - *hdsiz;
}
