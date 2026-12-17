#include "MSL_C/string.h"
#include "cri/mwsfd.h"
#include "cri/sj.h"

/*
 * CRI Sofdec SFX/tag unit: .text 0x528D4--0x54694, .rodata 0x1AF8--0x22B0.
 * The file name is a placeholder; the original one is UNKNOWN.
 *
 * The MWSFSFX_*, MWSFTAG_*, mwPlyFx* and MWSFD_* functions here connect the
 * player handle to the SFX frame converter and read the add-info (tag) data.
 * The PS2 build carries the same functions, plus eight that this build does
 * not have (MWSFD_Get/SetMaxAlpha, MWSFD_CnvFrmClip*, MWSFD_IsFrmInterlace,
 * MWSFSFX_SetOutBufSize and mwPlyFx{Get,Set}OutBufPitchHeight), in the reverse
 * order; their names and most callees come from it (CORROBORATED). The source
 * keeps the PS2 order.
 *
 * The SFX callees keep their address names (cri/sfxset.h declares most of
 * them, but its SJ prototypes clash with cri/sj.h, so they are declared
 * here with untyped handles); their PS2
 * names, from the call relocations of the matching PS2 functions, are:
 *   fn_17_E810 SFX_Init        fn_17_E758 SFX_SetErrFn  fn_17_E76C SFX_Finish
 *   fn_17_E4E4 SFX_Create      fn_17_E384 SFX_Destroy   fn_17_8D70 SFX_GetTagInf
 *   fn_17_8DA0 SFX_SetTagInf   fn_17_8E4C/fn_17_8E5C SFX_{Get,Set}CnvTable
 *   fn_17_E318/fn_17_E328 SFX_{Get,Set}CcirFx
 *   fn_17_8C68/fn_17_8C70 SFX_{Get,Set}ProgOut
 *   fn_17_8C78/fn_17_8C80 SFX_{Get,Set}SplitField
 *   fn_17_8C88/fn_17_8C90 SFX_{Get,Set}ColAdj
 *   fn_17_8C98/fn_17_8CBC SFX_{Get,Set}ALumiPrm  fn_17_8CE0 SFX_GetZfrmRange
 *   fn_17_8D08/fn_17_8D2C SFX_{Get,Set}Zclip
 *   fn_17_8D50/fn_17_8D58 SFX_{Get,Set}OutZoffset
 *   fn_17_8D60/fn_17_8D68 SFX_{Get,Set}OutZscale
 *   fn_17_8E94/fn_17_8E9C SFX_{Get,Set}CompoMode
 *   fn_17_10AF4 SFX_GetTypeCcs  fn_17_10B20 SFX_GetTypeDivField
 *   fn_17_10B60 SFX_SetPicUsrDat
 *   fn_17_9318/fn_17_9384 SFX_MakeTblZ32/16
 *   fn_17_E2D4 SFX_CnvFrmARGB8888  fn_17_AFFC SFX_CnvFrmYUV422
 *   fn_17_A7D8 SFX_CnvFrmY84C44    fn_17_BD80 SFX_CnvFrmARGB8888Mb
 *   fn_17_92F8 SFX_CnvFrmRGB888    fn_17_A4B4/fn_17_A464 SFX_CnvFrmZ16/32
 *   fn_17_4AF2C SFD_SetUsrSj
 * main.dol: fn_80221300 SJRBF_Create, fn_80221610 SJ_SearchTag.
 *
 * Status (objdiff): 74 of 76 functions are word-exact.
 * - mwsfsfx_SetYcc420plnInfToSfx: the second plane's pointer and width use
 *   swapped scratch registers (r0/r3).
 * - mwsfsfx_CnvFrmInfToSfx: the handle, the SFX record and the string base
 *   take r30/r31/r29 in retail and r29/r30/r31 here, plus the same plane swap.
 * The source form behind either allocation is UNKNOWN.
 */

/* SFX frame description built from an MwsfdFrmInf (0x88 bytes: the callers
 * reserve that much stack for it). */
typedef struct MwsfsfxBufInf {
	u8* ptr;   /* 0x0 */
	s32 width; /* 0x4 */
	s32 lines; /* 0x8 */
	s32 unkC;  /* 0xC */
} MwsfsfxBufInf;

typedef struct MwsfsfxFrmInf {
	s32 fmt;              /* 0x00 */
	MwsfsfxBufInf buf[4]; /* 0x04 */
	s32 width;            /* 0x44 */
	s32 height;           /* 0x48 */
	s32 nfrm;             /* 0x4C */
	s32 tag;              /* 0x50 */
	s32 taglen;           /* 0x54 */
	s32 unk58;            /* 0x58 */
	s32 unk5C;            /* 0x5C */
	s32 picstruct;        /* 0x60 */
	s32 chromafmt;        /* 0x64 */
	s32 dtl[3];           /* 0x68 */
	s32 chromapos[2];     /* 0x74 */
	u8 pad7C[0xC];        /* 0x7C */
} MwsfsfxFrmInf;

