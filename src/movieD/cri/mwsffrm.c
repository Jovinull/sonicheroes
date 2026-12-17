#include "cri/mwsfd.h"

/*
 * CRI Sofdec frame unit: .text 0x5023C--0x5157C (32 functions) and .rodata
 * 0x1640--0x1808. The file name is a placeholder; the original one is
 * UNKNOWN.
 *
 * Names: the PS2 build carries the same 32 functions in the reverse order
 * (mwPlySetFrmSync .. MWSFFRM_AnalyTotalFrmNum) with matching sizes and calls
 * (CORROBORATED); several error strings also name their function. The frame
 * structures below keep offset names except where a use shows the meaning.
 *
 * Status (objdiff, -inline deferred): 30 of 32 functions are exact.
 * - mwl_convFrmInfFromSFD: retail builds the second 64-bit product (frame
 *   time) as a full signed multiply and keeps two more values in registers
 *   (r14 and up, two stack spills); this source gets mulhw and fewer live
 *   values. The source form that produces it is UNKNOWN.
 * - mwPlyGetCurFrm: same instructions with the handle and frame-record
 *   registers (r29/r30) swapped.
 * The frame-conversion helpers read every field into locals before they
 * store; that form is what keeps mwl_convFrmInfFromSFD out of line in
 * mwPlyGetCurFrm, as in retail.
 */

/* User data attached to an SFD frame. */
typedef struct SfdPicUsr {
	u8* dat; /* 0x0 */
	s32 len; /* 0x4 */
} SfdPicUsr;

/* Frame record returned by SFD_GetFrm. */
typedef struct SfdFrmInf {
	s32 unk0;          /* 0x00 */
	s32 unk4;          /* 0x04 */
	s32 unk8;          /* 0x08 */
	s32 unkC;          /* 0x0C */
	s32 ptype;         /* 0x10 */
	s32 unk14;         /* 0x14 */
	s32 unk18;         /* 0x18 (time unit) */
	s32 buffmt;        /* 0x1C */
	u8* bufadr;        /* 0x20 */
	s32 unk24;         /* 0x24 */
	s32 unk28;         /* 0x28 */
	s32 unk2C;         /* 0x2C */
	s32 unk30;         /* 0x30 */
	s32 unk34;         /* 0x34 */
	SfdPicUsr* picusr; /* 0x38 */
	s32 dtl[7];        /* 0x3C (0x3C is the picture structure) */
} SfdFrmInf;

/* Frame record handed to the application (mwPlyGetCurFrm). */
typedef struct MwsfdFrmInf {
	u8* bufadr;    /* 0x00 */
	s32 buffmt;    /* 0x04 */
	s32 unk8;      /* 0x08 */
	s32 unkC;      /* 0x0C */
	s32 unk10;     /* 0x10 */
	s32 unk14;     /* 0x14 */
	s32 ptype;     /* 0x18 */
	s32 fps;       /* 0x1C */
	s32 unk20;     /* 0x20 */
	s32 unk24;     /* 0x24 */
	s32 unk28;     /* 0x28 */
	s32 unk2C;     /* 0x2C (compared with the handle's add-info count) */
	s32 unk30;     /* 0x30 */
	s32 unk34;     /* 0x34 */
	s32 unk38;     /* 0x38 */
	s32 unk3C;     /* 0x3C */
	u8* usrdat;    /* 0x40 */
	s32 usrdatlen; /* 0x44 */
	s32 frmtype;   /* 0x48 */
} MwsfdFrmInf;

/* Y/C plane layout (SFD and MWSFD forms). */
typedef struct SfdYccPlane {
	s32 unk0; /* 0x0 */
	s32 unk4; /* 0x4 */
	s32 unk8; /* 0x8 */
	s16 unkC; /* 0xC */
	s16 unkE; /* 0xE */
} SfdYccPlane;

typedef struct MwsfdYccPlane {
	s32 unk0;  /* 0x00 */
	s32 unk4;  /* 0x04 */
	s32 unk8;  /* 0x08 */
	s32 unkC;  /* 0x0C */
	s32 unk10; /* 0x10 */
	s32 unk14; /* 0x14 */
} MwsfdYccPlane;

