#include "cri/mwsfd.h"

/*
 * CRI Sofdec decode-server unit: .text 0x5ACFC--0x5C0B0 (37 functions) and
 * its .rodata pool 0x3250--0x3338. The file name is a placeholder; the
 * original one is UNKNOWN.
 *
 * Names: MWSFSVR_IsSvrBdrHndl and mwlSfdExecDecSvrPlaying print error
 * strings that name them. The others take their names from the PS2 build's
 * symbol table, whose functions of this unit come in the reverse order of the
 * GameCube ones and line up one to one with them (CORROBORATED by the call
 * graph: the thread procedures call MWSFSVR_DecodeServer, mwPlyExecDecServer
 * calls it with a null object, and MWSFSVR_IsEndDec reads SFD_GetSvrStat).
 *
 * Order: the functions are written in the PS2 order. CodeWarrior's
 * -inline deferred emits them reversed, which is the GameCube order, and lets
 * every caller inline the small helpers defined further down.
 *
 * The SFD callees (SFD_ExecOne, SFD_IsHnSvrWait, SFD_IsSvrWait, SFD_VbIn)
 * and MWSFSEE_ChkSupply take their names from the PS2 call relocations of
 * the matching functions (CORROBORATED). The library-state flag and the vsync
 * counters live in .bss that is not split out with this unit, so they keep
 * their address names.
 *
 * Status: 36 of 37 functions compile to the retail words once
 * mwSfdExecDecSvrHndl stays out of line, but this source lets CodeWarrior
 * inline it into mwsfd_ExecSvrHndl, which retail does not. The inline is
 * size-driven: a callee tree a few front-end statements larger stays out of
 * line, so the original bodies of mwSfdExecDecSvrHndl and its inlined helpers
 * are presumably larger than these (HYPOTHESIS). The extra inline also moves
 * the pooled strings. mwsfd_ExecSvrHndl still swaps its two saved registers
 * (handle and SFD handle) when it is out of line.
 */

#define MWSFD_STAT_ERROR        4
#define MWSFSVR_FORCE_BDR_RETRY 10

extern s32 lbl_17_bss_1BAA4;     /* library initialized (1) */
extern s32 lbl_17_bss_1CD20;     /* vsync counter */
extern s32 lbl_17_bss_1CD24;     /* vsync counter */
extern MwsfdHn lbl_17_bss_1CD28; /* handle handed to the SFD server */

extern s32 ADXM_IsSetupThrd(void);
extern void ADXM_WaitVsync(void);

extern s32 SFD_SetConcatPlay(void* sfd);
extern s32 SFD_TermSupply(void* sfd);
extern s32 SFD_GetHnStat(void* sfd);
extern s32 SFD_GetSvrStat(void);
extern s32 SFD_ExecOne(void* sfd);
extern s32 SFD_IsSvrWait(void);
extern s32 SFD_IsHnSvrWait(void* sfd);
extern void SFD_VbIn(void);

extern s32 LSC_GetNumStm(void* lsc);
extern s32 MWSFLSC_IsFsStatErr(void* lsc);
extern s32 MWSTM_GetStat(void* stm);
extern s32 MWSTM_ReqStart(void* stm);
extern void MWSTM_SetFileRange(void* stm, const char* fname, s32 dir, s32 ofst, s32 nsct);
extern s32 MWSTM_IsFsStatErr(void* stm);
extern s32 MWSST_GetStat(s32* sst);
extern void MWSST_Pause(s32* sst, s32 sw);

extern void mwPlySaveRsc(void);
extern void mwPlyRestoreRsc(void);
extern void mwPlySfdStart(MwsfdHn mwply);
extern void mwSfdPause(MwsfdHn mwply, s32 sw);
extern void MWSFCRE_SetSupplySj(MwsfdHn mwply);
extern void MWSFSEE_ChkSupply(MwsfdHn mwply);

/* Defined below in source order; declared here for the earlier callers. */
s32 MWSFSVR_GetHnMwplySvrFlg(MwsfdHn mwply);
void MWSFD_SetReqSvrBdrHn(MwsfdHn mwply, s32 flag);
s32 MWSFSVR_DecodeServer(void* obj);
s32 MWSFSVR_GetDecSvrFromIprm(void);
s32 MWSFSVR_TimeServer(void);
void mwSfdVsync(void);
void mwsfsvr_ExecCbFnDecSvrTop(void);
void mwsfsvr_ExecCbFnDecSvrEnd(void);
s32 mwSfdExecSvrHndl(MwsfdHn mwply);
s32 mwsfd_ExecSvrHndl(MwsfdHn mwply);
void MWSFSVR_SetHnMwplySvrFlg(MwsfdHn mwply, s32 flag);
void MWSFSVR_SetHnSfdSvrFlg(MwsfdHn mwply, s32 flag);
void MWSFSVR_SetMwsfdSvrFlg(s32 flag);
s32 MWSFD_GetReqSvrBdrLib(void);
void mwlSfdExecDecSvrPrep(MwsfdHn mwply);
void mwlSfdExecDecSvrPlaying(MwsfdHn mwply);
void mwsfd_CheckFsErr(MwsfdHn mwply);
void mwsfsvr_StartPlayback(MwsfdHn mwply);
void mwsfsvr_SyncStartSst(MwsfdHn mwply);
void mwsfsvr_StartSfd(MwsfdHn mwply);
s32 mwsfsvr_StartStream(MwsfdHn mwply);
void mwsfsvr_ExecForceSvrBdr(MwsfdHn mwply);