/* Creation parameters as the handle embeds them at 0x0C: only the
 * composition mode is read here (HYPOTHESIS: layout of the embedding). */
typedef struct MwsfdCrePrm {
	s32 ftype;     /* 0x00 */
	u8 pad4[0x1C]; /* 0x04 */
	s32 compo;     /* 0x20 */
} MwsfdCrePrm;

/* File type of an MPEG-1 video elementary stream (mwsftag_IsPlayM1V). */
#define MWSFD_FTYPE_M1V 2

/* Composition modes that need the add-info SJ. */
#define MWSFD_COMPO_AUTO 0
#define MWSFD_COMPO_Z    0x101

/* SFD user SJ slot used for add-info data. */
#define MWSFD_USRSJ_AINF 2

extern u32 fn_17_8C68(void* sfx);
extern void fn_17_8C70(void* sfx, u32 sw);
extern u32 fn_17_8C78(void* sfx);
extern void fn_17_8C80(void* sfx, u32 sw);
extern u32 fn_17_8C88(void* sfx);
extern void fn_17_8C90(void* sfx, u32 coladj);
extern void fn_17_8C98(void* sfx, s32* lumi, s32* range, s32* sw);
extern void fn_17_8CBC(void* sfx, s32 lumi, s32 range, s32 sw);
extern void fn_17_8CE0(void* sfx, MwsfsfxFrmInf* frm, s32* zmin, s32* zmax);
extern void fn_17_8D08(void* sfx, f32* znear, f32* zfar);
extern void fn_17_8D2C(void* sfx, f32 znear, f32 zfar);
extern u32 fn_17_8D50(void* sfx);
extern void fn_17_8D58(void* sfx, u32 zoffset);
extern u32 fn_17_8D60(void* sfx);
extern void fn_17_8D68(void* sfx, u32 zscale);
extern void fn_17_8D70(void* sfx, s32* tag, s32* len);
extern void fn_17_8DA0(void* sfx, s32 tag, s32 len);
extern void* fn_17_8E4C(void* sfx, s32 id);
extern void fn_17_8E5C(void* sfx, s32 id, void* tbl);
extern void fn_17_8E74(void* sfx, u32* width, u32* height);
extern void fn_17_8E88(void* sfx, u32 width, u32 height);
extern u32 fn_17_8E94(void* sfx);
extern void fn_17_8E9C(void* sfx, u32 mode);
extern void fn_17_E810(void);
extern void fn_17_E758(void (*func)(void* obj, const char* msg), void* obj);
extern void fn_17_E76C(void);
extern void* fn_17_E4E4(void* work, s32 worksize);
extern void fn_17_E384(void* sfx);
extern s32 fn_17_E318(void);
extern void fn_17_E328(s32 sw);
extern s32 fn_17_10AF4(void* sfx);
extern s32 fn_17_10B20(void* sfx);
extern void fn_17_10B60(void* sfx, u8* dat, s32 len);
extern void fn_17_9318(void* sfx, MwsfsfxFrmInf* frm);
extern void fn_17_9384(void* sfx, MwsfsfxFrmInf* frm);
extern void fn_17_AE20(void* sfx, MwsfsfxFrmInf* frm, void* out);
extern void fn_17_AEC0(void* sfx, MwsfsfxFrmInf* frm, void* out);
extern void fn_17_CC14(void* sfx, MwsfsfxFrmInf* frm, void* out);
extern void fn_17_CCB4(void* sfx, MwsfsfxFrmInf* frm, void* out);
extern void fn_17_E2D4(void* sfx, MwsfsfxFrmInf* frm, void* out);
extern void fn_17_AFFC(void* sfx, MwsfsfxFrmInf* frm, void* out);
extern void fn_17_A7D8(void* sfx, MwsfsfxFrmInf* frm, void* out1, void* out2);
extern void fn_17_BD80(void* sfx, MwsfsfxFrmInf* frm, void* out);
extern void fn_17_92F8(void* sfx, MwsfsfxFrmInf* frm, void* out);
extern void fn_17_A4B4(void* sfx, MwsfsfxFrmInf* frm, void* out);
extern void fn_17_A464(void* sfx, MwsfsfxFrmInf* frm, void* out);
extern s32 fn_17_4AF2C(void* sfd, s32 id, CriStream* sj, s32 arg3);

