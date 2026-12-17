/*
 * CRI Sofdec audio output through the application (SFAOAP) for movieD.
 *
 * When audio output is enabled, the audio output transfer module of a handle
 * passes the decoded audio buffer to an application interface instead of an
 * ADX output. SFAOAP only forwards the playback controls and keeps the
 * prepared and terminated flags of the module in step with its input buffer.
 * The handle output pan and volume entry points (SFD_SetOutPan and the
 * others) are first in this unit: the retail object places them directly
 * above SFAOAP_SetSpeed, and functions are emitted in reverse source order.
 * The SFD_*, SFAOAP_* and sfaoap_* function names are CORROBORATED by the PS2
 * build symbols and relocations. The layouts are partial views; field names
 * are inferred from use.
 */
#include "types.h"

/* Transfer module numbers (see sftrn.c). */
#define SFAOAP_TRNO_AOUT 3
#define SFAOAP_TRNO_AOAP 7

/* Transfer interface numbers (see sftrn.c). */
#define SFAOAP_TRIF_STANDBY 5
#define SFAOAP_TRIF_START   6
#define SFAOAP_TRIF_STOP    7
#define SFAOAP_TRIF_PAUSE   8

/* Condition: audio output through the application (see sfset.c). */
#define SFAOAP_COND_AOAP 6

/* SFLIB_SetErr codes (invalid handle). */
#define SFAOAP_ERR_SETOUTPAN 0xFF0001A1
#define SFAOAP_ERR_GETOUTPAN 0xFF0001A2
#define SFAOAP_ERR_SETOUTVOL 0xFF0001A3
#define SFAOAP_ERR_GETOUTVOL 0xFF0001A4

/* SFLIB_SetErr code: the buffer interface is not supported. */
#define SFAOAP_ERR_NOTSUP 0xFF000A01

typedef struct SfdObj SfdObj;

/* Application audio output interface (partial). */
typedef struct SfaoapIf {
	u8 unk0[0x4];
	void (*setoutpan)(SfdObj* sfd, s32 ch, s32 pan); /* 0x04 */
	s32 (*getoutpan)(SfdObj* sfd, s32 ch);           /* 0x08 */
	void (*setoutvol)(SfdObj* sfd, s32 vol);         /* 0x0C */
	s32 (*getoutvol)(SfdObj* sfd);                   /* 0x10 */
	void (*setspeed)(SfdObj* sfd, s32 speed);        /* 0x14 */
} SfaoapIf;

/* Transfer module state (partial, see sfply.c), 0x44 bytes. */
typedef struct SfaoapTrn {
	u8 unk0[0x8];
	SfaoapIf* aoif; /* 0x08 */
	u8 unkC[0x4];
	s32 ibuf; /* 0x10 (input buffer) */
	u8 unk14[0x30];
} SfaoapTrn;

/* Sofdec handle (partial). */
struct SfdObj {
	u8 unk0[0x1AA0];
	SfaoapTrn trn[9]; /* 0x1AA0 */
	u8 unk1D04[0x28B8 - 0x1D04];
	SfaoapIf aoif; /* 0x28B8 */
};

/* Transfer module interface (see sfvom.c). */
typedef struct SfdTrIf {
	s32 (*init)(void);
	s32 (*finish)(void);
	s32 (*execserver)(SfdObj* sfd);
	s32 (*create)(SfdObj* sfd);
	s32 (*destroy)(SfdObj* sfd);
	s32 (*standby)(SfdObj* sfd);
	s32 (*start)(SfdObj* sfd);
	s32 (*stop)(SfdObj* sfd);
	s32 (*pause)(SfdObj* sfd, s32 sw);
	s32 (*getwrite)(SfdObj* sfd, s32 arg1, s32 arg2);
	s32 (*addwrite)(SfdObj* sfd, s32 arg1, s32 arg2);
	s32 (*getread)(SfdObj* sfd, void** frm);
	s32 (*addread)(SfdObj* sfd, void* frm);
	s32 (*seek)(SfdObj* sfd);
} SfdTrIf;

s32 SFBUF_GetPrepFlg(SfdObj* sfd, s32 bufno);
s32 SFLIB_CheckHn(SfdObj* sfd);
s32 SFBUF_GetTermFlg(SfdObj* sfd, s32 bufno);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);
s32 SFSET_GetCond(SfdObj* sfd, s32 cond);
s32 SFTRN_CallTrtTrif(SfdObj* sfd, s32 trno, s32 no, s32 arg1, s32 arg2);
s32 SFTRN_GetPrepFlg(SfdObj* sfd, s32 trno);
s32 SFTRN_GetTermFlg(SfdObj* sfd, s32 trno);
void SFTRN_SetPrepFlg(SfdObj* sfd, s32 trno, s32 flg);
void SFTRN_SetTermFlg(SfdObj* sfd, s32 trno, s32 flg);

