#include "types.h"

// CRI CFT/GC: YCbCr conversion tables and frame converters.
//
// The unit runs from fn_17_5CC3C at 0x5CC3C to the end of fn_17_5EE44 at
// 0x5EE48. It owns .rodata 0x33B8 to 0x3420 (the version string, then the
// literal pool), .data 0x24530 and .bss 0x1CD40 to 0x1E148. The next unit has
// its own literal pool, which repeats 255.0f, so the boundary is not shared.
//
// The PS2 MOVIE.BIN build names the version string cft_ver_str. The function
// names stay fn_17_*: the callers in sfxahn.c and sfxcnv.c use them, and the
// historical GameCube names are not recorded. Where a PS2 counterpart is
// likely, the comment above the function says so as a hypothesis.
//
// fn_17_5E158 and fn_17_5E728 are not reconstructed. They use ps_add and
// ps_merge* on paired singles and load GQR4 with mtspr, which this compiler
// cannot express in C; the unit stays NonMatching until a non-assembly form
// is found.

typedef struct CftWork {
	f32 cr_r[256]; // 0x0000
	f32 cr_g[256]; // 0x0400
	f32 cb_b[256]; // 0x0800
	f32 cb_g[256]; // 0x0C00
	f32 y[256];    // 0x1000
	char* version; // 0x1400
} CftWork;

typedef struct CftArgbTbl {
	f32 y[256][4];  // 0x0000
	f32 cb[256][4]; // 0x1000
	f32 cr[256][4]; // 0x2000
} CftArgbTbl;

typedef struct CftYccPln {
	u8* y;      // 0x00
	u8* cb;     // 0x04
	u8* cr;     // 0x08
	s32 width;  // 0x0C
	s32 cpitch; // 0x10
} CftYccPln;

typedef struct CftFrm {
	u32* pixels; // 0x00
	u32 x;       // 0x04
	u32 rows;    // 0x08
	u32 width;   // 0x0C
	u32 unk10;   // 0x10
	u32 unk14;   // 0x14
	u32 height;  // 0x18
} CftFrm;

char* cft_ver_str = "\nCRI CFT/GC Ver.1.29 Build:May  9 2003 15:17:25\n";

CftWork lbl_17_bss_1CD40;

// HYPOTHESIS: CFT_MakeArgb8888Alp3Tbl (sfxahn.c calls it for the three-level
// alpha table).
void fn_17_5CC3C(CftArgbTbl* tbl)
{
	f32(*y_tbl)[4] = tbl->y;
	f32(*cb)[4]    = tbl->cb;
	f32(*cr)[4]    = tbl->cr;
	s32 i;
	f32 y;

	for (i = 0; i < 256; i++) {
		cb[i][3] = 2.017f * (f32)(i - 128) + 0.5f;
		cb[i][2] = -0.392f * (f32)(i - 128) + 0.5f;
		cb[i][1] = 0.0f;
		cb[i][0] = 0.0f;
		cr[i][3] = 0.0f;
		cr[i][2] = -0.813f * (f32)(i - 128) + 0.5f;
		cr[i][1] = 1.596f * (f32)(i - 128) + 0.5f;
		cr[i][0] = 0.0f;
	}
	for (i = 0; i < 16; i++) {
		y_tbl[i][3] = 0.0f;
		y_tbl[i][2] = 0.0f;
		y_tbl[i][1] = 0.0f;
		y_tbl[i][0] = 0.0f;
	}
	for (i = 16; i < 128; i++) {
		y           = 1.164f * (f32)((((i - 16) * 256) / 112) - 16) + 0.5f;
		y_tbl[i][3] = y;
		y_tbl[i][2] = y;
		y_tbl[i][1] = y;
		y_tbl[i][0] = 127.0f;
	}
	for (i = 128; i < 144; i++) {
		y_tbl[i][3] = 278.696f;
		y_tbl[i][2] = 278.696f;
		y_tbl[i][1] = 278.696f;
		y_tbl[i][0] = 255.0f;
	}
	for (i = 144; i < 256; i++) {
		y           = 1.164f * (f32)((255 - (((i - 144) * 256) / 112)) - 16) + 0.5f;
		y_tbl[i][3] = y;
		y_tbl[i][2] = y;
		y_tbl[i][1] = y;
		y_tbl[i][0] = 255.0f;
	}
}

