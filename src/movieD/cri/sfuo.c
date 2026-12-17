/*
 * CRI Sofdec user-data output transfer module (SFUO) for movieD.
 *
 * SFD_tr_uo is the transfer interface the SFD transfer table points at for
 * user data. SFD_SetSystemUsrSj and SFD_SetUsrSj set one user-data channel;
 * SFUO_Create registers three channels with the buffer module; reading and
 * writing through the interface is an error. The SFD_SetSystemUsrSj,
 * SFD_SetUsrSj, SFUO_*, sfuo_* and SFD_tr_uo names and the callee names are
 * CORROBORATED by the PS2 build symbols and relocations. The handle layout is
 * a partial view: only the fields used here are named.
 *
 * Status: 23 of 24 functions match. In SFUO_Create, the copy of
 * sfuo_InitInf inlined there swaps the saved registers that hold the
 * channel pointer and the buffer number (UNKNOWN source form).
 */
#include "types.h"

/* Transfer number of the user-data output module (SFTRN_*TermFlg/PrepFlg). */
#define SFUO_TRNO 8

/* Number of user-data output channels. */
#define SFUO_MAX_CH 3

/* SFLIB_SetErr code for an unsupported read or write request. */
#define SFUO_ERR_NOTSUPPORTED 0xFF000601
/* SFLIB_SetErr codes of SFD_SetSystemUsrSj and SFD_SetUsrSj. */
#define SFUO_ERR_SETSYSUSRSJ_HN 0xFF000192 /* invalid handle */
#define SFUO_ERR_SETUSRSJ_HN    0xFF000191 /* invalid handle */
#define SFUO_ERR_NOBUF          0xFF000602 /* no user-data buffer */

/* Buffer number meaning "no user-data buffer". */
#define SFUO_NO_BUF 8

/* User-data output channel (four words; field meaning UNKNOWN). */
typedef struct SfuoCh {
	s32 prm[4];
} SfuoCh;

typedef struct SfuoInf {
	s32 unk0;                 /* 0x00 */
	SfuoCh uoch[SFUO_MAX_CH]; /* 0x04 */
} SfuoInf;

/* Sofdec handle (partial). */
typedef struct SfdObj {
	u8 unk0[0x1CC8];
	SfuoInf* uoinf; /* 0x1CC8 */
	u8 unk1CCC[0x1CD0 - 0x1CCC];
	s32 uobufno; /* 0x1CD0 (user-data buffer number) */
	u8 unk1CD4[0x28D4 - 0x1CD4];
	SfuoInf uoinfbody; /* 0x28D4 */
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
	s32 (*getread)(SfdObj* sfd, s32 arg1, s32 arg2);
	s32 (*addread)(SfdObj* sfd, s32 arg1, s32 arg2);
	s32 (*seek)(SfdObj* sfd);
} SfdTrIf;

s32 SFTRN_GetTermFlg(SfdObj* sfd, s32 trno);
void SFTRN_SetTermFlg(SfdObj* sfd, s32 trno, s32 flg);
s32 SFTRN_GetPrepFlg(SfdObj* sfd, s32 trno);
void SFTRN_SetPrepFlg(SfdObj* sfd, s32 trno, s32 flg);
s32 SFBUF_GetTermFlg(SfdObj* sfd, s32 bufno);
s32 SFBUF_GetPrepFlg(SfdObj* sfd, s32 bufno);
void SFBUF_SetUoch(SfdObj* sfd, s32 bufno, s32 ch, SfuoCh* uoch);
s32 SFLIB_CheckHn(SfdObj* sfd);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);

s32 SFD_SetSystemUsrSj(SfdObj* sfd, s32 ch, s32 prm0, s32 prm2, s32 prm3);
s32 SFD_SetUsrSj(SfdObj* sfd, s32 ch, s32 prm0, s32 prm1);
s32 SFUO_Init(void);
s32 SFUO_Finish(void);
s32 SFUO_ExecServer(SfdObj* sfd);
void sfuo_ChkTermFlg(SfdObj* sfd);
s32 sfuo_IsTerm(SfdObj* sfd);
void sfuo_ChkPrepFlg(SfdObj* sfd);
s32 sfuo_IsPrepEnd(SfdObj* sfd);
s32 sfuo_OutputServer(SfdObj* sfd);
s32 SFUO_Create(SfdObj* sfd);
void sfuo_InitInf(SfdObj* sfd, SfuoInf* inf, s32 bufno);
void sfuo_InitUoch(SfuoCh* uoch);
void sfuo_SetUoch(SfuoCh* uoch, s32 prm0, s32 prm1, s32 prm2, s32 prm3);
s32 SFUO_Destroy(SfdObj* sfd);
s32 SFUO_Standby(SfdObj* sfd);
s32 SFUO_Start(SfdObj* sfd);
s32 SFUO_Stop(SfdObj* sfd);
s32 SFUO_Pause(SfdObj* sfd, s32 sw);
s32 SFUO_GetWrite(SfdObj* sfd, s32 arg1, s32 arg2);
s32 SFUO_AddWrite(SfdObj* sfd, s32 arg1, s32 arg2);
s32 SFUO_GetRead(SfdObj* sfd, s32 arg1, s32 arg2);
s32 SFUO_AddRead(SfdObj* sfd, s32 arg1, s32 arg2);
s32 SFUO_Seek(SfdObj* sfd);

