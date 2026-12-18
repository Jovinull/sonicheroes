#include "types.h"

/*
 * CRI utility: word copy and fill. .text 0x4FCD4--0x4FE10. The byte
 * versions of the PS2 build are not linked here.
 *
 * The UTY_* names come from the PS2 build (CORROBORATED). The PS2 build keeps
 * the time comparison, the word copy/fill pair, the mul-div group and the
 * timer group in four separate places, so they are four units here. That a
 * boundary lies between UTY_CmpTime and UTY_MulDivRound is VERIFIED: each
 * has its own copy of the int-to-double constant, which one unit would share.
 * Where it falls, and the other boundaries, follow the PS2 grouping
 * (HYPOTHESIS). The file names are placeholders; the original ones are
 * UNKNOWN.
 */

void UTY_MemsetDword(void* dst, u32 val, u32 n)
{
	u32* p;
	u32 i;

	p = (u32*)dst + n;
	for (i = (n & 0xF) + 1; --i != 0;) {
		*--p = val;
	}
	for (i = (n >> 4) + 1; --i != 0;) {
		*--p = val;
		*--p = val;
		*--p = val;
		*--p = val;
		*--p = val;
		*--p = val;
		*--p = val;
		*--p = val;
		*--p = val;
		*--p = val;
		*--p = val;
		*--p = val;
		*--p = val;
		*--p = val;
		*--p = val;
		*--p = val;
	}
}

void UTY_MemcpyDword(void* dst, void* src, u32 n)
{
	u32* d;
	u32* s;
	u32 i;
	u32 j;
	u32 a, b, c, e;

	d = (u32*)dst;
	s = (u32*)src;
	for (i = (n & 0xF) + 1; --i != 0;) {
		*d++ = *s++;
	}
	for (j = (n >> 4) + 1; --j != 0;) {
		a     = s[0];
		b     = s[1];
		c     = s[2];
		e     = s[3];
		d[0]  = a;
		d[1]  = b;
		d[2]  = c;
		d[3]  = e;
		a     = s[4];
		b     = s[5];
		c     = s[6];
		e     = s[7];
		d[4]  = a;
		d[5]  = b;
		d[6]  = c;
		d[7]  = e;
		a     = s[8];
		b     = s[9];
		c     = s[10];
		e     = s[11];
		d[8]  = a;
		d[9]  = b;
		d[10] = c;
		d[11] = e;
		a     = s[12];
		b     = s[13];
		c     = s[14];
		e     = s[15];
		s += 16;
		d[12] = a;
		d[13] = b;
		d[14] = c;
		d[15] = e;
		d += 16;
	}
}
