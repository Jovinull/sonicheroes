#include "cri/mwsfd.h"

/*
 * CRI Sofdec playback-control unit: .text 0x5865C--0x59804 (21 functions)
 * and its .rodata pool 0x29A8--0x2C40. The file name is a placeholder; the
 * original one is UNKNOWN.
 *
 * Names: most bodies print an error string that names the function. The
 * others take their names from the PS2 build's symbol table, whose functions
 * of this unit come in the reverse order of the GameCube ones and line up one
 * to one with them (CORROBORATED by sizes, strings and the PS2 call
 * relocations, which also name the SFD/MWSTM/MWSFTAG callees).
 *
 * Order: the functions are written in the PS2 order; -inline deferred emits
 * them reversed and lets the start functions inline mwSfdStopDec,
 * mw_sfd_start_ex and the request helpers defined further down.
 *
 * Status (objdiff, -inline deferred): 19 of 21 functions are word-exact.
 * - mwSfdStartFname: retail calls mwSfdStartFnameSub; this source inlines it.
 *   It is the same inline-size gap as mwSfdExecDecSvrHndl in mwsfsvr.c: the
 *   decision moves with the callee's statement count, so the original body is
 *   likely larger at the front end (for example debug macros that expand to
 *   empty statements). HYPOTHESIS; the original statements are UNKNOWN.
 * - MWSFPLY_SetFlowLimit: same instructions, but retail keeps the loaded
 *   buffer size in r5 and the two constant bases in r6/r7. No source shape
 *   tried so far reproduces that allocation.
 * The string relocations of the error calls name the pooled .rodata symbol,
 * as in the other Sofdec units.
 */

#define MWSFD_STAT_STOP      0
#define MWSFD_STAT_PREP      1
#define MWSFD_FNAME_NSCT_MAX 0xFFFFF

extern s32 strlen(const char* s);
extern char* strcpy(char* dst, const char* src);
extern char* strncpy(char* dst, const char* src, s32 n);

extern s32 ADXF_GetFnameRangeEx(s32 patid, s32 fid, char* fname, s32* dir, s32* ofst, s32* nsct);

extern s32 SFD_Standby(void* sfd);
extern s32 SFD_Start(void* sfd);
extern s32 SFD_Stop(void* sfd);
extern s32 SFD_Pause(void* sfd, s32 sw);
extern s32 SFD_GetPaStat(void* sfd);
extern void SFD_GetWritePtr(void* sfd, s32* info);
extern void SFD_AddWritePtr(void* sfd, s32 len);
extern s32 SFD_TermSupply(void* sfd);
extern s32 SFD_GetCond(void* sfd, s32 id, s32* value);

extern s32 MWSTM_GetStat(void* stm);
extern void MWSTM_ReqStop(void* stm);
extern void MWSFD_SetFlowLimit(MwsfdHn mwply, s32 limit);
extern s32 MWSFD_GetPauseBdr(void);
extern CriStream* mwPlyGetInputSj(MwsfdHn mwply);
extern void mwPlyLinkStm(MwsfdHn mwply, s32 sw);
extern void mwlSfdSleepDecSvr(MwsfdHn mwply);
extern void MWSFCRE_SetSupplySj(MwsfdHn mwply);
extern s32 MWSFCRE_ResetSfdHn(MwsfdHn mwply);
extern void MWSFFRM_ClearColAdj(MwsfdHn mwply);
extern void MWSFTAG_ResetAinfSj(MwsfdHn mwply);
extern s32 MWSFTAG_SetAinfSj(MwsfdHn mwply);
extern void MWSFTAG_InitTagInf(MwsfdHn mwply);
extern void MWSFSEE_StartFnameSub1(MwsfdHn mwply, s32 arg1, s32 arg2);
extern void MWSFSEE_StartFnameSub2(MwsfdHn mwply, s32 arg1, s32 arg2);
extern void MWSST_Reset(MwsfdHn mwply);
extern void MWSST_Stop(MwsfdSst* sst);
extern void MWSST_StartSj(MwsfdSst* sst);

/* LSC_Stop and SJMEM_Create (main.dol). */
extern void fn_8021FAE4(void* lsc);
extern CriStream* fn_80220A04(void* addr, s32 len);

/* Defined below in source order; declared here for the earlier callers. */
void mwsfd_InitForStart(MwsfdHn mwply);
void mwSfdStartFnameSub(MwsfdHn mwply, const char* fname, s32 arg2, s32 arg3);
void mwSfdStopDec(MwsfdHn mwply);
void mwSfdPause(MwsfdHn mwply, s32 sw);
void MWSFPLY_RecordFname(MwsfdHn mwply, const char* fname);
void MWSFPLY_ReqStartFname(MwsfdHn mwply, const char* fname);
void MWSFPLY_ReqStartAfs(MwsfdHn mwply, s32 patid, s32 fid);