s32 MWSFSVR_IsEndDec(void)
{
	return SFD_GetSvrStat() != 1;
}

void MWSFSVR_CheckForceSvrBdr(MwsfdHn mwply)
{
	if (MWSFSVR_GetHnMwplySvrFlg(mwply) == 1) {
		mwsfsvr_ExecForceSvrBdr(mwply);
	}
}

void mwsfsvr_ExecForceSvrBdr(MwsfdHn mwply)
{
	s32 i;

	for (i = 0; i < MWSFSVR_FORCE_BDR_RETRY; i++) {
		MWSFD_SetReqSvrBdrHn(mwply, 1);
		ADXM_WaitVsync();
		MWSFD_SetReqSvrBdrHn(mwply, 0);
		if (MWSFSVR_GetHnMwplySvrFlg(mwply) == 0) {
			break;
		}
	}
}

void mwlSfdExecDecSvrPrep(MwsfdHn mwply)
{
	void* sfd;
	s32 lock;
	s32 stat;

	sfd = mwply->sfd;
	if (mwply->reqstart == 1) {
		lock = MWSFSVM_LockThrd();
		if (mwsfsvr_StartStream(mwply) == 1) {
			mwply->reqstart = 0;
		}
		MWSFSVM_UnlockThrd(lock);
	}
	mwsfsvr_StartPlayback(mwply);
	stat = SFD_GetHnStat(sfd);
	if (stat == 4 || stat == 6) {
		mwply->stat = 2;
	}
}

void mwsfsvr_StartPlayback(MwsfdHn mwply)
{
	if (mwply->sst == 1) {
		mwsfsvr_SyncStartSst(mwply);
	} else {
		mwsfsvr_StartSfd(mwply);
	}
}

void mwsfsvr_SyncStartSst(MwsfdHn mwply)
{
	s32* sst;
	s32 sfdstat;
	s32 sststat;

	sst     = &mwply->sst;
	sfdstat = SFD_GetHnStat(mwply->sfd);
	sststat = MWSST_GetStat(sst);
	if (sfdstat != 3 || sststat != 2) {
		return;
	}
	mwPlySfdStart(mwply);
	if (mwply->unk72 == 0) {
		mwSfdPause(mwply, 0);
	}
	if (mwply->unk70 == 1 && SFD_SetConcatPlay(mwply->sfd) != 0) {
		MWSFSVM_Error("E99072103 mwPlyStartXX: can't link stream");
	}
	if (mwply->unk72 == 0) {
		MWSST_Pause(sst, 0);
	}
}

void mwsfsvr_StartSfd(MwsfdHn mwply)
{
	if (SFD_GetHnStat(mwply->sfd) == 3) {
		mwPlySfdStart(mwply);
		if (mwply->unk72 == 0) {
			mwSfdPause(mwply, 0);
		}
		if (mwply->unk70 == 1 && SFD_SetConcatPlay(mwply->sfd) != 0) {
			MWSFSVM_Error("E99072103 mwPlyStartXX: can't link stream");
		}
	}
}

s32 mwsfsvr_StartStream(MwsfdHn mwply)
{
	if (MWSTM_GetStat(mwply->stm) == 2) {
		return -1;
	}
	if (mwply->sj128 != NULL) {
		mwply->sj128->vtbl->reset(mwply->sj128);
	}
	MWSTM_SetFileRange(mwply->stm, mwply->fname, mwply->unk11C, mwply->unk120, mwply->unk124);
	if (MWSTM_ReqStart(mwply->stm) == -1) {
		mwply->stat = MWSFD_STAT_ERROR;
		MWSFLIB_SetErrCode(-102);
		MWSFSVM_Error("E211141 MWSTM_ReqStart: can't start '%s'", mwply->fname);
		mwply->reqstart = 0;
		return -1;
	}
	MWSFCRE_SetSupplySj(mwply);
	return 1;
}