const SfdTrIf SFD_tr_uo = {
	SFUO_Init,
	SFUO_Finish,
	SFUO_ExecServer,
	SFUO_Create,
	SFUO_Destroy,
	SFUO_Standby,
	SFUO_Start,
	SFUO_Stop,
	SFUO_Pause,
	SFUO_GetWrite,
	SFUO_AddWrite,
	SFUO_GetRead,
	SFUO_AddRead,
	SFUO_Seek,
};

s32 SFD_SetSystemUsrSj(SfdObj* sfd, s32 ch, s32 prm0, s32 prm2, s32 prm3)
{
	SfuoInf* inf;
	s32 bufno;

	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFUO_ERR_SETSYSUSRSJ_HN);
	}
	bufno = sfd->uobufno;
	inf   = sfd->uoinf;
	if (bufno == SFUO_NO_BUF) {
		return SFLIB_SetErr(sfd, SFUO_ERR_NOBUF);
	}
	sfuo_SetUoch(&inf->uoch[ch], prm0, 0, prm2, prm3);
	SFBUF_SetUoch(sfd, bufno, ch, &inf->uoch[ch]);
	return 0;
}

s32 SFD_SetUsrSj(SfdObj* sfd, s32 ch, s32 prm0, s32 prm1)
{
	SfuoInf* inf;
	s32 bufno;

	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFUO_ERR_SETUSRSJ_HN);
	}
	bufno = sfd->uobufno;
	inf   = sfd->uoinf;
	if (bufno == SFUO_NO_BUF) {
		return SFLIB_SetErr(sfd, SFUO_ERR_NOBUF);
	}
	sfuo_SetUoch(&inf->uoch[ch], prm0, prm1, 0, 0);
	SFBUF_SetUoch(sfd, bufno, ch, &inf->uoch[ch]);
	return 0;
}

s32 SFUO_Init(void)
{
	return 0;
}

s32 SFUO_Finish(void)
{
	return 0;
}

s32 SFUO_ExecServer(SfdObj* sfd)
{
	sfuo_ChkTermFlg(sfd);
	sfuo_ChkPrepFlg(sfd);
	sfuo_OutputServer(sfd);
	return 0;
}

void sfuo_ChkTermFlg(SfdObj* sfd)
{
	if (SFTRN_GetTermFlg(sfd, SFUO_TRNO) == 1) {
		return;
	}
	if (SFBUF_GetTermFlg(sfd, sfd->uobufno) != 1) {
		return;
	}
	if (sfuo_IsTerm(sfd) != 0) {
		SFTRN_SetTermFlg(sfd, SFUO_TRNO, 1);
	}
}

s32 sfuo_IsTerm(SfdObj* sfd)
{
	return 1;
}

void sfuo_ChkPrepFlg(SfdObj* sfd)
{
	if (SFTRN_GetPrepFlg(sfd, SFUO_TRNO) == 1) {
		return;
	}
	if (SFBUF_GetPrepFlg(sfd, sfd->uobufno) != 1) {
		return;
	}
	if (sfuo_IsPrepEnd(sfd) != 0) {
		SFTRN_SetPrepFlg(sfd, SFUO_TRNO, 1);
	}
}

s32 sfuo_IsPrepEnd(SfdObj* sfd)
{
	return 1;
}

s32 sfuo_OutputServer(SfdObj* sfd)
{
	return 0;
}

s32 SFUO_Create(SfdObj* sfd)
{
	sfd->uoinf = &sfd->uoinfbody;
	sfuo_InitInf(sfd, sfd->uoinf, sfd->uobufno);
	return 0;
}

void sfuo_InitInf(SfdObj* sfd, SfuoInf* inf, s32 bufno)
{
	s32 i;

	inf->unk0 = 0;
	for (i = 0; i < SFUO_MAX_CH; i++) {
		sfuo_InitUoch(&inf->uoch[i]);
		SFBUF_SetUoch(sfd, bufno, i, &inf->uoch[i]);
	}
}

void sfuo_InitUoch(SfuoCh* uoch)
{
	sfuo_SetUoch(uoch, 0, 0, 0, 0);
}

void sfuo_SetUoch(SfuoCh* uoch, s32 prm0, s32 prm1, s32 prm2, s32 prm3)
{
	uoch->prm[0] = prm0;
	uoch->prm[1] = prm1;
	uoch->prm[2] = prm2;
	uoch->prm[3] = prm3;
}

s32 SFUO_Destroy(SfdObj* sfd)
{
	return 0;
}

s32 SFUO_Standby(SfdObj* sfd)
{
	return 0;
}

s32 SFUO_Start(SfdObj* sfd)
{
	return 0;
}

s32 SFUO_Stop(SfdObj* sfd)
{
	return 0;
}

s32 SFUO_Pause(SfdObj* sfd, s32 sw)
{
	return 0;
}

s32 SFUO_GetWrite(SfdObj* sfd, s32 arg1, s32 arg2)
{
	return SFLIB_SetErr(sfd, SFUO_ERR_NOTSUPPORTED);
}

s32 SFUO_AddWrite(SfdObj* sfd, s32 arg1, s32 arg2)
{
	return SFLIB_SetErr(sfd, SFUO_ERR_NOTSUPPORTED);
}

s32 SFUO_GetRead(SfdObj* sfd, s32 arg1, s32 arg2)
{
	return SFLIB_SetErr(sfd, SFUO_ERR_NOTSUPPORTED);
}

s32 SFUO_AddRead(SfdObj* sfd, s32 arg1, s32 arg2)
{
	return SFLIB_SetErr(sfd, SFUO_ERR_NOTSUPPORTED);
}

s32 SFUO_Seek(SfdObj* sfd)
{
	return 0;
}