extern void mwSfdDestroy(MwsfdHn mwply);

/* Defined below in source order; declared here for the earlier callers. */
void mwsfsfx_CnvFrmInfToSfx(MwsfdHn mwply, MwsfdFrmInf* frm, MwsfsfxFrmInf* sfxfrm);
s32 mwsfsfx_CnvFrmFmtTypeToSfx(s32 buffmt);
void mwsfsfx_SetYcc420plnInfToSfx(MwsfdFrmInf* frm, MwsfsfxFrmInf* sfxfrm);
void mwsfsfx_SetNfrm(MwsfdFrmInf* frm, MwsfsfxFrmInf* sfxfrm);
void mwsfsfx_SetSfxBufInf(MwsfsfxBufInf* buf, u8* ptr, s32 width, s32 lines);
void mwsfsfx_SetSfxInfTag(MwsfdHn mwply, MwsfdFrmInf* frm, MwsfsfxFrmInf* sfxfrm);
void mwsfsfx_SetFrmDetail(MwsfdHn mwply, MwsfsfxFrmInf* sfxfrm);
s32 mwsfsfx_CnvPictureStructure(MwsfdHn mwply);
s32 mwsfsfx_CnvSfxChromaFormat(MwsfdHn mwply);
s32 mwsfsfx_CnvSfxChromaPos(s32 pos);
void MWSFSFX_SetCompoMode(MwsfdHn mwply, s32 mode);
void MWSFSFX_SetColAdj(MwsfdHn mwply, s32 coladj);
void mwsftag_GetAinfFromSj(MwsfdHn mwply);
void mwsftag_GetSFXinfFromAinf(MwsfdHn mwply);
s32 MWSFTAG_ClearUsrSj(MwsfdHn mwply);
s32 MWSFSFX_IsFrmCcs(MwsfdHn mwply);

void mwsfsfx_SfxErrCbFn(void* obj, const char* msg)
{
	MWSFSVM_Error(msg);
}

void MWSFSFX_Init(void)
{
	fn_17_E810();
	fn_17_E758(mwsfsfx_SfxErrCbFn, NULL);
}

void MWSFSFX_Finish(void)
{
	fn_17_E76C();
}

s32 MWSFSFX_CalcHnWorkSiz(void)
{
	return 0x301F;
}

void* MWSFSFX_Create(void* work, s32 worksize)
{
	return fn_17_E4E4(work, worksize);
}

void MWSFSFX_Destroy(void* sfx)
{
	fn_17_E384(sfx);
}

void* MWSFSFX_GetSfxHn(MwsfdHn mwply)
{
	return mwply->sfx;
}

void MWSFSFX_SetSfxHn(MwsfdHn mwply, void* sfx)
{
	mwply->sfx = sfx;
}

void MWSFD_CnvFrmInfToSfx(MwsfdHn mwply, MwsfdFrmInf* frm, MwsfsfxFrmInf* sfxfrm)
{
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, sfxfrm);
}

void mwsfsfx_CnvFrmInfToSfx(MwsfdHn mwply, MwsfdFrmInf* frm, MwsfsfxFrmInf* sfxfrm)
{
	sfxfrm->fmt = mwsfsfx_CnvFrmFmtTypeToSfx(frm->buffmt);
	mwsfsfx_SetYcc420plnInfToSfx(frm, sfxfrm);
	mwsfsfx_SetNfrm(frm, sfxfrm);
	mwsfsfx_SetSfxInfTag(mwply, frm, sfxfrm);
	mwsfsfx_SetFrmDetail(mwply, sfxfrm);
}

s32 mwsfsfx_CnvFrmFmtTypeToSfx(s32 buffmt)
{
	switch (buffmt) {
		case 1:
			return 1;
		case 2:
			return 2;
		case 3:
			return 3;
		default:
			MWSFSVM_Error("E201184 : MwsfdBufFmt value is invalid.");
			return 3;
	}
}

void mwsfsfx_SetYcc420plnInfToSfx(MwsfdFrmInf* frm, MwsfsfxFrmInf* sfxfrm)
{
	MwsfdYccPlane ycc;
	s32 width;
	s32 height;

	width          = frm->unk8;
	height         = frm->unkC;
	sfxfrm->width  = width;
	sfxfrm->height = height;
	if (frm->buffmt != 3) {
		mwsfsfx_SetSfxBufInf(&sfxfrm->buf[0], frm->bufadr, width, height);
		return;
	}
	mwPlyCalcYccPlane((s32)frm->bufadr, width, height, &ycc);
	mwsfsfx_SetSfxBufInf(&sfxfrm->buf[0], (u8*)ycc.unk0, ycc.unkC, height);
	mwsfsfx_SetSfxBufInf(&sfxfrm->buf[1], (u8*)ycc.unk4, ycc.unk10, height);
	mwsfsfx_SetSfxBufInf(&sfxfrm->buf[2], (u8*)ycc.unk8, ycc.unk14, height);
}