typedef struct MwsfdHdrInf {
	u8 pad0[0x1C];
	s32 totfrm; /* 0x1C */
} MwsfdHdrInf;

extern void* memset(void* dst, s32 c, u32 n);
extern void* memcpy(void* dst, const void* src, u32 n);

extern void* mwPlyGetSfdHn(MwsfdHn mwply);
extern s32 MWSFD_GetUsePicUsr(void);
extern s32 MWSFD_IsFrmDivField(MwsfdHn mwply);
extern void MWSFD_SetColAdj(MwsfdHn mwply, s32 sw);
extern void MWSFSFX_SetColAdj(MwsfdHn mwply, s32 sw);
extern s32 MWSFSFX_IsFrmCcs(MwsfdHn mwply);
extern void MWSFSFX_SetPicUsrDat(MwsfdHn mwply, u8* dat, s32 len);
extern void MWSFTAG_UpdateTagInf(MwsfdHn mwply);
extern void SUD_SearchSudDat(const u8* data, s32 size, const u8** found, s32* found_size);

extern s32 SFD_GetFrm(void* sfd, SfdFrmInf** frm);
extern s32 SFD_RelFrm(void* sfd, SfdFrmInf* frm);
extern s32 SFD_IsNextFrmReady(void* sfd);
extern s32 SFD_GetFps(void* sfd, s32* fps);
extern s32 SFD_GetSofdecHeader(void* sfd, u8** hdr, u32* len);
extern s32 SFD_CalcYccPlane(s32 arg0, s32 arg1, s32 arg2, SfdYccPlane* ycc);
extern void* SFH_Create(u8* hdr, u32 len);
extern void SFH_Destroy(void* sfh);
extern s32 SFH_IsSfdHeader(void* sfh, s32* flag);
extern s32 SFH_IsExistStmId(void* sfh, s32 id, s32* flag);
extern s32 SFH_AnlyFtrColType(void* sfh, s32 id, s32* type);
extern s32 SFH_AnlyMaxFrmNum(void* sfh, s32* num);

s32 mwPlyIsNextFrmReady(MwsfdHn mwply);
void mwsffrm_CheckAinf(MwsfdHn mwply, MwsfdFrmInf* frm);
void mwsffrm_CheckColAdjByFrm(MwsfdHn mwply);
void mwl_convFrmInfFromSFD(MwsfdHn mwply, SfdFrmInf* sfdfrm, MwsfdFrmInf* frm);
void mwsffrm_SetPicUsrInf(MwsfdHn mwply, SfdFrmInf* sfdfrm, MwsfdFrmInf* frm);
s32 mwsffrm_CalcFrmCnt(s32 num, s32 fps, s32 tunit);
s32 mwl_convBufFmtFromSFD(s32 buffmt);
s32 mwl_convPtypeFromSFD(s32 ptype);
s32 mwsffrm_DecideFrmType(MwsfdHn mwply, SfdFrmInf* sfdfrm);
void mwsffrm_SaveFrmDetail(MwsfdHn mwply, SfdFrmInf* sfdfrm);
void mwsffrm_CheckColAdj(MwsfdHn mwply);
void mwsffrm_SfhColAdj(MwsfdHn mwply, void* sfh);
s32 MWSFD_IsEnablePicUsr(MwsfdHn mwply);
void mwsffrm_SavePicUsrDat(MwsfdHn mwply, SfdFrmInf* sfdfrm);
s32 mwl_convBufFmtToSFD(s32 buffmt);
s32 mwl_convPtypeToSFD(s32 ptype);
void mwl_convYccPlaneFromSFD(SfdYccPlane* sfdycc, MwsfdYccPlane* ycc);
s32 mwsffrm_AnalyTotalFrm(void* sfh);

void mwPlySetFrmSync(MwsfdHn mwply, s32 sw)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122629: mwPlySetFrmSync: handle is invalid.");
		return;
	}
	mwply->frmsync = sw;
}

s32 mwPlyGetFrmSync(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2010801: mwPlyGetFrmSync: handle is invalid.");
		return 0;
	}
	return MWSFD_GetFrmSync(mwply);
}

s32 MWSFD_GetFrmSync(MwsfdHn mwply)
{
	return mwply->frmsync;
}

