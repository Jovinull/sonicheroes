/*
 * CRI Sofdec manual video-output transfer module (SFVOM) for movieD.
 *
 * SFD_tr_vo_manu is the transfer interface the SFD transfer table points at
 * for video output; video frames are read straight from the video frame
 * buffer, so the write side reports an error and most entries do nothing.
 * The SFVOM_*, sfvom_* and SFD_tr_vo_manu names and the callee names are
 * CORROBORATED by the PS2 build symbols and relocations. The handle layout is
 * a partial view: only the two fields used here are named.
 */
#include "types.h"

/* Transfer number of the video output module (SFTRN_*TermFlg/PrepFlg). */
#define SFVOM_TRNO 6

/* SFSET_GetCond conditions. */
#define SFVOM_COND_VO    5  /* video output enabled (HYPOTHESIS) */
#define SFVOM_COND_VTERM 15 /* end at the video end time (HYPOTHESIS) */

/* SFLIB_SetErr code for an unsupported write request. */
#define SFVOM_ERR_NOWRITE 0xFF000701

/* Sofdec handle (partial). */
typedef struct SfdObj {
	u8 unk0[0x48];
	s32 stat; /* 0x0048 (3 and 4: playing states, HYPOTHESIS) */
	u8 unk4C[0x1C48 - 0x4C];
	s32 vfbufno; /* 0x1C48 (video frame buffer number) */
} SfdObj;

/* Transfer module interface. */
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

s32 SFSET_GetCond(SfdObj* sfd, s32 cond);
s32 SFTIM_IsVideoTerm(SfdObj* sfd);
s32 SFTIM_IsGetFrmTime(SfdObj* sfd, void* frm);
s32 SFTRN_GetTermFlg(SfdObj* sfd, s32 trno);
void SFTRN_SetTermFlg(SfdObj* sfd, s32 trno, s32 flg);
s32 SFTRN_GetPrepFlg(SfdObj* sfd, s32 trno);
void SFTRN_SetPrepFlg(SfdObj* sfd, s32 trno, s32 flg);
s32 SFBUF_GetTermFlg(SfdObj* sfd, s32 bufno);
s32 SFBUF_GetPrepFlg(SfdObj* sfd, s32 bufno);
s32 SFBUF_VfrmGetRead(SfdObj* sfd, s32 bufno, void** frm);
void SFBUF_VfrmAddRead(SfdObj* sfd, s32 bufno, void* frm);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);

s32 SFVOM_Init(void);
s32 SFVOM_Finish(void);
s32 SFVOM_ExecServer(SfdObj* sfd);
void sfvom_ChkTermFlg(SfdObj* sfd);
s32 sfvom_IsTerm(SfdObj* sfd);
void sfvom_ChkPrepFlg(SfdObj* sfd);
s32 sfvom_IsPrepEnd(SfdObj* sfd);
s32 sfvom_OutputServer(SfdObj* sfd);
s32 SFVOM_Create(SfdObj* sfd);
s32 SFVOM_Destroy(SfdObj* sfd);
s32 SFVOM_Standby(SfdObj* sfd);
s32 SFVOM_Start(SfdObj* sfd);
s32 SFVOM_Stop(SfdObj* sfd);
s32 SFVOM_Pause(SfdObj* sfd, s32 sw);
s32 SFVOM_GetWrite(SfdObj* sfd, s32 arg1, s32 arg2);
s32 SFVOM_AddWrite(SfdObj* sfd, s32 arg1, s32 arg2);
s32 SFVOM_GetRead(SfdObj* sfd, void** frm);
void SFVOM_AddRead(SfdObj* sfd, void* frm);
s32 SFVOM_Seek(SfdObj* sfd);