void SFD_SetOutPan(SfdObj* sfd, s32 ch, s32 pan);
s32 SFD_GetOutPan(SfdObj* sfd, s32 ch);
void SFD_SetOutVol(SfdObj* sfd, s32 vol);
s32 SFD_GetOutVol(SfdObj* sfd);
void SFAOAP_SetSpeed(SfdObj* sfd, s32 speed);
s32 SFAOAP_Init(void);
s32 SFAOAP_Finish(void);
s32 SFAOAP_ExecServer(SfdObj* sfd);
s32 sfaoap_OutputServer(SfdObj* sfd);
void sfaoap_ChkPrepFlg(SfdObj* sfd);
void sfaoap_ChkTermFlg(SfdObj* sfd);
s32 SFAOAP_Create(SfdObj* sfd);
void sfaoap_InitInf(SfdObj* sfd);
s32 SFAOAP_Destroy(SfdObj* sfd);
s32 SFAOAP_Standby(SfdObj* sfd);
s32 SFAOAP_Start(SfdObj* sfd);
s32 SFAOAP_Stop(SfdObj* sfd);
s32 SFAOAP_Pause(SfdObj* sfd, s32 sw);
s32 SFAOAP_GetWrite(SfdObj* sfd, s32 arg1, s32 arg2);
s32 SFAOAP_AddWrite(SfdObj* sfd, s32 arg1, s32 arg2);
s32 SFAOAP_GetRead(SfdObj* sfd, void** frm);
s32 SFAOAP_AddRead(SfdObj* sfd, void* frm);
s32 SFAOAP_Seek(SfdObj* sfd);

/* Transfer module interface of the application audio output. */
const SfdTrIf SFD_tr_ao_auto_p = {
	SFAOAP_Init,
	SFAOAP_Finish,
	SFAOAP_ExecServer,
	SFAOAP_Create,
	SFAOAP_Destroy,
	SFAOAP_Standby,
	SFAOAP_Start,
	SFAOAP_Stop,
	SFAOAP_Pause,
	SFAOAP_GetWrite,
	SFAOAP_AddWrite,
	SFAOAP_GetRead,
	SFAOAP_AddRead,
	SFAOAP_Seek,
};

void SFD_SetOutPan(SfdObj* sfd, s32 ch, s32 pan)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		SFLIB_SetErr(NULL, SFAOAP_ERR_SETOUTPAN);
		return;
	}
	if (SFSET_GetCond(sfd, SFAOAP_COND_AOAP) != 0) {
		sfd->trn[SFAOAP_TRNO_AOAP].aoif->setoutpan(sfd, ch, pan);
	}
}

s32 SFD_GetOutPan(SfdObj* sfd, s32 ch)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		SFLIB_SetErr(NULL, SFAOAP_ERR_GETOUTPAN);
		return 0;
	}
	if (SFSET_GetCond(sfd, SFAOAP_COND_AOAP) == 0) {
		return 0;
	}
	return sfd->trn[SFAOAP_TRNO_AOAP].aoif->getoutpan(sfd, ch);
}

void SFD_SetOutVol(SfdObj* sfd, s32 vol)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		SFLIB_SetErr(NULL, SFAOAP_ERR_SETOUTVOL);
		return;
	}
	if (SFSET_GetCond(sfd, SFAOAP_COND_AOAP) != 0) {
		sfd->trn[SFAOAP_TRNO_AOAP].aoif->setoutvol(sfd, vol);
	}
}

s32 SFD_GetOutVol(SfdObj* sfd)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		SFLIB_SetErr(NULL, SFAOAP_ERR_GETOUTVOL);
		return 0;
	}
	if (SFSET_GetCond(sfd, SFAOAP_COND_AOAP) == 0) {
		return 0;
	}
	return sfd->trn[SFAOAP_TRNO_AOAP].aoif->getoutvol(sfd);
}

void SFAOAP_SetSpeed(SfdObj* sfd, s32 speed)
{
	void (*setspeed)(SfdObj* sfd, s32 speed);

	if (SFSET_GetCond(sfd, SFAOAP_COND_AOAP) != 0) {
		setspeed = sfd->trn[SFAOAP_TRNO_AOAP].aoif->setspeed;
		if (setspeed != NULL) {
			setspeed(sfd, speed);
		}
	}
}

s32 SFAOAP_Init(void)
{
	return 0;
}