void mwPlyGetCurFrm(MwsfdHn mwply, MwsfdFrmInf* frm)
{
	void* sfd;
	SfdFrmInf* sfdfrm;
	s32 i;
	s32 maxskip;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122614: mwPlyGetCurFrm: handle is invalid.");
		frm->bufadr = NULL;
		return;
	}
	sfd = mwPlyGetSfdHn(mwply);
	SFD_GetFrm(sfd, &sfdfrm);
	if (sfdfrm != NULL && mwply->frmsync == 0) {
		maxskip = mwply->maxskip;
		for (i = 0; i < maxskip; i++) {
			if (mwPlyIsNextFrmReady(mwply) != 1) {
				break;
			}
			SFD_RelFrm(sfd, sfdfrm);
			mwply->unk84++;
			SFD_GetFrm(sfd, &sfdfrm);
		}
	}
	if (sfdfrm != NULL) {
		mwsffrm_CheckColAdj(mwply);
		mwply->unk7C++;
		mwply->curfrm = sfdfrm;
		mwsffrm_SaveFrmDetail(mwply, sfdfrm);
		mwl_convFrmInfFromSFD(mwply, sfdfrm, frm);
		mwsffrm_SavePicUsrDat(mwply, sfdfrm);
		mwsffrm_CheckAinf(mwply, frm);
		mwsffrm_CheckColAdjByFrm(mwply);
		frm->frmtype = mwsffrm_DecideFrmType(mwply, sfdfrm);
		return;
	}
	frm->bufadr = NULL;
}

void mwsffrm_CheckAinf(MwsfdHn mwply, MwsfdFrmInf* frm)
{
	if (mwply->ainfcnt < frm->unk2C) {
		MWSFTAG_UpdateTagInf(mwply);
	}
	mwply->ainfcnt = frm->unk2C;
}

void mwsffrm_CheckColAdjByFrm(MwsfdHn mwply)
{
	if (MWSFD_IsEnablePicUsr(mwply) == 1) {
		if (MWSFSFX_IsFrmCcs(mwply) == 1) {
			MWSFD_SetColAdj(mwply, 1);
		} else {
			MWSFD_SetColAdj(mwply, 0);
		}
	}
}

void mwl_convFrmInfFromSFD(MwsfdHn mwply, SfdFrmInf* sfdfrm, MwsfdFrmInf* frm)
{
	void* sfd;
	u8* bufadr;
	s32 buffmt;
	s32 unk0;
	s32 unk4;
	s32 unk8;
	s32 unkC;
	s32 ptype;
	s32 fps;
	s32 s24;
	s32 s34;
	s32 s28;
	s32 s18;
	s32 s30;
	s32 s2C;

	sfd    = mwply->sfd;
	bufadr = sfdfrm->bufadr;
	buffmt = mwl_convBufFmtFromSFD(sfdfrm->buffmt);
	unk0   = sfdfrm->unk0;
	unk4   = sfdfrm->unk4;
	unk8   = sfdfrm->unk8;
	unkC   = sfdfrm->unkC;
	ptype  = mwl_convPtypeFromSFD(sfdfrm->ptype);
	s24    = sfdfrm->unk24;
	s34    = sfdfrm->unk34;
	s28    = sfdfrm->unk28;
	s18    = sfdfrm->unk18;
	s30    = sfdfrm->unk30;
	s2C    = sfdfrm->unk2C;
	if (SFD_GetFps(sfd, &fps) != 0) {
		MWSFSVM_Error("E201301: MWSFD: GetFps failed.");
	}
	frm->bufadr = bufadr;
	frm->buffmt = buffmt;
	frm->unk8   = unk0;
	frm->unkC   = unk4;
	frm->unk10  = unk8;
	frm->unk14  = unkC;
	frm->ptype  = ptype;
	frm->fps    = fps;
	frm->unk20  = mwsffrm_CalcFrmCnt(s34, fps, s18);
	frm->unk24  = s34;
	frm->unk28  = s18;
	frm->unk2C  = s2C;
	frm->unk30  = mwsffrm_CalcFrmCnt(s30, fps, s18);
	frm->unk34  = s30;
	frm->unk38  = s24;
	frm->unk3C  = s28;
	mwsffrm_SetPicUsrInf(mwply, sfdfrm, frm);
}