void mwsfsfx_SetNfrm(MwsfdFrmInf* frm, MwsfsfxFrmInf* sfxfrm)
{
	sfxfrm->nfrm = frm->unk30;
}

void mwsfsfx_SetSfxBufInf(MwsfsfxBufInf* buf, u8* ptr, s32 width, s32 lines)
{
	buf->ptr   = ptr;
	buf->width = width;
	buf->lines = lines;
}

void mwsfsfx_SetSfxInfTag(MwsfdHn mwply, MwsfdFrmInf* frm, MwsfsfxFrmInf* sfxfrm)
{
	s32 tag;
	s32 taglen;

	fn_17_8D70(mwply->sfx, &tag, &taglen);
	sfxfrm->tag    = tag;
	sfxfrm->taglen = taglen;
	sfxfrm->unk58  = 0;
	sfxfrm->unk5C  = 0;
}

void mwsfsfx_SetFrmDetail(MwsfdHn mwply, MwsfsfxFrmInf* sfxfrm)
{
	sfxfrm->picstruct    = mwsfsfx_CnvPictureStructure(mwply);
	sfxfrm->chromafmt    = mwsfsfx_CnvSfxChromaFormat(mwply);
	sfxfrm->dtl[0]       = mwply->frmdtl[2];
	sfxfrm->dtl[1]       = mwply->frmdtl[3];
	sfxfrm->dtl[2]       = mwply->frmdtl[4];
	sfxfrm->chromapos[0] = mwsfsfx_CnvSfxChromaPos(mwply->frmdtl[5]);
	sfxfrm->chromapos[1] = mwsfsfx_CnvSfxChromaPos(mwply->frmdtl[6]);
}

s32 mwsfsfx_CnvPictureStructure(MwsfdHn mwply)
{
	s32 ps;

	ps = 3;
	switch (mwply->frmdtl[0]) {
		case 1:
			ps = 1;
			break;
		case 2:
			ps = 2;
			break;
		case 3:
			ps = 3;
			break;
		default:
			MWSFSVM_Error("E301272 : picture_structure is invalid.");
			break;
	}
	return ps;
}

s32 mwsfsfx_CnvSfxChromaFormat(MwsfdHn mwply)
{
	s32 cf;

	cf = 1;
	switch (mwply->frmdtl[1]) {
		case 1:
			cf = 1;
			break;
		case 2:
			cf = 2;
			break;
		case 3:
			cf = 3;
			break;
		default:
			MWSFSVM_Error("E301273 : chroma_format is invalid.");
			break;
	}
	return cf;
}

s32 mwsfsfx_CnvSfxChromaPos(s32 pos)
{
	s32 cp;

	cp = 1;
	switch (pos) {
		case 0:
			cp = 0;
			break;
		case 1:
			cp = 1;
			break;
		default:
			MWSFSVM_Error("E301274 : chromapos is invalid.");
			break;
	}
	return cp;
}

void MWSFD_SetSfxCnvTbl(MwsfdHn mwply, s32 id, void* tbl)
{
	fn_17_8E5C(mwply->sfx, id, tbl);
}

void* MWSFD_GetSfxCnvTbl(MwsfdHn mwply, s32 id)
{
	return fn_17_8E4C(mwply->sfx, id);
}

void mwPlyFxCnvFrmARGB8888(MwsfdHn mwply, MwsfdFrmInf* frm, void* out)
{
	MwsfsfxFrmInf sfxfrm;
	void* sfx;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E201195: mwPlyFxCnvFrmARGB8888: handle is invalid.");
		return;
	}
	if (frm->bufadr == NULL) {
		MWSFSVM_Error("E201196: mwPlyFxCnvFrmARGB8888: getfrm is failed.");
		return;
	}
	sfx = mwply->sfx;
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
	fn_17_E2D4(sfx, &sfxfrm, out);
}

void mwPlyFxCnvFrmYUV422(MwsfdHn mwply, MwsfdFrmInf* frm, void* out)
{
	MwsfsfxFrmInf sfxfrm;
	void* sfx;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E201197: mwPlyFxCnvFrmYUV422: handle is invalid.");
		return;
	}
	if (frm->bufadr == NULL) {
		MWSFSVM_Error("E201198: mwPlyFxCnvFrmYUV422: getfrm is failed.");
		return;
	}
	sfx = mwply->sfx;
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
	fn_17_AFFC(sfx, &sfxfrm, out);
}

