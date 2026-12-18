/*
 * CRI MPV start code search for movieD.
 *
 * Classifies MPEG video start codes and searches or copies a stream up to
 * the next start code of a requested kind. The MPV_* names and their order
 * are CORROBORATED by the PS2 build symbols (the GameCube code emits them in
 * reverse order); the unit name is inferred.
 */
#include "types.h"
#include "cri/mpv.h"

/* Start code scanner states: number of leading 0x00 0x00 0x01 bytes seen. */
#define MPVDEL_ST_NONE  0
#define MPVDEL_ST_ZERO1 1
#define MPVDEL_ST_ZERO2 2
#define MPVDEL_ST_CODE  3

s32 MPV_CheckDelim(u8* ptr)
{
	s32 code;
	s32 dlm;

	code = (ptr[0] << 8) | ptr[1];
	code <<= 8;
	code |= ptr[2];
	code <<= 8;
	code |= ptr[3];
	if (code == 0x100) {
		dlm = MPV_DLM_PIC;
	} else if (code == 0x101) {
		dlm = MPV_DLM_SLICE | MPV_DLM_SLICE1;
	} else if (code > 0x101 && code <= 0x1AF) {
		dlm = MPV_DLM_SLICE;
	} else if (code == 0x1B2) {
		dlm = MPV_DLM_UD;
	} else if (code == 0x1B3) {
		dlm = MPV_DLM_SEQ;
	} else if (code == 0x1B5) {
		dlm = MPV_DLM_EXT;
	} else if (code == 0x1B7) {
		dlm = MPV_DLM_SEQEND;
	} else if (code == 0x1B8) {
		dlm = MPV_DLM_GOP;
	} else {
		dlm = 0;
	}
	return dlm;
}

u8* MPV_BsearchDelim(u8* end, s32 len, s32 mask)
{
	u8* top;
	s8 c;
	s32 st;

	top = end - len;
	st  = MPVDEL_ST_NONE;
	while (top < end) {
		c = *(s8*)--end;
		switch (st) {
			case MPVDEL_ST_NONE:
				st = MPVDEL_ST_ZERO1;
				break;
			case MPVDEL_ST_ZERO1:
				if (c == 1) {
					st = MPVDEL_ST_ZERO2;
				}
				break;
			case MPVDEL_ST_ZERO2:
				if (c == 0) {
					st = MPVDEL_ST_CODE;
				} else if (c != 1) {
					st = MPVDEL_ST_ZERO1;
				}
				break;
			case MPVDEL_ST_CODE:
				if (c == 0) {
					if (MPV_CheckDelim(end) & mask) {
						return end;
					}
					st = MPVDEL_ST_NONE;
				} else if (c != 1) {
					st = MPVDEL_ST_ZERO1;
				} else {
					st = MPVDEL_ST_ZERO2;
				}
				break;
		}
	}
	return NULL;
}

u8* MPV_SearchDelim(u8* ptr, s32 len, s32 mask)
{
	u8* end;
	s8 c;
	s32 st;

	end = ptr + len;
	st  = MPVDEL_ST_NONE;
	while (ptr < end) {
		c = *(s8*)ptr++;
		switch (st) {
			case MPVDEL_ST_NONE:
				if (c == 0) {
					st = MPVDEL_ST_ZERO1;
				}
				break;
			case MPVDEL_ST_ZERO1:
				if (c == 0) {
					st = MPVDEL_ST_ZERO2;
				} else {
					st = MPVDEL_ST_NONE;
				}
				break;
			case MPVDEL_ST_ZERO2:
				if (c == 1) {
					st = MPVDEL_ST_CODE;
				} else if (c != 0) {
					st = MPVDEL_ST_NONE;
				}
				break;
			case MPVDEL_ST_CODE:
				if (MPV_CheckDelim(ptr - 4) & mask) {
					return ptr - 4;
				}
				st = MPVDEL_ST_NONE;
				break;
		}
	}
	return NULL;
}

u8* MPV_CopyStm(u8* dst, u8* src, s32 len, s32 mask)
{
	u8* end;
	s8 c;
	s32 st;

	end = src + len;
	st  = MPVDEL_ST_NONE;
	while (src < end) {
		c      = *(s8*)src++;
		*dst++ = c;
		switch (st) {
			case MPVDEL_ST_NONE:
				if (c == 0) {
					st = MPVDEL_ST_ZERO1;
				}
				break;
			case MPVDEL_ST_ZERO1:
				if (c == 0) {
					st = MPVDEL_ST_ZERO2;
				} else {
					st = MPVDEL_ST_NONE;
				}
				break;
			case MPVDEL_ST_ZERO2:
				if (c == 1) {
					st = MPVDEL_ST_CODE;
				} else if (c != 0) {
					st = MPVDEL_ST_NONE;
				}
				break;
			case MPVDEL_ST_CODE:
				if (MPV_CheckDelim(src - 4) & mask) {
					return src;
				}
				st = MPVDEL_ST_NONE;
				break;
		}
	}
	return src;
}
