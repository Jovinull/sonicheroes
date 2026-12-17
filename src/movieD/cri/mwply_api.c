#include "cri/mwsfd.h"

/*
 * CRI Sofdec player API unit: .text 0x59804--0x5ACFC (57 functions) and its
 * .rodata pool 0x2C40--0x3250. The file name is a placeholder; the original
 * one is UNKNOWN.
 *
 * Names: most bodies print an error string that names the function (for
 * example "E1122608 mwSfdGetOutPan: handle is invalid."). The others take
 * their names from the PS2 build's symbol table, whose functions of this unit
 * come in the reverse order of the GameCube ones and line up one to one with
 * them (CORROBORATED). mwPlyDetachM2v is HYPOTHESIS: the PS2 build has
 * mwPlyAttachMpa/mwPlyDetachMpa there, and only the attach function's error
 * string survives ("mwPlyAttachM2v").
 *
 * Order: the functions are written in the PS2 order. CodeWarrior's
 * -inline deferred emits them reversed, which is the GameCube order, and it
 * lets the early functions inline MWSFD_IsEnableHndl and mwPlyGetSfdHn,
 * which are defined further down.
 *
 * The handle layout is in cri/mwsfd.h. Callees outside this unit take their
 * PS2 names where the call graph lines them up with the GameCube functions;
 * the others keep their address names.
 */

/* Rounds toward minus infinity; the conversion is written out in both arms,
 * as the retail code repeats it in each branch. */
#define MWPLY_FLOOR(x) (((f64)(s32)(x) > (x)) ? (s32)(x) - 1 : (s32)(x))

extern s32 SFD_GetNumFrm(void* sfd, s32* npool);
extern void SFD_SetMpvCond(void* sfd, s32 id, s32 value);
extern void fn_17_40DB4(void* sfd);
extern void fn_17_40DB8(void* sfd, s32 arg1, s32 arg2);
extern s32 SFD_SetVideoCh(void* sfd, s32 ch);
extern s32 SFD_SetAudioCh(void* sfd, s32 ch);
extern void SFD_SetSpeed(void* sfd, s32 speed);
extern void SFD_GetWritePtr(void* sfd, s32* info);
extern void SFD_GetPlyInf(void* sfd, s32* info);
extern void SFD_GetMvInf(void* sfd, s32* info);
extern void SFD_GetCond(void* sfd, s32 id, s32* value);
extern void fn_17_47A70(void* sfd, s32 id, s32 value);
extern s32 SFD_GetHnStat(void* sfd);
extern s32 fn_17_49574(void* sfd, s32* ncount, s32* tscale);
extern s32 mwPlyGetNumSkipDisp(MwsfdHn mwply);
extern void MWSFLSC_SetFlowLimit(MwsfdHn mwply, s32 limit);
extern s32 MWSTM_GetReadFlg(void* stm);
extern void MWSTM_GetFsizeByte(void* stm, s32* fsize);
extern s32 MWSTM_GetFlowLimit(void* stm);
extern void MWSTM_SetFlowLimit(void* stm, s32 limit);
extern void MWSTM_SetTrSct(void* stm, s32 nsct);
extern void MWSTM_SetRdSct(void* stm, s32 nsct);

s32 MWSFD_IsEnableHndl(MwsfdHn mwply);
void* mwPlyGetSfdHn(MwsfdHn mwply);

void mwPlySetAudioSw(MwsfdHn mwply, s32 sw)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122617 mwPlySetAudioSw: handle is invalid.");
		return;
	}
	fn_17_47A70(mwply->sfd, 6, sw);
}

void* mwPlyGetSfdHn(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122640: mwPlyGetSfdHn: handle is invalid.");
		return NULL;
	}
	return mwply->sfd;
}

void* mwPlyGetAdxtHn(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122639: mwPlyGetAdxtHn: handle is invalid.");
		return NULL;
	}
	return mwply->adxt;
}

s32 mwPlyGetNumSkipDec(MwsfdHn mwply);

s32 mwPlyGetNumDropFrm(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E202232: mwPlyGetNumDropFrm: handle is invalid.");
		return 0;
	}
	return mwPlyGetNumSkipDec(mwply) + mwPlyGetNumSkipDisp(mwply);
}

s32 mwPlyGetNumSkipDec(MwsfdHn mwply)
{
	s32 info[0x10];

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122619: mwPlyGetNumSkipDec: handle is invalid.");
		return 0;
	}
	SFD_GetPlyInf(mwPlyGetSfdHn(mwply), info);
	return info[1] - info[4];
}