/* The error strings name mwPlyFxCnvFrmYUV422 (as in the PS2 build). */
void mwPlyFxCnvFrmY84C44(MwsfdHn mwply, MwsfdFrmInf* frm, void* out1, void* out2)
{
	MwsfsfxFrmInf sfxfrm;
	void* sfx;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E201199: mwPlyFxCnvFrmYUV422: handle is invalid.");
		return;
	}
	if (frm->bufadr == NULL) {
		MWSFSVM_Error("E2011910: mwPlyFxCnvFrmYUV422: getfrm is failed.");
		return;
	}
	sfx = mwply->sfx;
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
	fn_17_A7D8(sfx, &sfxfrm, out1, out2);
}

void mwPlyFxCnvFrmMbARGB8888(MwsfdHn mwply, MwsfdFrmInf* frm, void* out)
{
	MwsfsfxFrmInf sfxfrm;
	void* sfx;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E212176: mwPlyFxCnvFrmMbARGB8888: handle is invalid.");
		return;
	}
	if (frm->bufadr == NULL) {
		MWSFSVM_Error("E212177: mwPlyFxCnvFrmMbARGB8888: getfrm is failed.");
		return;
	}
	sfx = mwply->sfx;
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
	fn_17_BD80(sfx, &sfxfrm, out);
}

void mwPlyFxCnvFrmRGB888(MwsfdHn mwply, MwsfdFrmInf* frm, void* out)
{
	MwsfsfxFrmInf sfxfrm;
	void* sfx;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E301284: mwPlyFxCnvFrmRGB888: handle is invalid.");
		return;
	}
	if (frm->bufadr == NULL) {
		MWSFSVM_Error("E301285: mwPlyFxCnvFrmRGB888: getfrm is failed.");
		return;
	}
	sfx = mwply->sfx;
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
	fn_17_92F8(sfx, &sfxfrm, out);
}

void mwPlyFxCnvFrmZ16(MwsfdHn mwply, MwsfdFrmInf* frm, void* out)
{
	MwsfsfxFrmInf sfxfrm;
	void* sfx;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2011911: mwPlyFxCnvFrmZ16: handle is invalid.");
		return;
	}
	if (frm->bufadr == NULL) {
		MWSFSVM_Error("E2011912: mwPlyFxCnvFrmZ16: getfrm is failed.");
		return;
	}
	sfx = mwply->sfx;
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
	fn_17_A4B4(sfx, &sfxfrm, out);
}

void mwPlyFxCnvFrmZ32(MwsfdHn mwply, MwsfdFrmInf* frm, void* out)
{
	MwsfsfxFrmInf sfxfrm;
	void* sfx;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2011913: mwPlyFxCnvFrmZ32: handle is invalid.");
		return;
	}
	if (frm->bufadr == NULL) {
		MWSFSVM_Error("E2011914: mwPlyFxCnvFrmZ32: getfrm is failed.");
		return;
	}
	sfx = mwply->sfx;
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
	fn_17_A464(sfx, &sfxfrm, out);
}

void mwPlyFxSetCompoMode(MwsfdHn mwply, s32 mode)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E201214: mwPlyFxSetCompoMode: handle is invalid.");
		return;
	}
	if (mwply->ainfsj == NULL && mode == MWSFD_COMPO_Z) {
		MWSFSVM_Error("E204011: mwPlyFxSetCompoMode: COMPO_Z needs setting in MWPLY Creation.");
		return;
	}
	if (mwply->ainfsj == NULL && mode == MWSFD_COMPO_AUTO) {
		MWSFSVM_Error("E204012: mwPlyFxSetCompoMode: COMPO_AUTO needs setting in MWPLY Creation.");
		return;
	}
	MWSFSFX_SetCompoMode(mwply, mode);
}

void MWSFSFX_SetCompoMode(MwsfdHn mwply, s32 mode)
{
	fn_17_8E9C(mwply->sfx, mode);
}

s32 mwPlyFxGetCompoMode(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2011915: mwPlyFxGetCompoMode: handle is invalid.");
		return 0;
	}
	return fn_17_8E94(mwply->sfx);
}

void MWSFSFX_SetColAdj(MwsfdHn mwply, s32 coladj)
{
	fn_17_8C90(mwply->sfx, coladj);
}

void MWSFD_SetColAdj(MwsfdHn mwply, s32 coladj)
{
	MWSFSFX_SetColAdj(mwply, coladj);
}

s32 MWSFD_GetColAdj(MwsfdHn mwply)
{
	return fn_17_8C88(mwply->sfx);
}

