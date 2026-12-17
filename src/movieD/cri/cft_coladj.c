#include "types.h"

// CRI CFT/GC colour adjustment and depth conversion.
//
// The unit runs from fn_17_5EE48 at 0x5EE48 to the end of the module text at
// 0x604FC. It owns .rodata 0x3420 to 0x3444, .data 0x24538 to 0x24580 (two
// RGB to YCbCr matrices) and .bss 0x1E148 to 0x1E49C. The file name is
// descriptive: the tables it builds correspond to the PS2
// CFT_Make*ColAdjTbl family, and the original name is not recorded.
//
// The matrix helpers fn_17_5FCA4, fn_17_5FE10 and fn_17_5FF98 and the
// converters fn_17_5F5FC, fn_17_5F814 and fn_17_5F9AC are not reconstructed
// yet; the unit is NonMatching.

typedef struct CftColAdj {
	f32 ycc2rgb[9];   // 0x000
	f32 rgb2ycc[9];   // 0x024
	f32 (*cr_tbl)[4]; // 0x048
	f32 (*cb_tbl)[4]; // 0x04C
	f32 (*y_tbl)[4];  // 0x050
	u8 cr_lut[256];   // 0x054
	u8 cb_lut[256];   // 0x154
	u8 y_lut[256];    // 0x254
} CftColAdj;

typedef struct CftZSrc {
	u32* pixels; // 0x00
	u8 unk4[8];  // 0x04
	u32 width;   // 0x0C
} CftZSrc;

typedef struct CftZDst {
	u8 unk0[4];  // 0x00
	u32* pixels; // 0x04
	u32 width;   // 0x08
	s32 height;  // 0x0C
	u32 tiles;   // 0x10
} CftZDst;

f32 lbl_17_data_24538[9] = {
	0.30078125f,
	0.5859375f,
	0.11328125f,
	-0.171875f,
	-0.33984375f,
	0.51171875f,
	0.51171875f,
	-0.4296875f,
	-0.08203125f,
};
f32 lbl_17_data_2455C[9] = {
	0.257f,
	0.504f,
	0.098f,
	-0.148f,
	-0.291f,
	0.439f,
	0.439f,
	-0.368f,
	-0.071f,
};

CftColAdj lbl_17_bss_1E148;

void fn_17_5FE10(f32* src, f32* dst);
void fn_17_5FCA4(f32* a, f32* b, f32* dst);
void fn_17_5FF98(u8* y, u8* cb, u8* cr);

void fn_17_5EE48(void)
{
	s32 i;

	fn_17_5FE10(lbl_17_data_24538, lbl_17_bss_1E148.rgb2ycc);
	for (i = 0; i < 256; i++) {
		lbl_17_bss_1E148.y_tbl[i][1] = lbl_17_bss_1E148.rgb2ycc[0] * (f32)lbl_17_bss_1E148.y_lut[i];
		lbl_17_bss_1E148.y_tbl[i][2] = lbl_17_bss_1E148.rgb2ycc[3] * (f32)lbl_17_bss_1E148.y_lut[i];
		lbl_17_bss_1E148.y_tbl[i][3] = lbl_17_bss_1E148.rgb2ycc[6] * (f32)lbl_17_bss_1E148.y_lut[i];
		lbl_17_bss_1E148.y_tbl[i][0] = 255.0f;
		lbl_17_bss_1E148.cb_tbl[i][1]
		    = lbl_17_bss_1E148.rgb2ycc[1] * ((f32)lbl_17_bss_1E148.cb_lut[i] - 128.0f);
		lbl_17_bss_1E148.cb_tbl[i][2]
		    = lbl_17_bss_1E148.rgb2ycc[4] * ((f32)lbl_17_bss_1E148.cb_lut[i] - 128.0f);
		lbl_17_bss_1E148.cb_tbl[i][3]
		    = lbl_17_bss_1E148.rgb2ycc[7] * ((f32)lbl_17_bss_1E148.cb_lut[i] - 128.0f);
		lbl_17_bss_1E148.cr_tbl[i][1]
		    = lbl_17_bss_1E148.rgb2ycc[2] * ((f32)lbl_17_bss_1E148.cr_lut[i] - 128.0f);
		lbl_17_bss_1E148.cr_tbl[i][2]
		    = lbl_17_bss_1E148.rgb2ycc[5] * ((f32)lbl_17_bss_1E148.cr_lut[i] - 128.0f);
		lbl_17_bss_1E148.cr_tbl[i][3]
		    = lbl_17_bss_1E148.rgb2ycc[8] * ((f32)lbl_17_bss_1E148.cr_lut[i] - 128.0f);
	}
}