s32 SFAOAP_Finish(void)
{
	return 0;
}

s32 SFAOAP_ExecServer(SfdObj* sfd)
{
	if (SFSET_GetCond(sfd, SFAOAP_COND_AOAP) == 0) {
		return 0;
	}
	return sfaoap_OutputServer(sfd);
}

s32 sfaoap_OutputServer(SfdObj* sfd)
{
	sfaoap_ChkPrepFlg(sfd);
	sfaoap_ChkTermFlg(sfd);
	return 0;
}

void sfaoap_ChkPrepFlg(SfdObj* sfd)
{
	if (SFTRN_GetPrepFlg(sfd, SFAOAP_TRNO_AOAP) != 1
	    && SFBUF_GetPrepFlg(sfd, sfd->trn[SFAOAP_TRNO_AOAP].ibuf) == 1) {
		SFTRN_SetPrepFlg(sfd, SFAOAP_TRNO_AOAP, 1);
	}
}

void sfaoap_ChkTermFlg(SfdObj* sfd)
{
	if (SFTRN_GetTermFlg(sfd, SFAOAP_TRNO_AOAP) != 1
	    && SFBUF_GetTermFlg(sfd, sfd->trn[SFAOAP_TRNO_AOAP].ibuf) == 1) {
		SFTRN_SetTermFlg(sfd, SFAOAP_TRNO_AOAP, 1);
	}
}

s32 SFAOAP_Create(SfdObj* sfd)
{
	if (SFSET_GetCond(sfd, SFAOAP_COND_AOAP) == 0) {
		return 0;
	}
	sfd->trn[SFAOAP_TRNO_AOAP].aoif = &sfd->aoif;
	sfaoap_InitInf(sfd);
	return 0;
}

void sfaoap_InitInf(SfdObj* sfd) { }

s32 SFAOAP_Destroy(SfdObj* sfd)
{
	return 0;
}

s32 SFAOAP_Standby(SfdObj* sfd)
{
	s32 ret;
	s32 err;

	if (SFSET_GetCond(sfd, SFAOAP_COND_AOAP) == 0) {
		return 0;
	}
	err = SFTRN_CallTrtTrif(sfd, SFAOAP_TRNO_AOUT, SFAOAP_TRIF_STANDBY, 0, 0);
	ret = 0;
	if (err != 0) {
		ret = err;
	}
	return ret;
}

s32 SFAOAP_Start(SfdObj* sfd)
{
	s32 ret;
	s32 err;

	if (SFSET_GetCond(sfd, SFAOAP_COND_AOAP) == 0) {
		return 0;
	}
	err = SFTRN_CallTrtTrif(sfd, SFAOAP_TRNO_AOUT, SFAOAP_TRIF_START, 0, 0);
	ret = 0;
	if (err != 0) {
		ret = err;
	}
	return ret;
}

s32 SFAOAP_Stop(SfdObj* sfd)
{
	s32 ret;
	s32 err;

	if (SFSET_GetCond(sfd, SFAOAP_COND_AOAP) == 0) {
		return 0;
	}
	err = SFTRN_CallTrtTrif(sfd, SFAOAP_TRNO_AOUT, SFAOAP_TRIF_STOP, 0, 0);
	ret = 0;
	if (err != 0) {
		ret = err;
	}
	return ret;
}

s32 SFAOAP_Pause(SfdObj* sfd, s32 sw)
{
	s32 ret;
	s32 err;

	if (SFSET_GetCond(sfd, SFAOAP_COND_AOAP) == 0) {
		return 0;
	}
	err = SFTRN_CallTrtTrif(sfd, SFAOAP_TRNO_AOUT, SFAOAP_TRIF_PAUSE, sw, 0);
	ret = 0;
	if (err != 0) {
		ret = err;
	}
	return ret;
}

s32 SFAOAP_GetWrite(SfdObj* sfd, s32 arg1, s32 arg2)
{
	return SFLIB_SetErr(sfd, SFAOAP_ERR_NOTSUP);
}

s32 SFAOAP_AddWrite(SfdObj* sfd, s32 arg1, s32 arg2)
{
	return SFLIB_SetErr(sfd, SFAOAP_ERR_NOTSUP);
}

s32 SFAOAP_GetRead(SfdObj* sfd, void** frm)
{
	return SFLIB_SetErr(sfd, SFAOAP_ERR_NOTSUP);
}

s32 SFAOAP_AddRead(SfdObj* sfd, void* frm)
{
	return SFLIB_SetErr(sfd, SFAOAP_ERR_NOTSUP);
}

s32 SFAOAP_Seek(SfdObj* sfd)
{
	return 0;
}