s32 mwPlySfdStandby(MwsfdHn mwply)
{
	if (SFD_Standby(mwply->sfd) != 0) {
		MWSFLIB_SetErrCode(-311);
		MWSFSVM_Error("E20010703F mwPlySfdStandby: ");
		return -311;
	}
	return 0;
}

s32 mwPlySfdStart(MwsfdHn mwply)
{
	if (SFD_Start(mwply->sfd) != 0) {
		MWSFLIB_SetErrCode(-307);
		MWSFSVM_Error("E20010703G mwPlySfdStart: ");
		return -307;
	}
	return 0;
}

void mwPlySfdGetWritePtr(MwsfdHn mwply, s32* addr, s32* len, s32* ofst)
{
	s32 info[8]; /* SFD write-pointer record; only words 0, 1 and 5 are read (size UNKNOWN) */

	SFD_GetWritePtr(mwply->sfd, info);
	*addr = info[0];
	*len  = info[1];
	*ofst = info[5];
}

void mwPlySfdAddWritePtr(MwsfdHn mwply, s32 len)
{
	void* sfd;

	sfd = mwply->sfd;
	if (len >= 0) {
		SFD_AddWritePtr(sfd, len);
	}
}

s32 mwPlyIsPause(MwsfdHn mwply)
{
	s32 stat;

	stat = SFD_GetPaStat(mwply->sfd);
	switch (stat) {
		case 1:
			return 1;
		case 0:
			return 0;
		default:
			MWSFSVM_Error("E10821A : Invalid value of SFD_GetPaStat : %d", stat);
			return 0;
	}
}

void mwPlyTermSupply(MwsfdHn mwply)
{
	SFD_TermSupply(mwply->sfd);
}

void mw_sfd_start_ex(MwsfdHn mwply)
{
	MwsfdLibWork* lib;

	lib = MWSFLIB_GetLibWorkPtr();
	if (mwply->sfd != NULL) {
		if (MWSFCRE_ResetSfdHn(mwply) != 0) {
			MWSFSVM_Error("E0203263: mw_sfd_start_ex: RESET failed.");
			return;
		}
		MWSST_Reset(mwply);
		MWSFFRM_ClearColAdj(mwply);
		MWSFTAG_ResetAinfSj(mwply);
		if (MWSFTAG_SetAinfSj(mwply) != 0) {
			MWSFSVM_Error("E201213 mw_sfd_start_ex: can't set AddInfSJ");
			return;
		}
		MWSFTAG_InitTagInf(mwply);
	}
	mwsfd_InitForStart(mwply);
	mwPlySfdStandby(mwply);
	mwSfdPause(mwply, mwply->pausesw);
	MWSST_Pause(&mwply->sst, 1);
	MWSST_StartSj(&mwply->sst);
	mwply->unk84 = 0;
	mwply->unk71 = 0;
	mwply->stat  = MWSFD_STAT_PREP;
}

void mwsfd_InitForStart(MwsfdHn mwply)
{
	mwply->unk7C = 0;
	mwply->unk80 = 0;
}

void mwSfdStartFname(MwsfdHn mwply, const char* fname)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122601: mwPlyStartFname: handle is invalid.");
		return;
	}
	if (fname == NULL) {
		MWSFSVM_Error("E10915C: mwPlyStartFname: fname is NULL.");
		return;
	}
	mwSfdStartFnameSub(mwply, fname, 0, -1);
}

void mwSfdStartFnameSub(MwsfdHn mwply, const char* fname, s32 arg2, s32 arg3)
{
	mwply->sj128 = mwply->sji;
	mwSfdStopDec(mwply);
	mw_sfd_start_ex(mwply);
	MWSFPLY_ReqStartFname(mwply, fname);
	MWSFSEE_StartFnameSub1(mwply, arg2, arg3);
	MWSFSEE_StartFnameSub2(mwply, arg2, arg3);
}

void mwSfdStartMem(MwsfdHn mwply, void* addr, s32 len)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122610 mwSfdStartMem: handle is invalid.");
		return;
	}
	mwSfdStopDec(mwply);
	mwply->sjmem->vtbl->destroy(mwply->sjmem);
	mwply->sjmem   = fn_80220A04(addr, len);
	mwply->sj128   = mwply->sjmem;
	mwply->memaddr = addr;
	mwply->memlen  = len;
	mw_sfd_start_ex(mwply);
	MWSFCRE_SetSupplySj(mwply);
}

