/*
 * CRI SFX Z-buffer conversion (SFXZ) for movieD.
 *
 * Builds the tables that turn the luminance of a Z movie frame into 16- or
 * 32-bit depth values: the ZMHDR/ZMVFRM groups of the SFX information tag
 * give the depth range of each frame, the range is spread over the nominal
 * CCIR luminance levels, and the clip planes set with SFXZ_SetZclip turn the
 * linear depth into a perspective depth. The SFXZ_* and sfxzmv_* names and
 * their order are CORROBORATED by the PS2 build symbols (the GameCube code
 * emits them in reverse order); the member and data names are inferred.
 */
#include "types.h"
#include "cri/sfxz.h"

extern void* memset(void* dst, s32 c, u32 n);
extern s32 sscanf(const char* str, const char* fmt, ...);
extern s32 fn_17_E318(void);
extern void fn_17_E338(void* obj, void* arg, const char* msg);

#define SFXZ_HN_MAX 8

/* SFXZ_GetZbufType value of a buffer that takes the original 32-bit depth. */
#define SFXZ_ZBUF_ORG 1

/* Library work area. */
typedef struct SfxzLibWork {
	s32 nused;              /* 0x000 */
	s32 zbuftype;           /* 0x004 */
	s32 nhn;                /* 0x008 */
	SfxzHn hn[SFXZ_HN_MAX]; /* 0x00C */
} SfxzLibWork;

static SfxzLibWork sfxzmv_libwork;

void sfxzmv_InitLibWork(void);
void sfxzmv_SetTagGrp(SFXZ zhn);
void sfxzmv_GetZfrmInf(SFXZ zhn, const char* name, const char* stop, s8** addr, s32* size);
void sfxzmv_MakeOrgZ32Tbl(SFXZ zhn, s32 zmin, s32 zmax, s32* tbl);
void sfxzmv_MakeOrgZ32TblByDirect(SFXZ zhn, u32 zmin, u32 zmax, s32* tbl);
void sfxzmv_MakeOrgZ32TblByCCIR(SFXZ zhn, u32 zmin, u32 zmax, s32* tbl);
void sfxzmv_MakeCnvZ16Tbl(SFXZ zhn, s32 zmin, s32 zmax, u16* tbl);
void sfxzmv_MakeZ16TblFromOrgZ32(SFXZ zhn, u32* org, u16* tbl);
void sfxzmv_MakeCnvZ32Tbl(SFXZ zhn, s32 zmin, s32 zmax, u32* tbl);
void sfxzmv_MakeZ32TblFromOrgZ32(SFXZ zhn, u32* org, u32* tbl);
s32 sfxzmv_IsOkZclip(f32 znear, f32 zfar);
SFXZ sfxzmv_SearchFreeHn(void);
void sfxzmv_InitHn(SFXZ zhn);

void SFXZ_Init(void)
{
	sfxzmv_InitLibWork();
}

void sfxzmv_InitLibWork(void)
{
	memset(&sfxzmv_libwork, 0, sizeof(sfxzmv_libwork));
	sfxzmv_libwork.nhn      = SFXZ_HN_MAX;
	sfxzmv_libwork.zbuftype = 0;
}

void SFXZ_Finish(void) { }

SFXZ SFXZ_Create(void)
{
	SFXZ zhn;

	zhn = sfxzmv_SearchFreeHn();
	if (zhn != NULL) {
		sfxzmv_InitHn(zhn);
		sfxzmv_libwork.nused++;
		zhn->used = 1;
	}
	return zhn;
}

SFXZ sfxzmv_SearchFreeHn(void)
{
	SFXZ zhn;
	s32 i;

	zhn = sfxzmv_libwork.hn;
	for (i = 0; i < sfxzmv_libwork.nhn; i++, zhn++) {
		if (zhn->used == 0) {
			return zhn;
		}
	}
	return NULL;
}

void sfxzmv_InitHn(SFXZ zhn)
{
	zhn->znear = 0.0f;
	zhn->zfar  = 0.0f;
}

void SFXZ_Destroy(SFXZ zhn)
{
	if (zhn == NULL) {
		return;
	}
	zhn->used = 0;
	sfxzmv_libwork.nused--;
}

void SFXZ_SetTagInf(SFXZ zhn, s8* addr, s32 size)
{
	zhn->tagset   = 1;
	zhn->tag.addr = addr;
	zhn->tag.size = size;
	sfxzmv_SetTagGrp(zhn);
}

void sfxzmv_SetTagGrp(SFXZ zhn)
{
	CriChunk tag;
	CriChunk grp;

	if (zhn->tag.addr == NULL) {
		zhn->hdrset   = 1;
		zhn->hdr.addr = NULL;
		zhn->hdr.size = 0;
		zhn->frmset   = 1;
		zhn->frm.addr = NULL;
		zhn->frm.size = 0;
		return;
	}
	tag.addr = zhn->tag.addr;
	tag.size = zhn->tag.size;
	fn_80221610(&tag, "ZMHDR", "SFXINFE", &grp);
	zhn->hdrset   = 1;
	zhn->hdr.addr = grp.addr;
	zhn->hdr.size = grp.size;
	fn_80221610(&tag, "ZMVFRM", "SFXINFE", &grp);
	zhn->frmset   = 1;
	zhn->frm.addr = grp.addr;
	zhn->frm.size = grp.size;
}