void mwlSfdExecDecSvrPlaying(MwsfdHn mwply)
{
	void* sfd;

	sfd = mwply->sfd;
	if (mwply->unk71 == 1 && LSC_GetNumStm(mwply->lsc) == 0) {
		if (SFD_TermSupply(sfd) != 0) {
			MWSFSVM_Error("E99072102 mwlSfdExecDecSvrPlaying: can't term");
		}
		mwply->unk71 = 0;
	}
	if (SFD_GetHnStat(sfd) == 6) {
		mwply->stat = 3;
	}
}

s32 mwSfdExecDecSvrHndl(MwsfdHn mwply)
{
	switch (mwply->stat) {
		case 0:
			break;
		case 3:
			break;
		case 1:
			mwlSfdExecDecSvrPrep(mwply);
			break;
		case 2:
			mwlSfdExecDecSvrPlaying(mwply);
			break;
	}
	mwsfd_CheckFsErr(mwply);
	MWSFSEE_ChkSupply(mwply);
	return 0;
}

void mwsfd_CheckFsErr(MwsfdHn mwply)
{
	if (mwply->stm != NULL && MWSTM_IsFsStatErr(mwply->stm) != 0) {
		mwply->stat = MWSFD_STAT_ERROR;
	}
	if (mwply->lsc != NULL && MWSFLSC_IsFsStatErr(mwply->lsc) == 1) {
		mwply->stat = MWSFD_STAT_ERROR;
	}
}

s32 MWSFSVR_VsyncThrdProc(void* obj)
{
	if (ADXM_IsSetupThrd() == 1) {
		return MWSFSVR_TimeServer();
	}
	return 0;
}

s32 MWSFSVR_MainThrdProc(void* obj)
{
	s32 ret;

	ret = 0;
	if (ADXM_IsSetupThrd() == 1) {
		if (MWSFSVR_GetDecSvrFromIprm() == 1) {
			ret = MWSFSVR_DecodeServer(obj);
		}
	} else {
		MWSFSVR_TimeServer();
		ret = MWSFSVR_DecodeServer(obj);
	}
	return ret;
}

s32 MWSFSVR_IdleThrdProc(void* obj)
{
	s32 ret;

	ret = 0;
	if (ADXM_IsSetupThrd() == 1 && MWSFSVR_GetDecSvrFromIprm() != 1) {
		ret = MWSFSVR_DecodeServer(obj);
	}
	return ret;
}

s32 MWSFSVR_GetDecSvrFromIprm(void)
{
	return MWSFLIB_GetLibWorkPtr()->decsvr;
}

s32 MWSFSVR_TimeServer(void)
{
	s32 lock;

	lock = MWSFSVM_LockSync();
	mwSfdVsync();
	MWSFSVM_UnlockSync(lock);
	return 0;
}

void mwSfdVsync(void)
{
	MwsfdLibWork* lib;

	lbl_17_bss_1CD20++;
	lbl_17_bss_1CD24++;
	if (lbl_17_bss_1BAA4 == 1) {
		lib = MWSFLIB_GetLibWorkPtr();
		if (MWSFSVM_TestAndSet(&lib->vsyncflg) != 0) {
			if (lbl_17_bss_1BAA4 == 1) {
				SFD_VbIn();
			}
			lib->vsyncflg = 0;
		}
	}
}

void MWSFD_SetCbDecSvr(MwsfdCbFn top, void* topobj, MwsfdCbFn end, void* endobj)
{
	MwsfdLibWork* lib;

	lib           = MWSFLIB_GetLibWorkPtr();
	lib->cbtop    = top;
	lib->cbtopobj = topobj;
	lib->cbend    = end;
	lib->cbendobj = endobj;
}

void mwsfsvr_ExecCbFnDecSvrTop(void)
{
	MwsfdLibWork* lib;

	MwsfdCbFn fn;
	void* obj;

	lib = MWSFLIB_GetLibWorkPtr();
	fn  = lib->cbtop;
	obj = lib->cbtopobj;
	if (fn != NULL) {
		fn(obj);
	}
}

void mwsfsvr_ExecCbFnDecSvrEnd(void)
{
	MwsfdLibWork* lib;

	MwsfdCbFn fn;
	void* obj;

	lib = MWSFLIB_GetLibWorkPtr();
	fn  = lib->cbend;
	obj = lib->cbendobj;
	if (fn != NULL) {
		fn(obj);
	}
}