void mwPlyFxSetOutBufSize(MwsfdHn mwply, s32 width, s32 height)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2011916: mwPlyFxSetOutBufSize: handle is invalid.");
		return;
	}
	fn_17_8E88(mwply->sfx, width, height);
}

void mwPlyFxGetOutBufSize(MwsfdHn mwply, u32* width, u32* height)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2011917: mwPlyFxGetOutBufSize: handle is invalid.");
		return;
	}
	fn_17_8E74(mwply->sfx, width, height);
}

void mwPlyFxSetOutZscale(MwsfdHn mwply, u32 zscale)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2011918: mwPlyFxSetOutZscale: handle is invalid.");
		return;
	}
	fn_17_8D68(mwply->sfx, zscale);
}

u32 mwPlyFxGetOutZscale(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2011919: mwPlyFxGetOutZscale: handle is invalid.");
		return 0;
	}
	return fn_17_8D60(mwply->sfx);
}

void mwPlyFxSetOutZoffset(MwsfdHn mwply, u32 zoffset)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2011920: mwPlyFxSetOutZoffset: handle is invalid.");
		return;
	}
	fn_17_8D58(mwply->sfx, zoffset);
}

u32 mwPlyFxGetOutZoffset(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2011921: mwPlyFxGetOutZoffset: handle is invalid.");
		return 0;
	}
	return fn_17_8D50(mwply->sfx);
}

s32 mwsftag_IsPlayM1V(MwsfdHn mwply)
{
	return (mwply->sync == MWSFD_FTYPE_M1V) ? 1 : 0;
}

s32 MWSFTAG_IsUseAinfSj(MwsfdCrePrm* cprm)
{
	if (cprm->compo == MWSFD_COMPO_AUTO || cprm->compo == MWSFD_COMPO_Z) {
		return 1;
	}
	return 0;
}

CriStream* MWSFTAG_CreateAinfSj(MwsfdHn mwply)
{
	CriStream* sj;

	if (MWSFTAG_IsUseAinfSj((MwsfdCrePrm*)&mwply->sync) == 0) {
		return NULL;
	}
	sj = fn_80221300(mwply->ainfbuf, mwply->ainfbufsize, 0);
	if (sj == NULL) {
		MWSFSVM_Error("E201211 mwPlyCreate: can't create AddInfSJ");
		mwSfdDestroy(mwply);
		return NULL;
	}
	return sj;
}

void MWSFTAG_DestroyAinfSj(MwsfdHn mwply)
{
	if (mwply->ainfsj != NULL) {
		mwply->ainfsj->vtbl->stop(mwply->ainfsj);
	}
}

s32 MWSFTAG_SetAinfSj(MwsfdHn mwply)
{
	s32 ret;

	if (mwsftag_IsPlayM1V(mwply) == 1) {
		return 0;
	}
	if (mwply->ainfsj == NULL) {
		return 0;
	}
	ret = fn_17_4AF2C(mwply->sfd, MWSFD_USRSJ_AINF, mwply->ainfsj, 0);
	return (ret != 0) ? -1 : 0;
}

void MWSFTAG_InitTagInf(MwsfdHn mwply)
{
	mwply->ainfflg = 0;
	mwply->ainf    = NULL;
	mwply->ainflen = 0;
	mwply->ainfcnt = -1;
}

void MWSFTAG_ResetAinfSj(MwsfdHn mwply)
{
	if (mwply->ainfsj != NULL) {
		mwply->ainfsj->vtbl->reset(mwply->ainfsj);
	}
}

void MWSFTAG_SetTagInf(MwsfdHn mwply)
{
	if (mwply->ainfsj != NULL && mwply->ainfflg != 1) {
		mwsftag_GetAinfFromSj(mwply);
		mwsftag_GetSFXinfFromAinf(mwply);
	}
}

void MWSFTAG_UpdateTagInf(MwsfdHn mwply)
{
	if (mwply->ainfsj != NULL) {
		mwsftag_GetAinfFromSj(mwply);
		mwsftag_GetSFXinfFromAinf(mwply);
	}
}

/* The search result, buffer and tag locals are what keep this function out
 * of line in MWSFTAG_SetTagInf and MWSFTAG_UpdateTagInf, as in retail
 * (VERIFIED by objdiff; the original statements are a HYPOTHESIS). */