// HYPOTHESIS: CFT_MakeArgb8888AlpLumiTbl (sfxahn.c calls it for the
// luminance-keyed alpha table).
void fn_17_5D4D0(s32 mode, s32 lo, s32 hi, CftArgbTbl* tbl)
{
	f32(*y_tbl)[4] = tbl->y;
	f32(*cb)[4]    = tbl->cb;
	f32(*cr)[4]    = tbl->cr;
	s32 i;
	f32 y;
	f32 scale;

	for (i = 0; i < 256; i++) {
		y           = 1.164f * (f32)(i - 16) + 0.5f;
		y_tbl[i][3] = y;
		y_tbl[i][2] = y;
		y_tbl[i][1] = y;
		cb[i][3]    = 2.017f * (f32)(i - 128) + 0.5f;
		cb[i][2]    = -0.392f * (f32)(i - 128) + 0.5f;
		cb[i][1]    = 0.0f;
		cb[i][0]    = 0.0f;
		cr[i][3]    = 0.0f;
		cr[i][2]    = -0.813f * (f32)(i - 128) + 0.5f;
		cr[i][1]    = 1.596f * (f32)(i - 128) + 0.5f;
		cr[i][0]    = 0.0f;
	}
	scale = 255.0f / (f32)(hi - lo);
	if (mode == 1) {
		for (i = 0; i < 256; i++) {
			if (i < lo) {
				y_tbl[i][0] = 255.0f;
			} else if (i > hi) {
				y_tbl[i][0] = 0.0f;
			} else {
				y_tbl[i][0] = scale * (f32)(hi - (255 - i));
			}
		}
	} else {
		for (i = 0; i < 256; i++) {
			if (i < lo) {
				y_tbl[i][0] = 0.0f;
			} else if (i > hi) {
				y_tbl[i][0] = 255.0f;
			} else {
				y_tbl[i][0] = scale * (f32)(i - lo);
			}
		}
	}
}

void fn_17_5D75C(CftYccPln* src, void* ydst, void* cdst, s32 dst_width, s32 height)
{
	s32 row;
	s32 col;
	s32 width;
	s32 n;
	f64* d;
	f64* s0;
	f64* s1;
	f64* s2;
	f64* s3;
	f64 t0, t1, t2, t3;
	u32* dw;
	u32* a0;
	u32* a1;
	u32* a2;
	u32* a3;
	u32* b0;
	u32* b1;
	u32* b2;
	u32* b3;
	u32 a, b;
	s32 cw;
	s32 skip;

	width = src->width;
	d     = (f64*)ydst - 1;
	s0    = (f64*)src->y;
	n     = width / 8;
	for (row = 0; row < height / 4; row++) {
		s1 = (f64*)((u8*)s0 + width);
		s2 = (f64*)((u8*)s0 + width * 2);
		s3 = (f64*)((u8*)s0 + width * 3);
		for (col = 0; col < n; col++) {
			__dcbz(d, 8);
			t0 = *s0;
			t1 = *s1;
			t2 = *s2;
			t3 = *s3;
			__dcbt(s0, 8);
			s0++;
			s1++;
			s2++;
			s3++;
			*++d = t0;
			*++d = t1;
			*++d = t2;
			*++d = t3;
		}
		d += ((dst_width - width) / 8) * 4;
		s0 += (width * 3) / 8;
	}

	width = src->width / 2;
	a0    = (u32*)src->cr;
	b0    = (u32*)src->cb;
	dw    = (u32*)cdst - 1;
	n     = width / 4;
	cw    = src->cpitch / 4;
	skip  = (src->cpitch - width) / 4;
	for (row = 0; row < height / 2 / 4; row++) {
		a1 = a0 + cw;
		a2 = a0 + cw * 2;
		a3 = a0 + cw * 3;
		b1 = b0 + cw;
		b2 = b0 + cw * 2;
		b3 = b0 + cw * 3;
		for (col = 0; col < n; col++) {
			__dcbz(dw, 4);
			a     = *a0++;
			b     = *b0++;
			dw[1] = (b & 0xFF000000) | ((a >> 8) & 0xFF0000) | ((b >> 8) & 0xFF00)
			    | ((a >> 16) & 0xFF);
			dw[2] = ((b << 16) & 0xFF000000) | ((a << 8) & 0xFF0000) | ((b << 8) & 0xFF00)
			    | (a & 0xFF);
			a     = *a1++;
			b     = *b1++;
			dw[3] = (b & 0xFF000000) | ((a >> 8) & 0xFF0000) | ((b >> 8) & 0xFF00)
			    | ((a >> 16) & 0xFF);
			dw[4] = ((b << 16) & 0xFF000000) | ((a << 8) & 0xFF0000) | ((b << 8) & 0xFF00)
			    | (a & 0xFF);
			a     = *a2++;
			b     = *b2++;
			dw[5] = (b & 0xFF000000) | ((a >> 8) & 0xFF0000) | ((b >> 8) & 0xFF00)
			    | ((a >> 16) & 0xFF);
			dw[6] = ((b << 16) & 0xFF000000) | ((a << 8) & 0xFF0000) | ((b << 8) & 0xFF00)
			    | (a & 0xFF);
			a     = *a3++;
			b     = *b3++;
			dw[7] = (b & 0xFF000000) | ((a >> 8) & 0xFF0000) | ((b >> 8) & 0xFF00)
			    | ((a >> 16) & 0xFF);
			dw[8] = ((b << 16) & 0xFF000000) | ((a << 8) & 0xFF0000) | ((b << 8) & 0xFF00)
			    | (a & 0xFF);
			dw += 8;
		}
		dw += skip * 8;
		a0 += cw * 3 + skip;
		b0 += cw * 3 + skip;
	}
}

