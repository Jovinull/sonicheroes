#include "cri/mwsfd.h"

/*
 * CRI Sofdec seamless-loop unit: .text 0x5163C--0x520A4, .rodata
 * 0x1808--0x1AF8, .bss 0x1B848--0x1B968. The file name is a placeholder; the
 * original one is UNKNOWN.
 *
 * The PS2 build carries the same 19 functions in the reverse order, which
 * gives their names and SFD/LSC callees (CORROBORATED); the error strings name
 * most of them too. The source keeps the PS2 order.
 *
 * The 0x070 handle byte records whether SFD concatenated playback is linked
 * (set by mwPlyLinkStm); 0x071 is raised when a link is released. 0x074
 * counts the files entered for seamless playback. These meanings follow from
 * the code below; the original field names are UNKNOWN.
 *
 * mwPlyStartSeamless takes the handle untyped and converts it to the internal
 * record after the validity check, in the way CRI's public mwPly* entry
 * points take an opaque player handle. That conversion is what reproduces
 * the extra handle copy where mwPlyStartAfsLp and mwPlyStartFnameLp inline
 * it (VERIFIED by objdiff); the original parameter type is UNKNOWN.
 */

/* Handle status set when an entry fails (CRI MWSFD_STAT_ERROR; value from
 * the store below). */
#define MWSFD_STAT_ERROR 4

extern s32 ADXF_GetFnameRangeEx(s32 patid, s32 fid, char* fname, s32* dir, s32* ofst, s32* nsct);

extern s32 SFD_SetConcatPlay(void* sfd);

extern void LSC_SetLpFlg(void* lsc, s32 flag);
extern s32 LSC_GetFlowLimit(void* lsc);
extern void LSC_SetFlowLimit(void* lsc, s32 min);
extern s32 LSC_GetNumStm(void* lsc);
extern s32 LSC_GetStat(void* lsc);
extern s32 LSC_EntryFname(void* lsc, const char* fname);
extern s32 LSC_GetStmId(void* lsc, s32 no);
extern s32 LSC_GetStmRdSct(void* lsc, s32 id);
extern s32 LSC_GetStmStat(void* lsc, s32 id);
extern char* LSC_GetStmFname(void* lsc, s32 id);
extern s32 LSC_EntryFileRange(void* lsc, const char* fname, s32 dir, s32 ofst, s32 nsct);

/* LSC_Stop and LSC_Start (main.dol). */
extern void fn_8021FAE4(void* lsc);
extern void fn_8021FBA0(void* lsc);

extern void mwSfdStartSj(MwsfdHn mwply, CriStream* sj);
extern void MWSFPLY_SetFlowLimit(MwsfdHn mwply);
extern void MWSFCRE_SetSupplySj(MwsfdHn mwply);

/* Defined below in source order; declared here for the earlier callers. */
void mwPlyReleaseSeamless(MwsfdHn mwply);
void mwPlyEntryAfs(MwsfdHn mwply, s32 patid, s32 fid);
void mwPlyLinkStm(MwsfdHn mwply, s32 sw);

/* File name returned by ADXF_GetFnameRangeEx for an AFS entry. */
char mwsflsc_afsfname[0x120];

void mwPlyEntryFname(MwsfdHn mwply, char* fname)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122633: mwPlyEntryFname: handle is invalid.");
		return;
	}
	if (fname == NULL) {
		MWSFSVM_Error("E10915B: mwPlyEntryFname: fname is NULL.");
		return;
	}
	if (LSC_EntryFname(mwply->lsc, fname) < 0) {
		mwply->stat = MWSFD_STAT_ERROR;
		MWSFSVM_Error("E204021: mwPlyEntryFname: Can't entry file'%s'", fname);
		return;
	}
	mwply->unk74++;
}

void mwPlyStartSeamless(void* mwply)
{
	MwsfdHn mwsfd;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122634: mwPlyStartSeamless: handle is invalid.");
		return;
	}
	mwsfd = (MwsfdHn)mwply;
	mwPlyLinkStm(mwply, 1);
	mwSfdStartSj(mwsfd, mwsfd->sji);
	MWSFPLY_SetFlowLimit(mwsfd);
	fn_8021FBA0(mwsfd->lsc);
	if (mwsfd->sj128 != NULL) {
		mwsfd->sj128->vtbl->reset(mwsfd->sj128);
	}
	MWSFCRE_SetSupplySj(mwsfd);
}

void mwPlySetSeamlessLp(MwsfdHn mwply, s32 flag)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122641: mwPlySetLpFlg: handle is invalid.");
		return;
	}
	LSC_SetLpFlg(mwply->lsc, flag);
}