void mwsftag_GetAinfFromSj(MwsfdHn mwply)
{
	CriStream* sj;
	CriChunk src;
	CriChunk tag;
	CriChunk ck;
	u8* ainf;
	u8* buf;
	s8* p;
	s32 n;

	sj = mwply->ainfsj;
	n  = sj->vtbl->get(sj, 1);
	if (n == 0) {
		mwply->ainf    = NULL;
		mwply->ainflen = 0;
		mwply->ainfflg = 1;
		return;
	}
	src.addr = (s8*)mwply->ainfbuf;
	src.size = n;
	p        = fn_80221610(&src, "CRITAGS", "CRITAGE", &tag);
	if (p == NULL) {
		mwply->ainf    = NULL;
		mwply->ainflen = 0;
		mwply->ainfflg = 1;
		return;
	}
	buf = mwply->addinfbuf;
	if (buf != NULL) {
		memcpy(mwply->addinfbuf, tag.addr, tag.size);
		mwply->ainf    = mwply->addinfbuf;
		mwply->ainflen = tag.size;
		mwply->ainfflg = 1;
		sj->vtbl->read(sj, 1, 0x7FFFFFFF, &ck);
		sj->vtbl->put(sj, 0, &ck);
		sj->vtbl->reset(sj);
		return;
	}
	ainf           = (u8*)tag.addr;
	mwply->ainf    = ainf;
	mwply->ainflen = tag.size;
	mwply->ainfflg = 1;
	MWSFTAG_ClearUsrSj(mwply);
}

void mwPlyAttachAddInfBuf(MwsfdHn mwply, u8* buf, s32 size)
{
	if (size < 0x20000) {
		MWSFSVM_Error("W2121001 : mwPlyAttachAddInfBuf(): bufsize is short.");
	}
	mwply->addinfbuf     = buf;
	mwply->addinfbufsize = size;
}

void mwsftag_GetSFXinfFromAinf(MwsfdHn mwply)
{
	CriChunk src;
	CriChunk tag;
	void* sfx;
	u8* ainf;

	ainf = mwply->ainf;
	sfx  = mwply->sfx;
	if (ainf == NULL) {
		fn_17_8DA0(sfx, 0, 0);
		return;
	}
	src.addr = (s8*)ainf;
	src.size = mwply->ainflen;
	if (fn_80221610(&src, "SFXINFS", "SFXINFE", &tag) == NULL) {
		fn_17_8DA0(sfx, 0, 0);
		return;
	}
	fn_17_8DA0(sfx, (s32)tag.addr, tag.size);
}

s32 MWSFTAG_ClearUsrSj(MwsfdHn mwply)
{
	s32 ret;

	if (mwsftag_IsPlayM1V(mwply) == 1) {
		return 0;
	}
	if (mwply->ainfsj == NULL) {
		return 0;
	}
	ret = fn_17_4AF2C(mwply->sfd, MWSFD_USRSJ_AINF, NULL, 0);
	return (ret != 0) ? -1 : 0;
}

void mwPlyFxSetZclip(MwsfdHn mwply, f32 znear, f32 zfar)
{
	fn_17_8D2C(mwply->sfx, znear, zfar);
}

void mwPlyFxGetZclip(MwsfdHn mwply, f32* znear, f32* zfar)
{
	fn_17_8D08(mwply->sfx, znear, zfar);
}

void MWSFD_GetAinfAll(MwsfdHn mwply, u8** ainf, s32* len)
{
	*ainf = mwply->ainf;
	*len  = mwply->ainflen;
}

void MWSFD_GetAinfFx(MwsfdHn mwply, s32* tag, s32* len)
{
	s32 t;
	s32 l;

	fn_17_8D70(mwply->sfx, &t, &l);
	*tag = t;
	*len = l;
}

void MWSFD_GetZfrmRange(MwsfdHn mwply, MwsfdFrmInf* frm, s32* zmin, s32* zmax)
{
	MwsfsfxFrmInf sfxfrm;
	void* sfx;

	sfx = mwply->sfx;
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
	fn_17_8CE0(sfx, &sfxfrm, zmin, zmax);
}

void mwPlyFxSetLumiPrm(MwsfdHn mwply, s32 lumi, s32 range, s32 sw)
{
	fn_17_8CBC(mwply->sfx, lumi, range, sw == 1);
}

void mwPlyFxGetLumiPrm(MwsfdHn mwply, s32* lumi, s32* range, s32* sw)
{
	s32 l;
	s32 r;
	s32 s;

	fn_17_8C98(mwply->sfx, &l, &r, &s);
	if (s == 1) {
		*sw = 1;
	} else {
		*sw = 0;
	}
	*lumi  = l;
	*range = r;
}

void MWSFD_MakeTblZ16(MwsfdHn mwply, MwsfdFrmInf* frm)
{
	MwsfsfxFrmInf sfxfrm;
	void* sfx;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E202283: MWSFD_MakeTblZ16: handle is invalid.");
		return;
	}
	if (frm->bufadr == NULL) {
		MWSFSVM_Error("E202284: MWSFD_MakeTblZ16: getfrm is failed.");
		return;
	}
	sfx = mwply->sfx;
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
	fn_17_9384(sfx, &sfxfrm);
}