void fn_17_5F04C(f32 (*tbl)[4])
{
	lbl_17_bss_1E148.y_tbl  = tbl;
	lbl_17_bss_1E148.cb_tbl = tbl + 256;
	lbl_17_bss_1E148.cr_tbl = tbl + 512;
	fn_17_5FF98(lbl_17_bss_1E148.y_lut, lbl_17_bss_1E148.cb_lut, lbl_17_bss_1E148.cr_lut);
	fn_17_5EE48();
}

void fn_17_5F274(u32* tbl)
{
	u32* ty0 = tbl;
	u32* ty1 = ty0 + 256;
	u32* tcb = ty1 + 256;
	u32* tcr = tcb + 256;
	s32 i;
	f32 v;
	u32 u;

	fn_17_5FF98(lbl_17_bss_1E148.y_lut, lbl_17_bss_1E148.cb_lut, lbl_17_bss_1E148.cr_lut);
	fn_17_5FE10(lbl_17_data_24538, lbl_17_bss_1E148.rgb2ycc);
	fn_17_5FCA4(lbl_17_data_2455C, lbl_17_bss_1E148.rgb2ycc, lbl_17_bss_1E148.ycc2rgb);
	for (i = 0; i < 256; i++) {
		v = lbl_17_bss_1E148.ycc2rgb[0] * (f32)lbl_17_bss_1E148.y_lut[i] + 16.5f;
		if (v < 0.0f) {
			v = 0.0f;
		}
		if (v > 255.0f) {
			v = 255.0f;
		}
		u      = (u32)v;
		ty0[i] = u << 24;
		ty1[i] = u << 8;
		v      = 128.5f
		    + (lbl_17_bss_1E148.ycc2rgb[4] * (f32)lbl_17_bss_1E148.cb_lut[i]
		        - 128.0f * lbl_17_bss_1E148.ycc2rgb[4]);
		if (v < 0.0f) {
			v = 0.0f;
		}
		if (v > 255.0f) {
			v = 255.0f;
		}
		tcb[i] = (u32)v << 16;
		v      = 128.5f
		    + (lbl_17_bss_1E148.ycc2rgb[8] * (f32)lbl_17_bss_1E148.cr_lut[i]
		        - 128.0f * lbl_17_bss_1E148.ycc2rgb[8]);
		if (v < 0.0f) {
			v = 0.0f;
		}
		if (v > 255.0f) {
			v = 255.0f;
		}
		tcr[i] = (u32)v;
	}
}

void fn_17_5F4E8(void) { }

void fn_17_5F4EC(CftZSrc* src, CftZDst* dst, u32* tbl)
{
	s32 row;
	u32 col;
	s32 k;
	u32* s;
	u32* d0;
	u32* d1;
	u32 v;
	u32 a, b, c, e;

	d0 = dst->pixels;
	s  = src->pixels;
	d1 = d0 + 8;
	for (row = 0; row < dst->height / 4; row++) {
		for (col = 0; col < dst->tiles / 4; col++) {
			for (k = 0; k < 4; k++) {
				v = *s;
				s += src->width / 4;
				a     = tbl[v >> 24];
				b     = tbl[(v >> 16) & 0xFF];
				c     = tbl[(v >> 8) & 0xFF];
				e     = tbl[v & 0xFF];
				d0[0] = (a & 0xFFFF0000) | (b >> 16);
				d0[1] = (c & 0xFFFF0000) | (e >> 16);
				d0 += 2;
				d1[0] = (b & 0xFFFF) | (a << 16);
				d1[1] = (e & 0xFFFF) | (c << 16);
				d1 += 2;
			}
			s += 1 - (src->width / 4) * 4;
			d0 += 8;
			d1 += 8;
		}
		d0 += (dst->width - dst->tiles) * 4;
		d1 += (dst->width - dst->tiles) * 4;
		s += (src->width / 4) * 4 - src->width / 4;
	}
}

void fn_17_5F5F8(void) { }

void fn_17_5F9A8(void) { }