void fn_17_5DA88(CftYccPln* src, CftFrm* dst, u32* tbl)
{
	u32* t0;
	u32* t1;
	u32* t2;
	u32* t3;
	u32 width;
	u32 height;
	u32* y0;
	u32* y1;
	u32* cb;
	u32* cr;
	u32* d0;
	u32* d1;
	u32* end;
	u32* row_end;
	u32 c, r, ya, yb, uv;
	s32 cskip;
	s32 dskip;
	s32 yskip;

	t0 = tbl;
	t1 = t0 + 256;
	t2 = t1 + 256;
	t3 = t2 + 256;
	y0 = (u32*)src->y - 1;
	y1 = y0 + (u32)src->width / 4;
	cb = (u32*)src->cb - 1;
	cr = (u32*)src->cr - 1;
	d0 = dst->pixels - 1;
	if (dst->width == 0) {
		dst->width = 640;
	}
	if (dst->height == 0) {
		dst->height = 480;
	}
	if (src->width > dst->width) {
		width = dst->width;
	} else {
		width = src->width;
		d0 += ((dst->width - dst->x) * 2) / 8;
	}
	if (dst->rows > dst->height) {
		height = dst->height;
	} else {
		height = dst->rows;
		d0 += (dst->width * (dst->height - dst->rows * dst->unk10)) / 4;
	}
	d1    = d0 + (dst->width * dst->unk10 * 2) / 4;
	end   = d0 + dst->unk10 * ((dst->width / 2) * height);
	cskip = (src->cpitch - (s32)width / 2) / 4;
	dskip = ((dst->unk10 * (dst->width * 2) - width) * 2) / 4;
	yskip = (src->width / 4) * 2 - (s32)width / 4;
	while (end > d0) {
		row_end = d0 + (width * 4) / 8;
		while (row_end > d0) {
			__dcbt(y0, 32);
			c     = *++cb;
			r     = *++cr;
			ya    = *++y0;
			yb    = *++y1;
			uv    = t2[c >> 24] | t3[r >> 24];
			*++d0 = t0[ya >> 24] | uv | t1[(ya >> 16) & 0xFF];
			*++d1 = t0[yb >> 24] | uv | t1[(yb >> 16) & 0xFF];
			uv    = t2[(c >> 16) & 0xFF] | t3[(r >> 16) & 0xFF];
			*++d0 = t0[(ya >> 8) & 0xFF] | uv | t1[ya & 0xFF];
			*++d1 = t0[(yb >> 8) & 0xFF] | uv | t1[yb & 0xFF];
			ya    = *++y0;
			yb    = *++y1;
			uv    = t2[(c >> 8) & 0xFF] | t3[(r >> 8) & 0xFF];
			*++d0 = t0[ya >> 24] | uv | t1[(ya >> 16) & 0xFF];
			*++d1 = t0[yb >> 24] | uv | t1[(yb >> 16) & 0xFF];
			uv    = t2[c & 0xFF] | t3[r & 0xFF];
			*++d0 = t0[(ya >> 8) & 0xFF] | uv | t1[ya & 0xFF];
			*++d1 = t0[(yb >> 8) & 0xFF] | uv | t1[yb & 0xFF];
			__dcbt(y1, 32);
			c     = *++cb;
			r     = *++cr;
			ya    = *++y0;
			yb    = *++y1;
			uv    = t2[c >> 24] | t3[r >> 24];
			*++d0 = t0[ya >> 24] | uv | t1[(ya >> 16) & 0xFF];
			*++d1 = t0[yb >> 24] | uv | t1[(yb >> 16) & 0xFF];
			uv    = t2[(c >> 16) & 0xFF] | t3[(r >> 16) & 0xFF];
			*++d0 = t0[(ya >> 8) & 0xFF] | uv | t1[ya & 0xFF];
			*++d1 = t0[(yb >> 8) & 0xFF] | uv | t1[yb & 0xFF];
			ya    = *++y0;
			yb    = *++y1;
			uv    = t2[(c >> 8) & 0xFF] | t3[(r >> 8) & 0xFF];
			*++d0 = t0[ya >> 24] | uv | t1[(ya >> 16) & 0xFF];
			*++d1 = t0[yb >> 24] | uv | t1[(yb >> 16) & 0xFF];
			uv    = t2[c & 0xFF] | t3[r & 0xFF];
			*++d0 = t0[(ya >> 8) & 0xFF] | uv | t1[ya & 0xFF];
			*++d1 = t0[(yb >> 8) & 0xFF] | uv | t1[yb & 0xFF];
		}
		d0 += dskip;
		d1 += dskip;
		y0 += yskip;
		y1 += yskip;
		cb += cskip;
		cr += cskip;
	}
}