void mwPlySetBpicSkip(MwsfdHn mwply, s32 sw)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122628: mwPlySetBpicSkip: handle is invalid.");
		return;
	}
	fn_17_47A70(mwply->sfd, 4, sw != 1);
}

void mwPlySetAudioCh(MwsfdHn mwply, s32 ch)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122616 mwPlySetAudioCh: handle is invalid.");
		return;
	}
	if (SFD_SetAudioCh(mwply->sfd, ch) != 0) {
		MWSFSVM_Error("E10911A mwPlySetAudioCh: Invalid ch no.");
	}
}

s32 mwPlyGetNumAudioCh(MwsfdHn mwply)
{
	s32 info[0x10];

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2080801 mwPlyGetNumAudioCh: handle is invalid.");
		return -1;
	}
	SFD_GetMvInf(mwply->sfd, info);
	return info[9];
}

void mwPlySetVideoCh(MwsfdHn mwply, s32 ch)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2080601 mwPlySetVideoCh: handle is invalid.");
		return;
	}
	if (SFD_SetVideoCh(mwply->sfd, ch) != 0) {
		MWSFSVM_Error("E2080602 mwPlySetVideoCh: Invalid ch no.");
	}
}

s32 mwPlyGetNumVideoCh(MwsfdHn mwply)
{
	s32 info[0x10];

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2080802 mwPlyGetNumVideoCh: handle is invalid.");
		return -1;
	}
	SFD_GetMvInf(mwply->sfd, info);
	return info[10];
}

void MWSFD_GetPlyInf(MwsfdHn mwply, s32* info)
{
	SFD_GetPlyInf(mwply->sfd, info);
}

void MWSFD_GetMvInf(MwsfdHn mwply, s32* info)
{
	SFD_GetMvInf(mwply->sfd, info);
}

void MWSFD_SetCond(MwsfdHn mwply, s32 id, s32 value)
{
	fn_17_47A70(mwply != NULL ? mwply->sfd : NULL, id, value);
}

void MWSFD_GetCond(MwsfdHn mwply, s32 id, s32* value)
{
	SFD_GetCond(mwply != NULL ? mwply->sfd : NULL, id, value);
}

void* MWSFD_GetStmHn(MwsfdHn mwply)
{
	return mwply->stm;
}

s32 MWSFD_GetInputSjBufSize(MwsfdHn mwply)
{
	return mwply->sjbufsize;
}

void MWSFD_SetFlowLimit(MwsfdHn mwply, s32 limit)
{
	MWSTM_SetFlowLimit(mwply->stm, limit);
	MWSFLSC_SetFlowLimit(mwply, limit);
}

s32 MWSFD_GetFlowLimit(MwsfdHn mwply)
{
	return MWSTM_GetFlowLimit(mwply->stm);
}

void MWSFD_SetRdSct(MwsfdHn mwply, s32 nsct)
{
	MWSTM_SetRdSct(mwply->stm, nsct);
}

void MWSFD_SetTrSct(MwsfdHn mwply, s32 nsct)
{
	MWSTM_SetTrSct(mwply->stm, nsct);
}

void MWSFD_AdjustGetFrmTiming(MwsfdHn mwply, s32 sw)
{
	fn_17_47A70(mwply->sfd, 0x2C, sw);
}

s32 MWSFD_IsEnableHndl(MwsfdHn mwply)
{
	if (mwply == NULL) {
		return 0;
	}
	return mwply->used;
}

void* MWSFD_GetLscHn(MwsfdHn mwply)
{
	return mwply->lsc;
}

void* MWSFD_GetAdxtHn(MwsfdHn mwply)
{
	return mwply->adxt;
}

void* MWSFD_GetSfxHn(MwsfdHn mwply)
{
	return mwply->sfx;
}

void mwPlySetLimitTime(MwsfdHn mwply, s32 sec)
{
	s32 msec;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122625: mwPlySetLimitTime: handle is invalid.");
		return;
	}
	msec = sec * 1000;
	MWSFD_SetCond(mwply, 0x36, msec);
}

s32 mwSfdGetStat(MwsfdHn mwply)
{
	s32 stat;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFLIB_SetErrCode(-0xC);
		MWSFSVM_Error("W2004 mwSfdGetStat: handle is invalid");
		return 0;
	}
	if (mwply->stat == 2) {
		stat = SFD_GetHnStat(mwply->sfd);
		if (stat == 4 || stat == 6) {
			return 2;
		}
		if (stat < 0) {
			return 4;
		}
		return 1;
	}
	return mwply->stat;
}

