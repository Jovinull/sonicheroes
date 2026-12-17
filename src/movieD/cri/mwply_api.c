#include "types.h"

/*
 * CRI Sofdec player API unit: .text 0x5980C--0x5ACFC (55 functions) and its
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
 * The handle layout below covers only the fields these bodies touch; their
 * names follow the getters that return them. The callees outside this unit
 * keep their address names.
 */

typedef struct MwsfdObj {
	s32 unk0;  /* 0x00 */
	s32 used;  /* 0x04 */
	s32 stat;  /* 0x08 */
	s32 sync;  /* 0x0C (compared with 1 by the sync-mode setters) */
	s32 unk10; /* 0x10 (HYPOTHESIS: bit rate; mwPlySetReloadTime turns it into bytes) */
	u8 pad14[0x2C];
	void* sfd;  /* 0x40 */
	void* stm;  /* 0x44 */
	void* adxt; /* 0x48 */
	void* lsc;  /* 0x4C */
	u8 pad50[0x58];
	void* sfx; /* 0xA8 */
	u8 padAC[0x80];
	void* sji;     /* 0x12C */
	s32 unk130;    /* 0x130 */
	s32 sjbufsize; /* 0x134 */
} MwsfdObj;

typedef MwsfdObj* MwsfdHn;

/* Rounds toward minus infinity; the conversion is written out in both arms,
 * as the retail code repeats it in each branch. */
#define MWPLY_FLOOR(x) (((f64)(s32)(x) > (x)) ? (s32)(x) - 1 : (s32)(x))

extern void fn_17_52108(const char* fmt, ...);
extern void fn_17_580F8(s32 code);

extern s32 fn_17_40C9C(void* sfd, s32* npool);
extern void fn_17_40D08(void* sfd, s32 id, s32 value);
extern void fn_17_40DB4(void* sfd);
extern void fn_17_40DB8(void* sfd, s32 arg1, s32 arg2);
extern s32 fn_17_415E0(void* sfd, s32 ch);
extern s32 fn_17_41648(void* sfd, s32 ch);
extern void fn_17_416B0(void* sfd, s32 speed);
extern void fn_17_41E64(void* sfd, s32* info);
extern void fn_17_47568(void* sfd, s32* info);
extern void fn_17_47640(void* sfd, s32* info);
extern void fn_17_47728(void* sfd, s32 id, s32* value);
extern void fn_17_47A70(void* sfd, s32 id, s32 value);
extern s32 fn_17_47C54(void* sfd);
extern s32 fn_17_49574(void* sfd, s32* ncount, s32* tscale);
extern s32 fn_17_5041C(MwsfdHn mwply);
extern void fn_17_51718(MwsfdHn mwply, s32 limit);
extern s32 fn_17_5157C(MwsfdHn mwply, s32 ch);
extern void fn_17_515A0(MwsfdHn mwply, s32 ch, s32 pan);
extern s32 fn_17_515C4(MwsfdHn mwply);
extern void fn_17_515E8(MwsfdHn mwply, s32 vol);
extern s32 fn_17_526E0(void* stm);
extern void fn_17_52700(void* stm, s32* fsize);
extern s32 fn_17_52730(void* stm);
extern void fn_17_52750(void* stm, s32 limit);
extern void fn_17_5285C(void* stm, s32 nsct);
extern void fn_17_52874(void* stm, s32 nsct);

s32 MWSFD_IsEnableHndl(MwsfdHn mwply);
void* mwPlyGetSfdHn(MwsfdHn mwply);

void mwPlySetAudioSw(MwsfdHn mwply, s32 sw)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122617 mwPlySetAudioSw: handle is invalid.");
		return;
	}
	fn_17_47A70(mwply->sfd, 6, sw);
}

void* mwPlyGetSfdHn(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122640: mwPlyGetSfdHn: handle is invalid.");
		return NULL;
	}
	return mwply->sfd;
}

void* mwPlyGetAdxtHn(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122639: mwPlyGetAdxtHn: handle is invalid.");
		return NULL;
	}
	return mwply->adxt;
}

s32 mwPlyGetNumSkipDec(MwsfdHn mwply);

s32 mwPlyGetNumDropFrm(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E202232: mwPlyGetNumDropFrm: handle is invalid.");
		return 0;
	}
	return mwPlyGetNumSkipDec(mwply) + fn_17_5041C(mwply);
}

s32 mwPlyGetNumSkipDec(MwsfdHn mwply)
{
	s32 info[0x10];

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122619: mwPlyGetNumSkipDec: handle is invalid.");
		return 0;
	}
	fn_17_47568(mwPlyGetSfdHn(mwply), info);
	return info[1] - info[4];
}