void SFXZ_GetTagInf(SFXZ zhn, s8** addr, s32* size)
{
	if (zhn->tagset != 1) {
		*addr = NULL;
		*size = 0;
		return;
	}
	*addr = zhn->tag.addr;
	*size = zhn->tag.size;
}

void SFXZ_GetZfrmRange(SFXZ zhn, s32 frm, s32* zmin, s32* zmax)
{
	s8* addr;
	s32 size;
	s32 unit;
	s32 no;
	s32 lo;
	s32 hi;

	sfxzmv_GetZfrmInf(zhn, "ZMFSIZE", "SFXINFE", &addr, &size);
	if (addr == NULL) {
		*zmin = 0;
		*zmax = 0x7FFFFFFF;
		return;
	}
	sscanf((char*)addr, "%x", &unit);
	sfxzmv_GetZfrmInf(zhn, "ZMFDATA", "SFXINFE", &addr, &size);
	if (addr == NULL) {
		*zmin = 0;
		*zmin = 0x7FFFFFFF;
		return;
	}
	sscanf((char*)addr + unit * frm, "%x %x %x", &no, &lo, &hi);
	*zmin = lo;
	*zmax = hi;
}

void sfxzmv_GetZfrmInf(SFXZ zhn, const char* name, const char* stop, s8** addr, s32* size)
{
	CriChunk frm;
	CriChunk inf;

	if (zhn->frmset != 1 || zhn->frm.addr == NULL) {
		*addr = NULL;
		*size = 0;
		return;
	}
	frm.addr = zhn->frm.addr;
	frm.size = zhn->frm.size;
	fn_80221610(&frm, name, stop, &inf);
	*addr = inf.addr;
	*size = inf.size;
}

void sfxzmv_MakeOrgZ32Tbl(SFXZ zhn, s32 zmin, s32 zmax, s32* tbl)
{
	if (fn_17_E318() == 1) {
		sfxzmv_MakeOrgZ32TblByCCIR(zhn, zmin, zmax, tbl);
	} else {
		sfxzmv_MakeOrgZ32TblByDirect(zhn, zmin, zmax, tbl);
	}
}

void sfxzmv_MakeOrgZ32TblByDirect(SFXZ zhn, u32 zmin, u32 zmax, s32* tbl)
{
	s32 i;
	s32 step;

	if (zmax == (s32)0x80000000) {
		zmax = 0x7FFFFFFF;
	}
	if (zmin == (s32)0x80000000) {
		zmin = 0x7FFFFFFF;
	}
	for (i = 0; i < 9; i++) {
		tbl[i] = 0;
	}
	for (i = 9; i < 17; i++) {
		tbl[i] = zmin;
	}
	if (zmin == zmax) {
		for (i = 17; i < 224; i++) {
			tbl[i] = zmin;
		}
	} else {
		step = (zmax - zmin) / 207;
		for (i = 17; i < 224; i++) {
			tbl[i] = zmin + (i - 17) * step;
		}
	}
	for (i = 224; i < 240; i++) {
		tbl[i] = zmax;
	}
	for (i = 240; i < 256; i++) {
		tbl[i] = 0x7FFFFFFF;
	}
}

void sfxzmv_MakeOrgZ32TblByCCIR(SFXZ zhn, u32 zmin, u32 zmax, s32* tbl)
{
	s32* ztbl;
	u8* ytbl;
	s32 i;
	s32 step;

	ztbl = tbl + 256;
	ytbl = (u8*)(ztbl + 256);
	for (i = 0; i <= 15; i++) {
		ytbl[i] = 0;
	}
	for (i = 16; i <= 235; i++) {
		ytbl[i] = 1.164f * (f32)(i - 16);
	}
	for (i = 236; i <= 255; i++) {
		ytbl[i] = 255;
	}
	if (zmax == (s32)0x80000000) {
		zmax = 0x7FFFFFFF;
	}
	if (zmin == (s32)0x80000000) {
		zmin = 0x7FFFFFFF;
	}
	for (i = 0; i < 9; i++) {
		ztbl[i] = 0;
	}
	for (i = 9; i < 17; i++) {
		ztbl[i] = zmin;
	}
	if (zmin == zmax) {
		for (i = 17; i < 224; i++) {
			ztbl[i] = zmin;
		}
	} else {
		step = (zmax - zmin) / 207;
		for (i = 17; i < 224; i++) {
			ztbl[i] = zmin + (i - 17) * step;
		}
	}
	for (i = 224; i < 240; i++) {
		ztbl[i] = zmax;
	}
	for (i = 240; i < 256; i++) {
		ztbl[i] = 0x7FFFFFFF;
	}
	for (i = 0; i <= 255; i++) {
		tbl[i] = ztbl[ytbl[i]];
	}
}