void mwPlySetAsync(MwsfdHn mwply, s32 sw)
{
	void* sfd = mwply->sfd;

	if (sw == 0) {
		fn_17_47A70(sfd, 0xF, 0);
	} else if (mwply->cprm.ftype == 1) {
		fn_17_47A70(sfd, 0xF, 2);
	} else {
		fn_17_47A70(sfd, 0xF, 1);
	}
}

void mwPlySetSyncMode(MwsfdHn mwply, s32 mode)
{
	void* sfd;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122626: mwPlySetSyncMode: handle is invalid.");
		return;
	}
	sfd = mwply->sfd;
	if (mode == 0) {
		fn_17_47A70(sfd, 0xF, 0);
	} else if (mode == 1) {
		fn_17_47A70(sfd, 0xF, 1);
	} else if (mode == 2) {
		if (mwply->cprm.ftype == 1) {
			fn_17_47A70(sfd, 0xF, 2);
		} else {
			fn_17_47A70(sfd, 0xF, 1);
		}
	}
}

s32 mwPlyGetSyncMode(MwsfdHn mwply)
{
	s32 mode;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E2010802: mwPlyGetSyncMode: handle is invalid.");
		return -1;
	}
	SFD_GetCond(mwply->sfd, 0xF, &mode);
	switch (mode) {
		case 0:
			return 0;
		case 1:
			return 1;
		case 2:
			return 2;
		default:
			MWSFSVM_Error("E2010803: mwPlyGetSyncMode: mode is invalid.");
			return -1;
	}
}

s32 mwPlyGetNumDecPool(MwsfdHn mwply)
{
	s32 npool;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122621: mwPlyGetNumDecPool: handle is invalid.");
		return 0;
	}
	if (SFD_GetNumFrm(mwply->sfd, &npool) != 0) {
		MWSFSVM_Error("E1121601 mwPlyGetNumDecPool");
	}
	return npool;
}

s32 mwPlyGetNumTotalDec(MwsfdHn mwply)
{
	s32 info[0x10];

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122620: mwPlyGetNumTotalDec: handle is invalid.");
		return 0;
	}
	SFD_GetPlyInf(mwply->sfd, info);
	return info[0];
}

s32 mwPlyGetNumIbufRoom(MwsfdHn mwply)
{
	s32 info[8];

	SFD_GetWritePtr(mwply->sfd, info);
	return info[1] + info[3];
}

void mwSfdGetTime(MwsfdHn mwply, s32* ncount, s32* tscale)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122603 mwSfdGetTime; handle is invalid.");
		*ncount = 0;
		*tscale = 1;
		return;
	}
	if (fn_17_49574(mwply->sfd, ncount, tscale) != 0) {
		MWSFLIB_SetErrCode(-0x135);
		MWSFSVM_Error("E2006 mwSfdGetTime; can't get time");
		*ncount = 0;
		*tscale = 1;
	}
	if (*ncount < 0) {
		*ncount = 0;
		*tscale = 1;
	}
}

void mwPlySetFastHalfpel(MwsfdHn mwply, s32 sw)
{
	SFD_SetMpvCond(mwply->sfd, 3, sw);
}

void mwPlySetAdjustY16(MwsfdHn mwply, s32 sw)
{
	SFD_SetMpvCond(mwply->sfd, 5, sw);
}

void mwSfdSetOutVol(MwsfdHn mwply, s32 vol)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122605 mwSfdSetOutVol: handle is invalid.");
		return;
	}
	MWSFRNA_SetOutVol(mwply, vol);
}

s32 mwSfdGetOutVol(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122606 mwSfdGetOutVol: handle is invalid.");
		return 0;
	}
	return MWSFRNA_GetOutVol(mwply);
}

void mwSfdSetOutPan(MwsfdHn mwply, s32 ch, s32 pan)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122607 mwSfdSetOutPan: handle is invalid.");
		return;
	}
	MWSFRNA_SetOutPan(mwply, ch, pan);
}

s32 mwSfdGetOutPan(MwsfdHn mwply, s32 ch)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122608 mwSfdGetOutPan: handle is invalid.");
		return 0;
	}
	return MWSFRNA_GetOutPan(mwply, ch);
}

void mwPlySetIpicOnly(MwsfdHn mwply, s32 sw)
{
	void* sfd = mwply->sfd;

	if (sw == 1) {
		SFD_SetMpvCond(sfd, 4, 1);
	} else {
		SFD_SetMpvCond(sfd, 4, 0);
	}
}

void mwPlySetNeverSkip(MwsfdHn mwply, s32 sw)
{
	void* sfd = mwply->sfd;

	if (sw == 1) {
		fn_17_47A70(sfd, 0x27, 1);
	} else {
		fn_17_47A70(sfd, 0x27, 0);
	}
}