void mwPlyStartFnameLp(MwsfdHn mwply, char* fname)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122630: mwPlyStartFnameLp: handle is invalid.");
		return;
	}
	if (fname == NULL) {
		MWSFSVM_Error("E10915A: mwPlyStartFnameLp: fname is NULL.");
		return;
	}
	fn_8021FAE4(mwply->lsc);
	mwPlyEntryFname(mwply, fname);
	mwPlySetSeamlessLp(mwply, 1);
	mwPlyStartSeamless(mwply);
}

void mwPlyReleaseLp(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122631: mwPlyReleaseLp: handle is invalid.");
		return;
	}
	mwPlySetSeamlessLp(mwply, 0);
	mwPlyReleaseSeamless(mwply);
}

void mwPlyReleaseSeamless(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122635: mwPlyReleaseSeamless: handle is invalid.");
		return;
	}
	mwPlyLinkStm(mwply, 0);
}

s32 mwPlyGetNumSlFiles(MwsfdHn mwply)
{
	return LSC_GetNumStm(mwply->lsc);
}

void mwPlyEntryAfs(MwsfdHn mwply, s32 patid, s32 fid)
{
	s32 dir;
	s32 ofst;
	s32 nsct;
	void* lsc;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122636: mwPlyEntryAfs: handle is invalid.");
		return;
	}
	lsc = mwply->lsc;
	if (ADXF_GetFnameRangeEx(patid, fid, mwsflsc_afsfname, &dir, &ofst, &nsct) == 0) {
		LSC_EntryFileRange(lsc, mwsflsc_afsfname, dir, ofst, nsct);
		return;
	}
	MWSFSVM_Error("E008311 mwPlyEntryAfs: can't entry pid=%d fid=%d", patid, fid);
}

void mwPlyStartAfsLp(MwsfdHn mwply, s32 patid, s32 fid)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122632: mwPlyStartAfsLp: handle is invalid.");
		return;
	}
	fn_8021FAE4(mwply->lsc);
	mwPlyEntryAfs(mwply, patid, fid);
	mwPlySetSeamlessLp(mwply, 1);
	mwPlyStartSeamless(mwply);
}

char* mwPlyGetSlFname(MwsfdHn mwply, s32 stm_no)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122637: mwPlyGetSlFname: handle is invalid.");
		return NULL;
	}
	if (stm_no >= LSC_GetNumStm(mwply->lsc)) {
		return NULL;
	}
	if (stm_no < 0) {
		MWSFSVM_Error("E10821B : Invalid value of stm_no : %d", stm_no);
		return NULL;
	}
	return LSC_GetStmFname(mwply->lsc, LSC_GetStmId(mwply->lsc, stm_no));
}

s32 MWSFLSC_GetStat(MwsfdHn mwply)
{
	return LSC_GetStat(mwply->lsc);
}

s32 MWSFLSC_GetStmId(MwsfdHn mwply, s32 no)
{
	return LSC_GetStmId(mwply->lsc, no);
}

char* MWSFLSC_GetStmFname(MwsfdHn mwply, s32 id)
{
	return LSC_GetStmFname(mwply->lsc, id);
}

s32 MWSFLSC_GetStmStat(MwsfdHn mwply, s32 id)
{
	return LSC_GetStmStat(mwply->lsc, id);
}

s32 MWSFLSC_GetStmRdSct(MwsfdHn mwply, s32 id)
{
	return LSC_GetStmRdSct(mwply->lsc, id);
}

s32 MWSFLSC_IsFsStatErr(void* lsc)
{
	return LSC_GetStat(lsc) == 3;
}

void MWSFLSC_SetFlowLimit(MwsfdHn mwply, s32 min)
{
	if (mwply->lsc != NULL) {
		LSC_SetFlowLimit(mwply->lsc, min);
	}
}

void MWSFLSC_GetFlowLimit(MwsfdHn mwply, s32* min)
{
	*min = LSC_GetFlowLimit(mwply->lsc);
}

void mwPlyLinkStm(MwsfdHn mwply, s32 sw)
{
	void* sfd;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122642: mwPlyLinkStm: handle is invalid.");
		return;
	}
	sfd = mwply->sfd;
	if (mwply->unk70 == 1 && sw == 0) {
		mwply->unk71 = 1;
	}
	if (mwply->unk70 == 0 && sw == 1) {
		if (SFD_SetConcatPlay(sfd) != 0) {
			MWSFSVM_Error("E99072101 mwPlyLinkStm: can't link stream");
		}
	}
	mwply->unk70 = sw;
}