void fn_17_5DEAC(CftYccPln* src, CftFrm* dst)
{
	u32 width;
	u32 height;
	u32* y0;
	u32* y1;
	u32* cb;
	u32* cr;
	u32* d0;
	u32* d1;
	u32* end;
	u32* row_end;
	u32 c, r, ya, yb, uv;
	s32 cskip;
	s32 dskip;
	s32 yskip;

	y0 = (u32*)src->y - 1;
	y1 = y0 + (u32)src->width / 4;
	cb = (u32*)src->cb - 1;
	cr = (u32*)src->cr - 1;
	d0 = dst->pixels - 1;
	if (src->width > dst->width) {
		width = dst->width;
	} else {
		width = src->width;
		d0 += ((dst->width - dst->x) * 2) / 8;
	}
	if (dst->rows > dst->height) {
		height = dst->height;
	} else {
		height = dst->rows;
		d0 += (dst->width * (dst->height - dst->rows * dst->unk10)) / 4;
	}
	d1    = d0 + (dst->width * dst->unk10 * 2) / 4;
	end   = d0 + dst->unk10 * ((dst->width / 2) * height);
	cskip = (src->cpitch - (s32)width / 2) / 4;
	dskip = ((dst->unk10 * (dst->width * 2) - width) * 2) / 4;
	yskip = (src->width / 4) * 2 - (s32)width / 4;
	while (end > d0) {
		row_end = d0 + (width * 4) / 8;
		while (row_end > d0) {
			__dcbt(y0, 32);
			c     = *++cb;
			r     = *++cr;
			ya    = *++y0;
			yb    = *++y1;
			uv    = ((c >> 8) & 0xFF0000) | (r >> 24);
			*++d0 = uv | (ya & 0xFF000000) | ((ya >> 8) & 0xFF00);
			*++d1 = uv | (yb & 0xFF000000) | ((yb >> 8) & 0xFF00);
			uv    = (c & 0xFF0000) | ((r >> 16) & 0xFF);
			*++d0 = uv | ((ya << 16) & 0xFF000000) | ((ya << 8) & 0xFF00);
			*++d1 = uv | ((yb << 16) & 0xFF000000) | ((yb << 8) & 0xFF00);
			ya    = *++y0;
			yb    = *++y1;
			uv    = ((c << 8) & 0xFF0000) | ((r >> 8) & 0xFF);
			*++d0 = uv | (ya & 0xFF000000) | ((ya >> 8) & 0xFF00);
			*++d1 = uv | (yb & 0xFF000000) | ((yb >> 8) & 0xFF00);
			uv    = ((c << 16) & 0xFF0000) | (r & 0xFF);
			*++d0 = uv | ((ya << 16) & 0xFF000000) | ((ya << 8) & 0xFF00);
			*++d1 = uv | ((yb << 16) & 0xFF000000) | ((yb << 8) & 0xFF00);
			__dcbt(y1, 32);
			c     = *++cb;
			r     = *++cr;
			ya    = *++y0;
			yb    = *++y1;
			uv    = ((c >> 8) & 0xFF0000) | (r >> 24);
			*++d0 = uv | (ya & 0xFF000000) | ((ya >> 8) & 0xFF00);
			*++d1 = uv | (yb & 0xFF000000) | ((yb >> 8) & 0xFF00);
			uv    = (c & 0xFF0000) | ((r >> 16) & 0xFF);
			*++d0 = uv | ((ya << 16) & 0xFF000000) | ((ya << 8) & 0xFF00);
			*++d1 = uv | ((yb << 16) & 0xFF000000) | ((yb << 8) & 0xFF00);
			ya    = *++y0;
			yb    = *++y1;
			uv    = ((c << 8) & 0xFF0000) | ((r >> 8) & 0xFF);
			*++d0 = uv | (ya & 0xFF000000) | ((ya >> 8) & 0xFF00);
			*++d1 = uv | (yb & 0xFF000000) | ((yb >> 8) & 0xFF00);
			uv    = ((c << 16) & 0xFF0000) | (r & 0xFF);
			*++d0 = uv | ((ya << 16) & 0xFF000000) | ((ya << 8) & 0xFF00);
			*++d1 = uv | ((yb << 16) & 0xFF000000) | ((yb << 8) & 0xFF00);
		}
		d0 += dskip;
		d1 += dskip;
		y0 += yskip;
		y1 += yskip;
		cb += cskip;
		cr += cskip;
	}
}