void mwPlyEntryDecExecCb(MwsfdHn mwply, s32 func)
{
	void* sfd = mwply->sfd;

	if (mwply != NULL) {
		fn_17_47A70(sfd, 0x24, func);
	}
}

void mwPlyEntryDecSkipCb(MwsfdHn mwply, s32 func)
{
	void* sfd = mwply->sfd;

	if (mwply != NULL) {
		fn_17_47A70(sfd, 0x25, func);
	}
}

s32 mwPlyGetNumSkipEmptyB(MwsfdHn mwply)
{
	s32 info[0x10];

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122623: mwPlyGetNumSkipEmptyB: handle is invalid.");
		return 0;
	}
	SFD_GetPlyInf(mwply->sfd, info);
	return info[4];
}

void mwPlySetEmptyBpicSkip(MwsfdHn mwply, s32 sw)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122627: mwPlySetEmptyBpicSkip: handle is invalid.");
		return;
	}
	fn_17_47A70(mwPlyGetSfdHn(mwply), 7, sw != 1);
}

void* mwPlyGetInputSj(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E1122624: mwPlyGetInputSj: handle is invalid.");
		return NULL;
	}
	return mwply->sji;
}

void mwPlyGetPlyInf(MwsfdHn mwply, s32* info)
{
	s32 plyinf[0x10];
	s32 plyinf2[0x10];
	s32 plyinf3[0x10];

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E202191: mwPlyGetPlyInf: handle is invalid.");
		return;
	}
	SFD_GetPlyInf(mwPlyGetSfdHn(mwply), plyinf);
	info[0] = mwPlyGetNumDropFrm(mwply);
	info[1] = mwPlyGetNumSkipDec(mwply);
	info[2] = mwPlyGetNumSkipDisp(mwply);
	info[3] = mwPlyGetNumSkipEmptyB(mwply);
	info[4] = plyinf[7];
}

void mwPlySetReloadTime(MwsfdHn mwply, f32 time)
{
	s32 bytes = mwply->cprm.max_bps / 8 / 2048 * 2048;
	s32 limit = (s32)((f32)bytes * time);

	if (limit > MWSFD_GetInputSjBufSize(mwply)) {
		limit = MWSFD_GetInputSjBufSize(mwply);
	}
	MWSFD_SetFlowLimit(mwply, limit);
}

s32 mwPlyGetFsizeByte(MwsfdHn mwply)
{
	s32 fsize;

	if (mwply->stm == NULL) {
		return 0;
	}
	MWSTM_GetFsizeByte(mwply->stm, &fsize);
	return fsize;
}

s32 mwPlyGetStatRead(MwsfdHn mwply)
{
	void* stm;
	void** lsc;

	if (mwply == NULL) {
		return 0;
	}
	stm = mwply->stm;
	lsc = (void**)mwply->lsc;
	if (stm == NULL) {
		/* +0x28 of the LSC handle is a stream handle (HYPOTHESIS: its current stream) */
		if (lsc != NULL && lsc[10] != NULL) {
			return MWSTM_GetReadFlg(lsc[10]);
		}
		return 0;
	}
	return MWSTM_GetReadFlg(stm);
}

void mwPlySetSpeed(MwsfdHn mwply, s32 speed)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E302251: mwPlySetSpeed: handle is invalid.");
		return;
	}
	SFD_SetSpeed(mwPlyGetSfdHn(mwply), speed);
}

void mwPlySetFloatSpeed(MwsfdHn mwply, f32 speed)
{
	void* sfd;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		MWSFSVM_Error("E211051: mwPlySetFloatSpeed: handle is invalid.");
		return;
	}
	sfd = mwPlyGetSfdHn(mwply);
	SFD_SetSpeed(sfd, MWPLY_FLOOR(0.5 + 1000.0f * speed));
}

void mwPlyAttachM2v(MwsfdHn mwply)
{
	void* sfd = mwPlyGetSfdHn(mwply);

	if (sfd == NULL) {
		MWSFSVM_Error("E2093001 mwPlyAttachM2v: worksize is invalid.");
	}
	fn_17_40DB8(sfd, 0, 0);
}

void mwPlyDetachM2v(MwsfdHn mwply)
{
	void* sfd = mwPlyGetSfdHn(mwply);

	if (sfd != NULL) {
		fn_17_40DB4(sfd);
	}
}

/* Two empty functions end the unit (lowest GameCube addresses). The PS2 build
 * has MWSFD_SetElementOutSjd and a non-empty body here; their GameCube names
 * and signatures are UNKNOWN. */
void fn_17_59808(void) { }

void fn_17_59804(void) { }