void mwsffrm_SetPicUsrInf(MwsfdHn mwply, SfdFrmInf* sfdfrm, MwsfdFrmInf* frm)
{
	SfdPicUsr* picusr;
	u8* dat;
	s32 len;
	u8* inner;
	u8* bufptr;

	inner  = mwply->innerpicusr;
	picusr = sfdfrm->picusr;
	bufptr = mwply->picusrbufptr;
	dat    = picusr->dat;
	len    = picusr->len;
	if (MWSFD_GetUsePicUsr() != 1) {
		frm->usrdat    = NULL;
		frm->usrdatlen = 0;
		return;
	}
	if (bufptr == inner) {
		frm->usrdat    = NULL;
		frm->usrdatlen = 0;
		return;
	}
	if (dat != NULL && len > 4) {
		dat += 4;
		len -= 4;
	}
	frm->usrdat    = dat;
	frm->usrdatlen = len;
}

s32 mwsffrm_CalcFrmCnt(s32 num, s32 fps, s32 tunit)
{
	return (s32)(((s64)num * fps) / ((s64)tunit * 1000));
}

s32 mwl_convBufFmtFromSFD(s32 buffmt)
{
	switch (buffmt) {
		case 1:
			return 1;
		case 2:
			return 2;
		case 3:
			return 3;
		default:
			return 3;
	}
}

s32 mwl_convPtypeFromSFD(s32 ptype)
{
	switch (ptype) {
		case 1:
			return 1;
		case 2:
			return 2;
		case 3:
			return 3;
		case 4:
			return 4;
		default:
			MWSFSVM_Error("mwl_convPtypeFromSFD : Invalid Ptype");
			return 1;
	}
}

s32 mwsffrm_DecideFrmType(MwsfdHn mwply, SfdFrmInf* sfdfrm)
{
	s32 type;

	type = 0;
	switch (sfdfrm->dtl[0]) {
		case 3:
			if (sfdfrm->dtl[2] == 0) {
				type = 2;
			}
			break;
		case 1:
		case 2:
			type = 2;
			break;
		case 0:
		default:
			MWSFSVM_Error("E301271: mwsffrm_DecideFrmType() : Invalid Pstruct");
			break;
	}
	if (MWSFD_GetUsePicUsr() == 1 && MWSFD_IsFrmDivField(mwply) == 1) {
		type = 2;
	}
	return type;
}

void mwsffrm_SaveFrmDetail(MwsfdHn mwply, SfdFrmInf* sfdfrm)
{
	mwply->frmdtl[0] = sfdfrm->dtl[0];
	mwply->frmdtl[1] = sfdfrm->dtl[1];
	mwply->frmdtl[2] = sfdfrm->dtl[2];
	mwply->frmdtl[3] = sfdfrm->dtl[3];
	mwply->frmdtl[4] = sfdfrm->dtl[4];
	mwply->frmdtl[5] = sfdfrm->dtl[5];
	mwply->frmdtl[6] = sfdfrm->dtl[6];
	mwply->unkA4     = 0;
}

void mwsffrm_CheckColAdj(MwsfdHn mwply)
{
	u32 len;
	u8* hdr;
	void* sfh;

	if (mwply->coladjchk == 1) {
		return;
	}
	mwply->coladj    = 0;
	mwply->coladjchk = 1;
	if (SFD_GetSofdecHeader(mwply->sfd, &hdr, &len) != 0) {
		return;
	}
	if (len < 0x800 || hdr == NULL) {
		return;
	}
	sfh = SFH_Create(hdr, len);
	if (sfh == NULL) {
		return;
	}
	mwsffrm_SfhColAdj(mwply, sfh);
	SFH_Destroy(sfh);
}

void mwsffrm_SfhColAdj(MwsfdHn mwply, void* sfh)
{
	s32 issfd;
	s32 exist;
	s32 coltype;

	if (SFH_IsSfdHeader(sfh, &issfd) == 0 || issfd == 0) {
		return;
	}
	if (SFH_IsExistStmId(sfh, 0xE0, &exist) == 0 || exist == 0) {
		return;
	}
	if (SFH_AnlyFtrColType(sfh, 0xE0, &coltype) == 0) {
		return;
	}
	if (coltype == 3) {
		mwply->coladj = 1;
		MWSFSFX_SetColAdj(mwply, 1);
	} else {
		MWSFSFX_SetColAdj(mwply, 0);
	}
}