void mwPlySetBpicSkip(MwsfdHn mwply, s32 sw)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122628: mwPlySetBpicSkip: handle is invalid.");
		return;
	}
	fn_17_47A70(mwply->sfd, 4, sw != 1);
}

void mwPlySetAudioCh(MwsfdHn mwply, s32 ch)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122616 mwPlySetAudioCh: handle is invalid.");
		return;
	}
	if (fn_17_41648(mwply->sfd, ch) != 0) {
		fn_17_52108("E10911A mwPlySetAudioCh: Invalid ch no.");
	}
}

s32 mwPlyGetNumAudioCh(MwsfdHn mwply)
{
	s32 info[0x10];

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E2080801 mwPlyGetNumAudioCh: handle is invalid.");
		return -1;
	}
	fn_17_47640(mwply->sfd, info);
	return info[9];
}

void mwPlySetVideoCh(MwsfdHn mwply, s32 ch)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E2080601 mwPlySetVideoCh: handle is invalid.");
		return;
	}
	if (fn_17_415E0(mwply->sfd, ch) != 0) {
		fn_17_52108("E2080602 mwPlySetVideoCh: Invalid ch no.");
	}
}

s32 mwPlyGetNumVideoCh(MwsfdHn mwply)
{
	s32 info[0x10];

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E2080802 mwPlyGetNumVideoCh: handle is invalid.");
		return -1;
	}
	fn_17_47640(mwply->sfd, info);
	return info[10];
}

void MWSFD_GetPlyInf(MwsfdHn mwply, s32* info)
{
	fn_17_47568(mwply->sfd, info);
}

void MWSFD_GetMvInf(MwsfdHn mwply, s32* info)
{
	fn_17_47640(mwply->sfd, info);
}

void MWSFD_SetCond(MwsfdHn mwply, s32 id, s32 value)
{
	fn_17_47A70(mwply != NULL ? mwply->sfd : NULL, id, value);
}

void MWSFD_GetCond(MwsfdHn mwply, s32 id, s32* value)
{
	fn_17_47728(mwply != NULL ? mwply->sfd : NULL, id, value);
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
	fn_17_52750(mwply->stm, limit);
	fn_17_51718(mwply, limit);
}

s32 MWSFD_GetFlowLimit(MwsfdHn mwply)
{
	return fn_17_52730(mwply->stm);
}

void MWSFD_SetRdSct(MwsfdHn mwply, s32 nsct)
{
	fn_17_52874(mwply->stm, nsct);
}

void MWSFD_SetTrSct(MwsfdHn mwply, s32 nsct)
{
	fn_17_5285C(mwply->stm, nsct);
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
		fn_17_52108("E1122625: mwPlySetLimitTime: handle is invalid.");
		return;
	}
	msec = sec * 1000;
	MWSFD_SetCond(mwply, 0x36, msec);
}

s32 mwSfdGetStat(MwsfdHn mwply)
{
	s32 stat;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_580F8(-0xC);
		fn_17_52108("W2004 mwSfdGetStat: handle is invalid");
		return 0;
	}
	if (mwply->stat == 2) {
		stat = fn_17_47C54(mwply->sfd);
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
	} else if (mwply->sync == 1) {
		fn_17_47A70(sfd, 0xF, 2);
	} else {
		fn_17_47A70(sfd, 0xF, 1);
	}
}

void mwPlySetSyncMode(MwsfdHn mwply, s32 mode)
{
	void* sfd;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122626: mwPlySetSyncMode: handle is invalid.");
		return;
	}
	sfd = mwply->sfd;
	if (mode == 0) {
		fn_17_47A70(sfd, 0xF, 0);
	} else if (mode == 1) {
		fn_17_47A70(sfd, 0xF, 1);
	} else if (mode == 2) {
		if (mwply->sync == 1) {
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
		fn_17_52108("E2010802: mwPlyGetSyncMode: handle is invalid.");
		return -1;
	}
	fn_17_47728(mwply->sfd, 0xF, &mode);
	switch (mode) {
		case 0:
			return 0;
		case 1:
			return 1;
		case 2:
			return 2;
		default:
			fn_17_52108("E2010803: mwPlyGetSyncMode: mode is invalid.");
			return -1;
	}
}

s32 mwPlyGetNumDecPool(MwsfdHn mwply)
{
	s32 npool;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122621: mwPlyGetNumDecPool: handle is invalid.");
		return 0;
	}
	if (fn_17_40C9C(mwply->sfd, &npool) != 0) {
		fn_17_52108("E1121601 mwPlyGetNumDecPool");
	}
	return npool;
}

