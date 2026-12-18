#ifndef CRI_SFXZ_H
#define CRI_SFXZ_H

#include "types.h"
#include "cri/sj.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * CRI SFX Z-buffer conversion handle (SFXZ). The layout is VERIFIED from the
 * accesses of the movieD sfxzmv unit; the member names are inferred.
 */
typedef struct SfxzHn {
	s32 used;     /* 0x00 */
	s32 unk4;     /* 0x04 */
	s32 tagset;   /* 0x08 SFXZ_SetTagInf was called */
	CriChunk tag; /* 0x0C SFX information tag */
	s32 unk14;    /* 0x14 */
	s32 hdrset;   /* 0x18 */
	CriChunk hdr; /* 0x1C ZMHDR group of the tag */
	s32 unk24;    /* 0x24 */
	s32 frmset;   /* 0x28 */
	CriChunk frm; /* 0x2C ZMVFRM group of the tag */
	s32 unk34;    /* 0x34 */
	s32 unk38;    /* 0x38 */
	f32 znear;    /* 0x3C */
	f32 zfar;     /* 0x40 */
} SfxzHn;

typedef SfxzHn* SFXZ;

void SFXZ_Init(void);
void SFXZ_Finish(void);
SFXZ SFXZ_Create(void);
void SFXZ_Destroy(SFXZ zhn);
void SFXZ_SetTagInf(SFXZ zhn, s8* addr, s32 size);
void SFXZ_GetTagInf(SFXZ zhn, s8** addr, s32* size);
void SFXZ_GetZfrmRange(SFXZ zhn, s32 frm, s32* zmin, s32* zmax);
void SFXZ_MakeCnvZ16Tbl(SFXZ zhn, s32 frm, u16* tbl);
void SFXZ_MakeCnvZ32Tbl(SFXZ zhn, s32 frm, u32* tbl);
void SFXZ_SetZclip(SFXZ zhn, f32 znear, f32 zfar);
void SFXZ_GetZclip(SFXZ zhn, f32* znear, f32* zfar);
s32 SFXZ_IsSetZclip(SFXZ zhn);
void SFXZ_SetZbufType(s32 type);
s32 SFXZ_GetZbufType(void);

#ifdef __cplusplus
}
#endif

#endif