void SFXZ_MakeCnvZ16Tbl(SFXZ zhn, s32 frm, u16* tbl)
{
	s32 zmin;
	s32 zmax;

	memset(tbl, 0, sizeof(tbl));
	SFXZ_GetZfrmRange(zhn, frm, &zmin, &zmax);
	sfxzmv_MakeCnvZ16Tbl(zhn, zmin, zmax, tbl);
}

void sfxzmv_MakeCnvZ16Tbl(SFXZ zhn, s32 zmin, s32 zmax, u16* tbl)
{
	u32* org;

	org = (u32*)(tbl + 256);
	sfxzmv_MakeOrgZ32Tbl(zhn, zmin, zmax, (s32*)org);
	sfxzmv_MakeZ16TblFromOrgZ32(zhn, org, tbl);
}

void sfxzmv_MakeZ16TblFromOrgZ32(SFXZ zhn, u32* org, u16* tbl)
{
	f64 znear;
	f64 zfar;
	f64 rcp;
	s32 i;

	znear = zhn->znear;
	zfar  = zhn->zfar;
	if (sfxzmv_libwork.zbuftype == SFXZ_ZBUF_ORG) {
		for (i = 0; i < 256; i++) {
			tbl[i] = org[i] >> 15;
		}
	} else {
		rcp = 1.0 / (zfar - znear);
		for (i = 0; i < 256; i++) {
			if (org[i] == 0) {
				org[i] = 1;
			}
			tbl[i] = 65535.0 * zfar * rcp
			    - zfar * (65535.0 * rcp * znear) / (zfar * org[i] / 2147483647.0);
		}
	}
}

void SFXZ_MakeCnvZ32Tbl(SFXZ zhn, s32 frm, u32* tbl)
{
	s32 zmin;
	s32 zmax;

	memset(tbl, 0, sizeof(tbl));
	SFXZ_GetZfrmRange(zhn, frm, &zmin, &zmax);
	sfxzmv_MakeCnvZ32Tbl(zhn, zmin, zmax, tbl);
}

void sfxzmv_MakeCnvZ32Tbl(SFXZ zhn, s32 zmin, s32 zmax, u32* tbl)
{
	u32* org;

	org = tbl + 256;
	sfxzmv_MakeOrgZ32Tbl(zhn, zmin, zmax, (s32*)org);
	sfxzmv_MakeZ32TblFromOrgZ32(zhn, org, tbl);
}

void sfxzmv_MakeZ32TblFromOrgZ32(SFXZ zhn, u32* org, u32* tbl)
{
	f64 znear;
	f64 zfar;
	f64 rcp;
	s32 i;

	znear = zhn->znear;
	zfar  = zhn->zfar;
	if (sfxzmv_libwork.zbuftype == SFXZ_ZBUF_ORG) {
		for (i = 0; i < 256; i++) {
			tbl[i] = org[i] & 0x7FFFFF80;
			tbl[i] <<= 1;
		}
	} else {
		rcp = 1.0 / (zfar - znear);
		for (i = 0; i < 256; i++) {
			if (org[i] == 0) {
				org[i] = 1;
			}
			tbl[i] = 16777215.0 * zfar * rcp
			    - zfar * (16777215.0 * rcp * znear) / (zfar * org[i] / 2147483647.0);
		}
	}
}

void SFXZ_SetZclip(SFXZ zhn, f32 znear, f32 zfar)
{
	if (sfxzmv_IsOkZclip(znear, zfar) != 1) {
		fn_17_E338(NULL, NULL, "E201314: SFXZ_SetZclip : zclip is invalid.");
	}
	zhn->znear = znear;
	zhn->zfar  = zfar;
}

s32 sfxzmv_IsOkZclip(f32 znear, f32 zfar)
{
	s32 ok;

	ok = 1;
	if (zfar <= znear) {
		ok = 0;
	}
	if (zfar - znear < -14.0f) {
		ok = 0;
	}
	return ok;
}

void SFXZ_GetZclip(SFXZ zhn, f32* znear, f32* zfar)
{
	*znear = zhn->znear;
	*zfar  = zhn->zfar;
}

s32 SFXZ_IsSetZclip(SFXZ zhn)
{
	f32 znear;
	f32 zfar;
	s32 set;

	znear = zhn->znear;
	zfar  = zhn->zfar;
	set   = 1;
	if (0.0f == znear && 0.0f == zfar) {
		set = 0;
	}
	return set;
}

void SFXZ_SetZbufType(s32 type)
{
	sfxzmv_libwork.zbuftype = type;
}

s32 SFXZ_GetZbufType(void)
{
	return sfxzmv_libwork.zbuftype;
}
