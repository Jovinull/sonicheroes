/*
 * CRI Sofdec playback control, part 2 (SFPL2) for movieD.
 *
 * SFPL2 pauses and resumes a Sofdec handle, starts it in standby, and sets the
 * playback speed and the audio and video channels. The SFD_*, SFPL2_* and
 * sfpl2_* names and the callee names are CORROBORATED by the PS2 build symbols
 * and relocations. The handle layout is a partial view; field names are
 * inferred from use.
 */
#include "types.h"

/* Handle states (see sfply.c). */
#define SFPL2_STAT_STBY 3
#define SFPL2_STAT_PLAY 4

/* SFPL2_Pause requests. */
#define SFPL2_PAUSE_OFF   0 /* release one pause */
#define SFPL2_PAUSE_ON    1 /* add one pause */
#define SFPL2_PAUSE_AGAIN 2 /* pause requested while already paused */

/* Conditions (see sfply.c). */
#define SFPL2_COND_VIDEOCH 29
#define SFPL2_COND_AUDIOCH 30

/* SFLIB_SetErr codes (invalid handle). */
#define SFPL2_ERR_GETPASTAT 0xFF000141
#define SFPL2_ERR_PAUSE     0xFF000142
#define SFPL2_ERR_STANDBY   0xFF000143
#define SFPL2_ERR_SETSPEED  0xFF000144
#define SFPL2_ERR_AUDIOCH   0xFF000145
#define SFPL2_ERR_VIDEOCH   0xFF000146

/* Sofdec handle (partial). */
typedef struct SfdObj {
	u8 unk0[0x44];
	s32 svrreq;  /* 0x44 (server run requested) */
	s32 stat;    /* 0x48 */
	s32 reqstat; /* 0x4C */
	s32 pause;   /* 0x50 (pause switch set through SFD_Pause) */
	s32 npause;  /* 0x54 (pause nesting count) */
} SfdObj;

s32 SFLIB_CheckHn(SfdObj* sfd);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);
void SFSET_SetCond(SfdObj* sfd, s32 cond, s32 val);
void SFTIM_Pause(SfdObj* sfd, s32 sw);
void SFTIM_SetSpeed(SfdObj* sfd, s32 speed);
void SFAOAP_SetSpeed(SfdObj* sfd, s32 speed);
s32 SFTRN_CallTrtTrif(SfdObj* sfd, s32 trno, s32 no, s32 arg1, s32 arg2);

s32 SFD_GetPaStat(SfdObj* sfd);
s32 SFD_Pause(SfdObj* sfd, s32 sw);
s32 SFPL2_Pause(SfdObj* sfd, s32 req);
s32 sfpl2_PauseExec(SfdObj* sfd, s32 sw);
s32 sfpl2_TrPause(SfdObj* sfd, s32 sw);
s32 SFD_Standby(SfdObj* sfd);
s32 SFPL2_Standby(SfdObj* sfd);
s32 SFD_SetSpeed(SfdObj* sfd, s32 speed);
s32 SFD_SetAudioCh(SfdObj* sfd, s32 ch);
s32 SFD_SetVideoCh(SfdObj* sfd, s32 ch);

s32 SFD_GetPaStat(SfdObj* sfd)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		SFLIB_SetErr(NULL, SFPL2_ERR_GETPASTAT);
		return 0;
	}
	return sfd->pause;
}

s32 SFD_Pause(SfdObj* sfd, s32 sw)
{
	s32 pause;
	s32 req;
	s32 ret;

	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFPL2_ERR_PAUSE);
	}
	pause = sfd->pause;
	if (sw == 0) {
		if (pause == 0) {
			return 0;
		}
		req = SFPL2_PAUSE_OFF;
	} else if (pause == 0) {
		req = SFPL2_PAUSE_ON;
	} else {
		req = SFPL2_PAUSE_AGAIN;
	}
	sfd->pause  = sw;
	ret         = SFPL2_Pause(sfd, req);
	sfd->svrreq = 1;
	return ret;
}

s32 SFPL2_Pause(SfdObj* sfd, s32 req)
{
	s32 ret;

	ret = 0;
	switch (req) {
		case SFPL2_PAUSE_AGAIN:
			if (sfd->stat == SFPL2_STAT_PLAY) {
				ret = sfpl2_PauseExec(sfd, SFPL2_PAUSE_AGAIN);
			}
			break;
		case SFPL2_PAUSE_ON:
			if (sfd->npause++ == 0) {
				ret = sfpl2_PauseExec(sfd, SFPL2_PAUSE_ON);
			}
			break;
		case SFPL2_PAUSE_OFF:
			if (--sfd->npause == 0) {
				ret = sfpl2_PauseExec(sfd, SFPL2_PAUSE_OFF);
			}
			break;
	}
	return ret;
}

s32 sfpl2_PauseExec(SfdObj* sfd, s32 sw)
{
	if (sfd->reqstat != SFPL2_STAT_STBY && sfd->reqstat != SFPL2_STAT_PLAY) {
		return 0;
	}
	SFTIM_Pause(sfd, sw);
	return sfpl2_TrPause(sfd, sw);
}

s32 sfpl2_TrPause(SfdObj* sfd, s32 sw)
{
	s32 ret;
	s32 ret2;

	ret  = SFTRN_CallTrtTrif(sfd, 7, 8, sw, 0);
	ret2 = 0;
	if (ret != 0) {
		ret2 = ret;
	}
	return ret2;
}

s32 SFD_Standby(SfdObj* sfd)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFPL2_ERR_STANDBY);
	}
	return SFPL2_Standby(sfd);
}

s32 SFPL2_Standby(SfdObj* sfd)
{
	sfd->reqstat = SFPL2_STAT_STBY;
	return 0;
}

s32 SFD_SetSpeed(SfdObj* sfd, s32 speed)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFPL2_ERR_SETSPEED);
	}
	SFTIM_SetSpeed(sfd, speed);
	SFAOAP_SetSpeed(sfd, speed);
	return 0;
}

s32 SFD_SetAudioCh(SfdObj* sfd, s32 ch)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFPL2_ERR_AUDIOCH);
	}
	SFSET_SetCond(sfd, SFPL2_COND_AUDIOCH, ch);
	return 0;
}

s32 SFD_SetVideoCh(SfdObj* sfd, s32 ch)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFPL2_ERR_VIDEOCH);
	}
	SFSET_SetCond(sfd, SFPL2_COND_VIDEOCH, ch);
	return 0;
}