void fn_17_5E154(void) { }

// Rebuilds the YCbCr factor tables without touching the version pointer.
void fn_17_5EC08(void)
{
	f32* y    = lbl_17_bss_1CD40.y;
	f32* cb_g = lbl_17_bss_1CD40.cb_g;
	f32* cb_b = lbl_17_bss_1CD40.cb_b;
	f32* cr_r = lbl_17_bss_1CD40.cr_r;
	f32* cr_g = lbl_17_bss_1CD40.cr_g;
	s32 i;
	f32 fy, fcb_g, fcb_b, fcr_r, fcr_g;

	for (i = 0; i < 256; i++) {
		fy      = 1.164f * (f32)(i - 16);
		fcb_g   = -0.392f * (f32)(i - 128);
		fcb_b   = 2.017f * (f32)(i - 128);
		fcr_r   = 1.596f * (f32)(i - 128);
		fcr_g   = -0.813f * (f32)(i - 128);
		*y++    = fy;
		*cb_g++ = fcb_g;
		*cb_b++ = fcb_b;
		*cr_r++ = fcr_r;
		*cr_g++ = fcr_g;
	}
}

// Library initialisation: called from sfx.c, records the version string and
// builds the YCbCr factor tables.
void fn_17_5ED04(void)
{
	f32* y    = lbl_17_bss_1CD40.y;
	f32* cb_g = lbl_17_bss_1CD40.cb_g;
	f32* cb_b = lbl_17_bss_1CD40.cb_b;
	f32* cr_r = lbl_17_bss_1CD40.cr_r;
	f32* cr_g = lbl_17_bss_1CD40.cr_g;
	s32 i;
	f32 fy, fcb_g, fcb_b, fcr_r, fcr_g;

	lbl_17_bss_1CD40.version = cft_ver_str;
	for (i = 0; i < 256; i++) {
		fy      = 1.164f * (f32)(i - 16);
		fcb_g   = -0.392f * (f32)(i - 128);
		fcb_b   = 2.017f * (f32)(i - 128);
		fcr_r   = 1.596f * (f32)(i - 128);
		fcr_g   = -0.813f * (f32)(i - 128);
		*y++    = fy;
		*cb_g++ = fcb_g;
		*cb_b++ = fcb_b;
		*cr_r++ = fcr_r;
		*cr_g++ = fcr_g;
	}
}

char* fn_17_5EE10(void)
{
	return cft_ver_str;
}

void fn_17_5EE20(void) { }

void fn_17_5EE24(void) { }

void fn_17_5EE28(void) { }

void fn_17_5EE2C(void) { }

void fn_17_5EE30(void) { }

void fn_17_5EE34(void) { }

void fn_17_5EE38(void) { }

void fn_17_5EE3C(void) { }

void fn_17_5EE40(void) { }

void fn_17_5EE44(void) { }