s32 MWSFD_IsUseColAdj(MwsfdHn mwply)
{
	s32 use;
	s32 chk;
	s32 adj;

	chk = mwply->coladjchk;
	adj = mwply->coladj;
	use = 0;
	if (chk == 1 && adj == 1) {
		use = 1;
	}
	return use;
}

void MWSFFRM_ClearColAdj(MwsfdHn mwply)
{
	mwply->coladjchk = 0;
	mwply->coladj    = 0;
	MWSFSFX_SetColAdj(mwply, 0);
}

void mwsffrm_SavePicUsrDat(MwsfdHn mwply, SfdFrmInf* sfdfrm)
{
	SfdPicUsr* picusr;
	u8* dat;
	s32 len;
	const u8* sud;
	s32 sudlen;

	picusr = sfdfrm->picusr;
	dat    = picusr->dat;
	len    = picusr->len;
	if (MWSFD_GetUsePicUsr() == 1 && mwply->picusrbuf != NULL) {
		if (dat != NULL && len > 4) {
			SUD_SearchSudDat(dat + 4, len - 4, &sud, &sudlen);
		} else {
			sud    = NULL;
			sudlen = 0;
		}
		if (sud != NULL && sudlen > 0) {
			if (sudlen > mwply->picusrbufsize) {
				sudlen = mwply->picusrbufsize;
			}
			memset(mwply->picusrbuf, 0, mwply->picusrbufsize);
			memcpy(mwply->picusrbuf, sud, sudlen);
			mwply->picusrdat = mwply->picusrbuf;
			mwply->picusrlen = sudlen;
		} else {
			mwply->picusrdat = NULL;
			mwply->picusrlen = 0;
		}
		MWSFSFX_SetPicUsrDat(mwply, mwply->picusrdat, mwply->picusrlen);
	}
}

void MWSFD_GetPicUsrDat(MwsfdHn mwply, u8** dat, s32* len)
{
	*dat = mwply->picusrdat;
	*len = mwply->picusrlen;
}

s32 MWSFD_IsEnablePicUsr(MwsfdHn mwply)
{
	return (mwply->picusrdat != NULL) ? 1 : 0;
}

void mwPlyCalcYccPlane(s32 arg0, s32 arg1, s32 arg2, MwsfdYccPlane* ycc)
{
	SfdYccPlane sfdycc;

	SFD_CalcYccPlane(arg0, arg1, arg2, &sfdycc);
	mwl_convYccPlaneFromSFD(&sfdycc, ycc);
}

void mwl_convFrmInfToSFD(MwsfdFrmInf* frm, SfdFrmInf* sfdfrm)
{
	u8* bufadr;
	s32 buffmt;
	s32 unk8;
	s32 unkC;
	s32 unk10;
	s32 unk14;
	s32 ptype;
	s32 unk24;
	s32 unk28;
	s32 unk38;
	s32 unk3C;
	s32 unk2C;

	bufadr         = frm->bufadr;
	buffmt         = mwl_convBufFmtToSFD(frm->buffmt);
	unk8           = frm->unk8;
	unkC           = frm->unkC;
	unk10          = frm->unk10;
	unk14          = frm->unk14;
	ptype          = mwl_convPtypeToSFD(frm->ptype);
	unk24          = frm->unk24;
	unk28          = frm->unk28;
	unk38          = frm->unk38;
	unk3C          = frm->unk3C;
	unk2C          = frm->unk2C;
	sfdfrm->bufadr = bufadr;
	sfdfrm->buffmt = buffmt;
	sfdfrm->unk0   = unk8;
	sfdfrm->unk4   = unkC;
	sfdfrm->unk8   = unk10;
	sfdfrm->unkC   = unk14;
	sfdfrm->ptype  = ptype;
	sfdfrm->unk14  = unk24;
	sfdfrm->unk18  = unk28;
	sfdfrm->unk24  = unk38;
	sfdfrm->unk28  = unk3C;
	sfdfrm->unk2C  = unk2C;
}