void mwSfdStartSj(MwsfdHn mwply, CriStream* sj)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122609 mwSfdStartSj: handle is invalid.");
		return;
	}
	mwSfdStopDec(mwply);
	mwply->sj128  = sj;
	mwply->unk13C = 2;
	mwply->unk140 = 0;
	mwply->unk144 = 0;
	mwply->unk148 = 0;
	mw_sfd_start_ex(mwply);
	MWSFCRE_SetSupplySj(mwply);
}

void mwSfdStopDec(MwsfdHn mwply)
{
	void* sfd;

	sfd = mwply->sfd;
	if (sfd != NULL) {
		mwlSfdSleepDecSvr(mwply);
		mwply->stat = MWSFD_STAT_STOP;
		if (SFD_Stop(sfd) != 0) {
			MWSFLIB_SetErrCode(-308);
			MWSFSVM_Error("E2003 mwSfdStop:can't stop SFD");
		}
		MWSST_Stop(&mwply->sst);
		if (mwply->stm != NULL) {
			MWSTM_ReqStop(mwply->stm);
		}
	}
}

void mwSfdStop(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122602 mwSfdStop: handle is invalid.");
		return;
	}
	mwSfdStopDec(mwply);
	mwPlyLinkStm(mwply, 0);
	mwply->unk74 = 0;
	fn_8021FAE4(mwply->lsc);
}

void mwSfdPause(MwsfdHn mwply, s32 sw)
{
	void* sfd;
	s32 cond;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122604 mwSfdPause; handle is invalid.");
		return;
	}
	sfd = mwply->sfd;
	if (mwply->pausesw == 0 && sw == 0) {
		return;
	}
	if (MWSFD_GetPauseBdr() == 1 && mwply->cprm.ftype == 1) {
		if (SFD_GetCond(sfd, 6, &cond) == 0) {
			if (cond == 1) {
				mwlSfdSleepDecSvr(mwply);
			}
		} else {
			mwlSfdSleepDecSvr(mwply);
		}
	}
	if (SFD_Pause(sfd, sw) != 0) {
		MWSFLIB_SetErrCode(-310);
		MWSFSVM_Error("E2007 mwSfdPause; can't pause (%s)", (sw == 1) ? "ON" : "OFF");
	}
	MWSST_Pause(&mwply->sst, sw);
	mwply->pausesw = sw;
}

void mwPlyStartAfs(MwsfdHn mwply, s32 patid, s32 fid)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122638: mwPlyStartAfs: handle is invalid.");
		return;
	}
	mwply->vtbl->startsj(mwply, mwPlyGetInputSj(mwply));
	MWSFPLY_ReqStartAfs(mwply, patid, fid);
	mwply->reqstart = 1;
}

void MWSFPLY_SetFlowLimit(MwsfdHn mwply)
{
	MWSFD_SetFlowLimit(mwply, (s32)(0.8 * mwply->sjbufsize));
}

void mwPlyChkSupply(MwsfdHn mwply)
{
	void* stm;
	void* sfd;
	CriStream* sj;

	stm = mwply->stm;
	sfd = mwply->sfd;
	sj  = mwply->sj128;
	if (stm != NULL && MWSTM_GetStat(stm) == 3) {
		if (sj->vtbl->get(sj, 1) <= 3) {
			SFD_TermSupply(sfd);
		}
	}
}

void MWSFPLY_RecordFname(MwsfdHn mwply, const char* fname)
{
	if (strlen(fname) > mwply->fnamelen) {
		MWSFSVM_Error("E211121: filename is longer.");
		strncpy(mwply->fname, fname, mwply->fnamelen);
	} else {
		strcpy(mwply->fname, fname);
	}
}

void MWSFPLY_ReqStartFname(MwsfdHn mwply, const char* fname)
{
	MWSFPLY_RecordFname(mwply, fname);
	mwply->unk11C   = 0;
	mwply->unk120   = 0;
	mwply->unk124   = MWSFD_FNAME_NSCT_MAX;
	mwply->reqstart = 1;
}

void MWSFPLY_ReqStartAfs(MwsfdHn mwply, s32 patid, s32 fid)
{
	s32 ofst;
	s32 nsct;
	s32 dir;

	if (ADXF_GetFnameRangeEx(patid, fid, mwply->fname, &dir, &ofst, &nsct) == 0) {
		mwply->unk11C   = dir;
		mwply->unk120   = ofst;
		mwply->unk124   = nsct;
		mwply->reqstart = 1;
		return;
	}
	MWSFSVM_Error("E211151: ADXF_GetFnameRangeEx() faild.");
}