s32 MWSFSVR_DecodeServer(void* obj)
{
	MwsfdLibWork* lib;
	MwsfdHn mwply;
	s32 i;
	s32 ret;

	if (lbl_17_bss_1BAA4 != 1) {
		return 0;
	}
	lib = MWSFLIB_GetLibWorkPtr();
	if (MWSFSVM_TestAndSet(&lib->svrflg) == 0) {
		return 0;
	}
	mwsfsvr_ExecCbFnDecSvrTop();
	for (i = 0; i < 8; i++) {
		mwply = &lib->objs[i];
		if (mwply != NULL) {
			mwSfdExecSvrHndl(mwply);
		}
	}
	lib         = MWSFLIB_GetLibWorkPtr();
	lib->svrflg = 0;
	ret         = SFD_IsSvrWait() != 1;
	mwsfsvr_ExecCbFnDecSvrEnd();
	return ret;
}

s32 mwSfdExecSvrHndl(MwsfdHn mwply)
{
	if (lbl_17_bss_1BAA4 != 1) {
		return 0;
	}
	if (mwply == NULL) {
		MWSFSVM_Error("E1071901 mwPlyExecSvrHndl: NULL handle.");
		return 0;
	}
	if (mwply->used != 1) {
		return 0;
	}
	if (MWSFSVR_GetHnMwplySvrFlg(mwply) == 1) {
		return 0;
	}
	if (MWSFD_GetReqSvrBdrLib() == 1) {
		return 0;
	}
	return mwsfd_ExecSvrHndl(mwply);
}

s32 mwsfd_ExecSvrHndl(MwsfdHn mwply)
{
	void* sfd;

	sfd = mwply->sfd;
	MWSFSVR_SetHnMwplySvrFlg(mwply, 1);
	if (mwply->used != 1) {
		MWSFSVR_SetHnMwplySvrFlg(mwply, 0);
		return 0;
	}
	lbl_17_bss_1CD28 = mwply;
	MWSFSVR_SetHnSfdSvrFlg(mwply, 1);
	SFD_ExecOne(sfd);
	MWSFSVR_SetHnSfdSvrFlg(mwply, 0);
	if (mwply->stat == 0) {
		mwply->unk68 = 0;
	} else {
		mwply->unk68 = 1;
		mwSfdExecDecSvrHndl(mwply);
	}
	MWSFSVR_SetHnMwplySvrFlg(mwply, 0);
	return SFD_IsHnSvrWait(sfd) != 1;
}

void mwPlyExecDecServer(void)
{
	MWSFSVR_DecodeServer(NULL);
}

s32 mwPlyExecVsyncServer(void)
{
	mwSfdVsync();
	return 0;
}

void MWSFSVR_SetMwsfdSvrFlg(s32 flag)
{
	MWSFLIB_GetLibWorkPtr()->svrflg = flag;
}

s32 MWSFSVR_GetMwsfdSvrFlg(void)
{
	return MWSFLIB_GetLibWorkPtr()->svrflg;
}

void MWSFSVR_SetHnMwplySvrFlg(MwsfdHn mwply, s32 flag)
{
	mwply->mwplysvrflg = flag;
}

s32 MWSFSVR_GetHnMwplySvrFlg(MwsfdHn mwply)
{
	return mwply->mwplysvrflg;
}

void MWSFSVR_SetHnSfdSvrFlg(MwsfdHn mwply, s32 flag)
{
	mwply->sfdsvrflg = flag;
}

s32 MWSFSVR_GetHnSfdSvrFlg(MwsfdHn mwply)
{
	return mwply->sfdsvrflg;
}

s32 MWSFSVR_IsSvrBdrHndl(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2011101: MWSFSVR_IsSvrBdrHndl: handle is invalid.");
		return 0;
	}
	return MWSFSVR_GetHnMwplySvrFlg(mwply) != 1;
}

void MWSFD_SetReqSvrBdrHn(MwsfdHn mwply, s32 flag)
{
	MwsfdLibWork* lib;

	lib              = MWSFLIB_GetLibWorkPtr();
	mwply->reqsvrbdr = flag;
	lib->reqsvrbdr   = flag;
}

s32 MWSFD_GetReqSvrBdrHn(MwsfdHn mwply)
{
	return mwply->reqsvrbdr;
}

s32 MWSFD_GetReqSvrBdrLib(void)
{
	return MWSFLIB_GetLibWorkPtr()->reqsvrbdr;
}

s32 mwPlyIsSvrBdr(void)
{
	return MWSFSVR_GetMwsfdSvrFlg() != 1;
}

void mwlSfdSleepDecSvr(MwsfdHn mwply)
{
	mwPlySaveRsc();
	MWSFD_SetReqSvrBdrHn(mwply, 1);
	MWSFSVM_GotoIdleBorder();
	MWSFD_SetReqSvrBdrHn(mwply, 0);
	mwPlyRestoreRsc();
	MWSFSVR_CheckForceSvrBdr(mwply);
}