const SfdTrIf SFD_tr_vo_manu = {
	SFVOM_Init,
	SFVOM_Finish,
	SFVOM_ExecServer,
	SFVOM_Create,
	SFVOM_Destroy,
	SFVOM_Standby,
	SFVOM_Start,
	SFVOM_Stop,
	SFVOM_Pause,
	SFVOM_GetWrite,
	SFVOM_AddWrite,
	SFVOM_GetRead,
	(s32 (*)(SfdObj*, void*))SFVOM_AddRead,
	SFVOM_Seek,
};

s32 SFVOM_Init(void)
{
	return 0;
}

s32 SFVOM_Finish(void)
{
	return 0;
}

s32 SFVOM_ExecServer(SfdObj* sfd)
{
	if (SFSET_GetCond(sfd, SFVOM_COND_VO) == 0) {
		return 0;
	}
	sfvom_ChkTermFlg(sfd);
	sfvom_ChkPrepFlg(sfd);
	sfvom_OutputServer(sfd);
	return 0;
}

void sfvom_ChkTermFlg(SfdObj* sfd)
{
	if (SFTRN_GetTermFlg(sfd, SFVOM_TRNO) == 1) {
		return;
	}
	if (SFBUF_GetTermFlg(sfd, sfd->vfbufno) != 1) {
		return;
	}
	if (sfvom_IsTerm(sfd) != 0) {
		SFTRN_SetTermFlg(sfd, SFVOM_TRNO, 1);
	}
}

s32 sfvom_IsTerm(SfdObj* sfd)
{
	if (SFSET_GetCond(sfd, SFVOM_COND_VTERM) == 0) {
		return 1;
	}
	if (SFTIM_IsVideoTerm(sfd) == 0) {
		return 0;
	}
	return 1;
}

void sfvom_ChkPrepFlg(SfdObj* sfd)
{
	if (SFTRN_GetPrepFlg(sfd, SFVOM_TRNO) == 1) {
		return;
	}
	if (SFBUF_GetPrepFlg(sfd, sfd->vfbufno) != 1) {
		return;
	}
	if (sfvom_IsPrepEnd(sfd) != 0) {
		SFTRN_SetPrepFlg(sfd, SFVOM_TRNO, 1);
	}
}

s32 sfvom_IsPrepEnd(SfdObj* sfd)
{
	return 1;
}

s32 sfvom_OutputServer(SfdObj* sfd)
{
	return 0;
}

s32 SFVOM_Create(SfdObj* sfd)
{
	return 0;
}

s32 SFVOM_Destroy(SfdObj* sfd)
{
	return 0;
}

s32 SFVOM_Standby(SfdObj* sfd)
{
	return 0;
}

s32 SFVOM_Start(SfdObj* sfd)
{
	return 0;
}

s32 SFVOM_Stop(SfdObj* sfd)
{
	return 0;
}

s32 SFVOM_Pause(SfdObj* sfd, s32 sw)
{
	return 0;
}

s32 SFVOM_GetWrite(SfdObj* sfd, s32 arg1, s32 arg2)
{
	return SFLIB_SetErr(sfd, SFVOM_ERR_NOWRITE);
}

s32 SFVOM_AddWrite(SfdObj* sfd, s32 arg1, s32 arg2)
{
	return SFLIB_SetErr(sfd, SFVOM_ERR_NOWRITE);
}

s32 SFVOM_GetRead(SfdObj* sfd, void** frm)
{
	s32 ret;

	/* stat outside 3..4 */
	if ((u32)(sfd->stat - 3) > 1) {
		*frm = NULL;
		return 0;
	}
	ret = SFBUF_VfrmGetRead(sfd, sfd->vfbufno, frm);
	if (ret != 0) {
		return ret;
	}
	if (SFTIM_IsGetFrmTime(sfd, *frm) == 0) {
		*frm = NULL;
		return 0;
	}
	return 0;
}

void SFVOM_AddRead(SfdObj* sfd, void* frm)
{
	SFBUF_VfrmAddRead(sfd, sfd->vfbufno, frm);
}

s32 SFVOM_Seek(SfdObj* sfd)
{
	return 0;
}