void MWSFD_MakeTblZ32(MwsfdHn mwply, MwsfdFrmInf* frm)
{
	MwsfsfxFrmInf sfxfrm;
	void* sfx;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E202285: MWSFD_MakeTblZ32: handle is invalid.");
		return;
	}
	if (frm->bufadr == NULL) {
		MWSFSVM_Error("E202286: MWSFD_MakeTblZ32: getfrm is failed.");
		return;
	}
	sfx = mwply->sfx;
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
	fn_17_9318(sfx, &sfxfrm);
}

void MWSFSFX_SetPicUsrDat(MwsfdHn mwply, u8* dat, s32 len)
{
	fn_17_10B60(mwply->sfx, dat, len);
}

s32 MWSFSFX_IsFrmCcs(MwsfdHn mwply)
{
	return fn_17_10AF4(mwply->sfx);
}

s32 MWSFD_IsFrmDivField(MwsfdHn mwply)
{
	return fn_17_10B20(mwply->sfx);
}

s32 MWSFD_IsFrmCcs(MwsfdHn mwply)
{
	return MWSFSFX_IsFrmCcs(mwply);
}

void MWSFD_SetSplitField(MwsfdHn mwply, u32 sw)
{
	fn_17_8C80(mwply->sfx, sw);
}

u32 MWSFD_GetSplitField(MwsfdHn mwply)
{
	return fn_17_8C78(mwply->sfx);
}

void MWSFD_SetProgOut(MwsfdHn mwply, u32 sw)
{
	fn_17_8C70(mwply->sfx, sw);
}

u32 MWSFD_GetProgOut(MwsfdHn mwply)
{
	return fn_17_8C68(mwply->sfx);
}

void MWSFD_SetCcirFx(s32 sw)
{
	fn_17_E328(sw);
}

s32 MWSFD_GetCcirFx(void)
{
	return fn_17_E318();
}

/* The four half-frame converters share two pairs of error strings that name
 * MWSFD_CnvFrmLowHalfARGB8888 (CRI's own copies). */
void MWSFD_CnvFrmUpHalfARGB8888(MwsfdHn mwply, MwsfdFrmInf* frm, void* out)
{
	MwsfsfxFrmInf sfxfrm;
	void* sfx;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E211052: MWSFD_CnvFrmLowHalfARGB8888: handle is invalid.");
		return;
	}
	if (frm->bufadr == NULL) {
		MWSFSVM_Error("E211053: MWSFD_CnvFrmLowHalfARGB8888: getfrm is failed.");
		return;
	}
	sfx = mwply->sfx;
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
	fn_17_CCB4(sfx, &sfxfrm, out);
}

void MWSFD_CnvFrmLowHalfARGB8888(MwsfdHn mwply, MwsfdFrmInf* frm, void* out)
{
	MwsfsfxFrmInf sfxfrm;
	void* sfx;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E211054: MWSFD_CnvFrmLowHalfARGB8888: handle is invalid.");
		return;
	}
	if (frm->bufadr == NULL) {
		MWSFSVM_Error("E211055: MWSFD_CnvFrmLowHalfARGB8888: getfrm is failed.");
		return;
	}
	sfx = mwply->sfx;
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
	fn_17_CC14(sfx, &sfxfrm, out);
}

void MWSFD_CnvFrmUpHalfYUV422(MwsfdHn mwply, MwsfdFrmInf* frm, void* out)
{
	MwsfsfxFrmInf sfxfrm;
	void* sfx;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E211052: MWSFD_CnvFrmLowHalfARGB8888: handle is invalid.");
		return;
	}
	if (frm->bufadr == NULL) {
		MWSFSVM_Error("E211053: MWSFD_CnvFrmLowHalfARGB8888: getfrm is failed.");
		return;
	}
	sfx = mwply->sfx;
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
	fn_17_AEC0(sfx, &sfxfrm, out);
}

void MWSFD_CnvFrmLowHalfYUV422(MwsfdHn mwply, MwsfdFrmInf* frm, void* out)
{
	MwsfsfxFrmInf sfxfrm;
	void* sfx;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E211054: MWSFD_CnvFrmLowHalfARGB8888: handle is invalid.");
		return;
	}
	if (frm->bufadr == NULL) {
		MWSFSVM_Error("E211055: MWSFD_CnvFrmLowHalfARGB8888: getfrm is failed.");
		return;
	}
	sfx = mwply->sfx;
	mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
	fn_17_AE20(sfx, &sfxfrm, out);
}