s32 mwPlyGetNumTotalDec(MwsfdHn mwply)
{
	s32 info[0x10];

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122620: mwPlyGetNumTotalDec: handle is invalid.");
		return 0;
	}
	fn_17_47568(mwply->sfd, info);
	return info[0];
}

s32 mwPlyGetNumIbufRoom(MwsfdHn mwply)
{
	s32 info[8];

	fn_17_41E64(mwply->sfd, info);
	return info[1] + info[3];
}

void mwSfdGetTime(MwsfdHn mwply, s32* ncount, s32* tscale)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122603 mwSfdGetTime; handle is invalid.");
		*ncount = 0;
		*tscale = 1;
		return;
	}
	if (fn_17_49574(mwply->sfd, ncount, tscale) != 0) {
		fn_17_580F8(-0x135);
		fn_17_52108("E2006 mwSfdGetTime; can't get time");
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
	fn_17_40D08(mwply->sfd, 3, sw);
}

void mwPlySetAdjustY16(MwsfdHn mwply, s32 sw)
{
	fn_17_40D08(mwply->sfd, 5, sw);
}

void mwSfdSetOutVol(MwsfdHn mwply, s32 vol)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122605 mwSfdSetOutVol: handle is invalid.");
		return;
	}
	fn_17_515E8(mwply, vol);
}

s32 mwSfdGetOutVol(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122606 mwSfdGetOutVol: handle is invalid.");
		return 0;
	}
	return fn_17_515C4(mwply);
}

void mwSfdSetOutPan(MwsfdHn mwply, s32 ch, s32 pan)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122607 mwSfdSetOutPan: handle is invalid.");
		return;
	}
	fn_17_515A0(mwply, ch, pan);
}

s32 mwSfdGetOutPan(MwsfdHn mwply, s32 ch)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122608 mwSfdGetOutPan: handle is invalid.");
		return 0;
	}
	return fn_17_5157C(mwply, ch);
}

void mwPlySetIpicOnly(MwsfdHn mwply, s32 sw)
{
	void* sfd = mwply->sfd;

	if (sw == 1) {
		fn_17_40D08(sfd, 4, 1);
	} else {
		fn_17_40D08(sfd, 4, 0);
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
		fn_17_52108("E1122623: mwPlyGetNumSkipEmptyB: handle is invalid.");
		return 0;
	}
	fn_17_47568(mwply->sfd, info);
	return info[4];
}

void mwPlySetEmptyBpicSkip(MwsfdHn mwply, s32 sw)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122627: mwPlySetEmptyBpicSkip: handle is invalid.");
		return;
	}
	fn_17_47A70(mwPlyGetSfdHn(mwply), 7, sw != 1);
}

void* mwPlyGetInputSj(MwsfdHn mwply)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E1122624: mwPlyGetInputSj: handle is invalid.");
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
		fn_17_52108("E202191: mwPlyGetPlyInf: handle is invalid.");
		return;
	}
	fn_17_47568(mwPlyGetSfdHn(mwply), plyinf);
	info[0] = mwPlyGetNumDropFrm(mwply);
	info[1] = mwPlyGetNumSkipDec(mwply);
	info[2] = fn_17_5041C(mwply);
	info[3] = mwPlyGetNumSkipEmptyB(mwply);
	info[4] = plyinf[7];
}

void mwPlySetReloadTime(MwsfdHn mwply, f32 time)
{
	s32 bytes = mwply->unk10 / 8 / 2048 * 2048;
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
	fn_17_52700(mwply->stm, &fsize);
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
			return fn_17_526E0(lsc[10]);
		}
		return 0;
	}
	return fn_17_526E0(stm);
}

void mwPlySetSpeed(MwsfdHn mwply, s32 speed)
{
	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E302251: mwPlySetSpeed: handle is invalid.");
		return;
	}
	fn_17_416B0(mwPlyGetSfdHn(mwply), speed);
}

void mwPlySetFloatSpeed(MwsfdHn mwply, f32 speed)
{
	void* sfd;

	if (MWSFD_IsEnableHndl(mwply) == 0) {
		fn_17_52108("E211051: mwPlySetFloatSpeed: handle is invalid.");
		return;
	}
	sfd = mwPlyGetSfdHn(mwply);
	fn_17_416B0(sfd, MWPLY_FLOOR(0.5 + 1000.0f * speed));
}

void mwPlyAttachM2v(MwsfdHn mwply)
{
	void* sfd = mwPlyGetSfdHn(mwply);

	if (sfd == NULL) {
		fn_17_52108("E2093001 mwPlyAttachM2v: worksize is invalid.");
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
