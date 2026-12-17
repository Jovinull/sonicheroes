/*
 * CRI MPV empty B picture test for movieD.
 *
 * Checks whether the slices of a B picture only repeat the reference
 * pictures: one slice whose first and last macroblocks are predicted from a
 * single direction with zero motion and no coded blocks, and whose skipped
 * macroblocks cover the rest of the picture. The MPV_IsEmptyBpic and
 * mpvemp_mbai names are CORROBORATED by the PS2 build symbols, which place
 * the function alone between the mpvdel and mpverr functions; the file name
 * follows the mpvemp_ prefix.
 */
#include "types.h"
#include "cri/mpv.h"

/* Start code of the first slice. */
#define MPVEMP_SC_SLICE1 0x101

/* macroblock_escape (11 bits) adds 33 to the macroblock address increment. */
#define MPVEMP_MBA_ESC     8
#define MPVEMP_MBA_ESC_LEN 11
#define MPVEMP_MBA_ESC_INC 33

/*
 * Six bit prefixes of a B picture macroblock with zero motion and no coded
 * blocks: backward prediction '010' or forward prediction '0010', each
 * followed by two zero motion codes '1'.
 */
#define MPVEMP_MB_BWD0 0x16 /* 01011x */
#define MPVEMP_MB_BWD1 0x17
#define MPVEMP_MB_FWD  0x0B /* 001011 */

/*
 * Bit reader: cur holds the unread bits of the current word left-aligned,
 * pos counts the bits of that word already read, nxt is the next word and p
 * points to the word after it (the same reader as mpsdec.c).
 */
#define MPVEMP_BS_INIT(data)                                                                       \
	adr = (u32)(data);                                                                             \
	p   = (u32*)(adr & ~3);                                                                        \
	pos = (adr - (u32)p) * 8;                                                                      \
	cur = p[0];                                                                                    \
	nxt = p[1];                                                                                    \
	p += 2;                                                                                        \
	cur <<= pos

#define MPVEMP_BS_GET(v, n)                                                                        \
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

#define MPVEMP_BS_GET32(v)                                                                         \
	if (pos != 0) {                                                                                \
		v   = cur | (nxt >> (32 - pos));                                                           \
		cur = nxt << pos;                                                                          \
	} else {                                                                                       \
		v   = cur;                                                                                 \
		cur = nxt;                                                                                 \
	}                                                                                              \
	nxt = *p++

#define MPVEMP_BS_GET1(v)                                                                          \
	v = cur >> 31;                                                                                 \
	if (pos == 31) {                                                                               \
		cur = nxt;                                                                                 \
		pos = 0;                                                                                   \
		nxt = *p++;                                                                                \
	} else {                                                                                       \
		cur <<= 1;                                                                                 \
		pos++;                                                                                     \
	}

#define MPVEMP_BS_SKIP(n)                                                                          \
	pos += (n);                                                                                    \
	if (pos >= 32) {                                                                               \
		pos -= 32;                                                                                 \
		cur = nxt << pos;                                                                          \
		nxt = *p++;                                                                                \
	} else {                                                                                       \
		cur <<= (n);                                                                               \
	}

#define MPVEMP_BS_PEEK(v, n)                                                                       \
	v = cur >> (32 - (n));                                                                         \
	if (pos > 32 - (n)) {                                                                          \
		v |= nxt >> (64 - (n) - pos);                                                              \
	}

/* Byte position of the bit reader. */
#define MPVEMP_BS_PTR() ((u8*)(p - 2) + ((pos + 7) >> 3))

/*
 * macroblock_address_increment codes for increments 1 to 33: code in the
 * high byte, length in bits in the low byte.
 */
static s16 mpvemp_mbai[36] = {
	0x0000,
	0x0101,
	0x0303,
	0x0203,
	0x0304,
	0x0204,
	0x0305,
	0x0205,
	0x0707,
	0x0607,
	0x0B08,
	0x0A08,
	0x0908,
	0x0808,
	0x0708,
	0x0608,
	0x170A,
	0x160A,
	0x150A,
	0x140A,
	0x130A,
	0x120A,
	0x230B,
	0x220B,
	0x210B,
	0x200B,
	0x1F0B,
	0x1E0B,
	0x1D0B,
	0x1C0B,
	0x1B0B,
	0x1A0B,
	0x190B,
	0x180B,
	0x0F0B,
	0x080B,
};

s32 MPV_IsEmptyBpic(s8* addr, s32 size, s32 nmb)
{
	u32 adr;
	s32 pos;
	u32 cur;
	u32 nxt;
	u32* p;
	u32 v;
	s32 mbtype;
	s32 inc;
	u32 vlc;

	MPVEMP_BS_INIT(addr);
	MPVEMP_BS_GET32(v);
	if (v != MPVEMP_SC_SLICE1) {
		return 0;
	}
	MPVEMP_BS_GET(v, 5); /* quantiser_scale */
	MPVEMP_BS_GET1(v);   /* extra_bit_slice */
	if (v != 0) {
		return 0;
	}
	MPVEMP_BS_GET1(v); /* first macroblock_address_increment of 1 */
	if (v == 0) {
		return 0;
	}
	MPVEMP_BS_PEEK(mbtype, 6);
	switch (mbtype) {
		case MPVEMP_MB_BWD0:
		case MPVEMP_MB_BWD1:
			MPVEMP_BS_SKIP(5);
			break;
		case MPVEMP_MB_FWD:
			MPVEMP_BS_SKIP(6);
			break;
		default:
			return 0;
	}

	/* The next coded macroblock must be the last one of the picture. */
	inc = nmb - 1;
	do {
		MPVEMP_BS_PEEK(v, MPVEMP_MBA_ESC_LEN);
		if (v != MPVEMP_MBA_ESC) {
			break;
		}
		MPVEMP_BS_SKIP(MPVEMP_MBA_ESC_LEN);
		inc -= MPVEMP_MBA_ESC_INC;
	} while (inc > MPVEMP_MBA_ESC_INC);
	if (inc <= 0 || inc > MPVEMP_MBA_ESC_INC) {
		return 0;
	}
	vlc = mpvemp_mbai[inc];
	MPVEMP_BS_GET(v, (s32)(vlc & 0xFF));
	if (v != vlc >> 8) {
		return 0;
	}
	MPVEMP_BS_PEEK(mbtype, 6);
	switch (mbtype) {
		case MPVEMP_MB_BWD0:
		case MPVEMP_MB_BWD1:
			MPVEMP_BS_SKIP(5);
			break;
		case MPVEMP_MB_FWD:
			MPVEMP_BS_SKIP(6);
			break;
		default:
			return 0;
	}
	return MPVEMP_BS_PTR() - (u8*)addr <= size;
}