s32 mwl_convBufFmtToSFD(s32 buffmt)
{
	switch (buffmt) {
		case 1:
			return 1;
		case 2:
			return 2;
		case 3:
			return 3;
		default:
			return 3;
	}
}

s32 mwl_convPtypeToSFD(s32 ptype)
{
	switch (ptype) {
		case 1:
			return 1;
		case 2:
			return 2;
		case 3:
			return 3;
		case 4:
			return 4;
		default:
			MWSFSVM_Error("mwl_convPtypeToSFD : Invalid Ptype");
			return 1;
	}
}

void mwl_convYccPlaneFromSFD(SfdYccPlane* sfdycc, MwsfdYccPlane* ycc)
{
	ycc->unk0  = sfdycc->unk8;
	ycc->unk4  = sfdycc->unk0;
	ycc->unk8  = sfdycc->unk4;
	ycc->unkC  = sfdycc->unkE;
	ycc->unk10 = sfdycc->unkC;
	ycc->unk14 = sfdycc->unkC;
}

void mwPlyRelCurFrm(MwsfdHn mwply)
{
	SfdFrmInf* sfdfrm;
	s32 getcnt;
	s32 relcnt;
	void* sfd;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122615: mwPlyRelCurFrm: handle is invalid.");
		return;
	}
	sfdfrm = mwply->curfrm;
	getcnt = mwply->unk7C;
	relcnt = mwply->unk80;
	sfd    = mwPlyGetSfdHn(mwply);
	if (getcnt > relcnt) {
		SFD_RelFrm(sfd, sfdfrm);
		mwply->unk80++;
		mwply->unk7C = mwply->unk80;
	}
}

s32 mwPlyIsNextFrmReady(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122618: mwPlyIsNextFrmReady: handle is invalid.");
		return 0;
	}
	return SFD_IsNextFrmReady(mwPlyGetSfdHn(mwply));
}

s32 MWSFD_GetLastFrmCnt(MwsfdHn mwply)
{
	s32 getcnt;
	s32 relcnt;

	getcnt = mwply->unk7C;
	relcnt = mwply->unk80;
	if (getcnt > relcnt) {
		relcnt++;
	} else if (getcnt != relcnt) {
		relcnt = 0;
	}
	return relcnt;
}

s32 mwPlyGetNumSkipDisp(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E202231: mwPlyGetNumSkipDisp: handle is invalid.");
		return 0;
	}
	return mwply->unk84;
}

s32 mwPlyGetTotalFrmNum(MwsfdHn mwply)
{
	u32 len;
	u8* hdr;
	void* sfh;
	s32 issfd;
	s32 num;

	if (SFD_GetSofdecHeader(mwply->sfd, &hdr, &len) != 0) {
		return -1;
	}
	if (len < 0x800 || hdr == NULL) {
		return -1;
	}
	sfh = SFH_Create(hdr, len);
	if (sfh == NULL) {
		return -1;
	}
	if (SFH_IsSfdHeader(sfh, &issfd) == 0 || issfd == 0) {
		SFH_Destroy(sfh);
		return -1;
	}
	num = mwsffrm_AnalyTotalFrm(sfh);
	SFH_Destroy(sfh);
	return num;
}

s32 mwsffrm_AnalyTotalFrm(void* sfh)
{
	s32 num;

	if (SFH_AnlyMaxFrmNum(sfh, &num) == 0) {
		return -1;
	}
	return num;
}

void MWSFFRM_AnalyTotalFrmNum(u8* hdr, u32 len, MwsfdHdrInf* hdrinf)
{
	s32 ofst;
	void* sfh;
	s32 i;
	s32 issfd;

	hdrinf->totfrm = -1;
	if (len < 0x800 || hdr == NULL) {
		return;
	}
	for (i = 2; i <= 3; i++) {
		ofst = (i - 1) * 0x800;
		sfh  = SFH_Create(hdr + ofst, len - ofst);
		if (sfh == NULL) {
			continue;
		}
		if (SFH_IsSfdHeader(sfh, &issfd) == 0 || issfd == 0) {
			SFH_Destroy(sfh);
			continue;
		}
		hdrinf->totfrm = mwsffrm_AnalyTotalFrm(sfh);
		SFH_Destroy(sfh);
		return;
	}
}
