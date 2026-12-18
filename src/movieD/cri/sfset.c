/*
 * CRI Sofdec settings (SFSET) for movieD.
 *
 * SFSET keeps the playback conditions of a Sofdec handle (and the library
 * defaults new handles start from) and answers the information queries of
 * the SFD API: handle and server status, movie, playback and timer
 * information, transfer handles and the Sofdec header. The SFD_*, SFSET_* and
 * sfset_* names and the callee names are CORROBORATED by the PS2 build
 * symbols and relocations. The handle layout is a partial view; field names
 * are inferred from use.
 */
#include "types.h"

/* Number of conditions. */
#define SFSET_COND_NUM 100

/* Conditions that need a transfer module (HYPOTHESIS, as in sftrn.c). */
#define SFSET_COND_VIDEO 5 /* needs the video decoder */
#define SFSET_COND_AUDIO 6 /* needs the audio decoder */

/* Transfer numbers checked by sfset_IsCondValid. */
#define SFSET_TRNO_VD 2
#define SFSET_TRNO_AD 3

/* Number of handles the library tracks. */
#define SFSET_HN_NUM 8

/* SFLIB_SetErr codes (invalid handle). */
#define SFSET_ERR_GETHNSTAT       0xFF000111
#define SFSET_ERR_SETCOND         0xFF000112
#define SFSET_ERR_GETCOND         0xFF000113
#define SFSET_ERR_GETMVINF        0xFF000114
#define SFSET_ERR_GETTRHN         0xFF000117
#define SFSET_ERR_GETPLYINF       0xFF000119
#define SFSET_ERR_GETTMRINF       0xFF00011A
#define SFSET_ERR_GETSOFDECHEADER 0xFF00011C

/* Running statistics of timer samples (see sftmr.c), 0x20 bytes. */
typedef struct SfsetTsum {
	s64 sum; /* 0x00 */
	s64 min; /* 0x08 */
	s64 max; /* 0x10 */
	s32 cnt; /* 0x18 */
} SfsetTsum;

/* Timer information. */
typedef struct SfdTmrInf {
	SfsetTsum tsum[6]; /* 0x00 */
} SfdTmrInf;

/* Movie information (16 words, field meaning UNKNOWN). */
typedef struct SfdMvInf {
	s32 prm[16];
} SfdMvInf;

/* Playback information (16 words, field meaning UNKNOWN). */
typedef struct SfdPlyInf {
	s32 prm[16];
} SfdPlyInf;

/* Transfer module state (partial), 0x44 bytes. */
typedef struct SfsetTrn {
	u8 unk0[0x8];
	void** obj;    /* 0x08 (module object; its first word is the handle) */
	u8 unkC[0x38]; /* 0x0C */
} SfsetTrn;

/* Sofdec handle (partial). */
typedef struct SfdObj {
	u8 unk0[0x48];
	s32 stat; /* 0x0048 */
	u8 unk4C[0x78 - 0x4C];
	s32 hdrflg; /* 0x0078 (Sofdec header read) */
	u8 unk7C[0x108 - 0x7C];
	s32 hdrsiz;       /* 0x0108 */
	u8 hdr[0x800];    /* 0x010C (Sofdec header, size UNKNOWN) */
	SfdMvInf mvinf;   /* 0x090C */
	SfdPlyInf plyinf; /* 0x094C */
	u8 unk98C[0x9A0 - 0x98C];
	s32 cond[SFSET_COND_NUM];    /* 0x09A0 */
	s32 usrcond[SFSET_COND_NUM]; /* 0x0B30 */
	u8 unkCC0[0x1AA0 - 0xCC0];
	SfsetTrn trn[9]; /* 0x1AA0 */
	u8 unk1D04[0x2918 - 0x1D04];
	SfdTmrInf tmrinf; /* 0x2918 */
} SfdObj;

/* Sofdec library work (partial). */
typedef struct SflibWork {
	s32 cond[SFSET_COND_NUM]; /* 0x000 (defaults for new handles) */
	u8 unk190[0x204 - 0x190];
	SfdObj* hn[SFSET_HN_NUM]; /* 0x204 */
} SflibWork;

s32 SFLIB_CheckHn(SfdObj* sfd);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);
s32 SFPLY_DecideSvrStat(void);
s32 SFTRN_IsSetup(SfdObj* sfd, s32 trno);

extern SflibWork SFLIB_libwork;

s32 SFD_GetSvrStat(void);
s32 SFD_GetHnStat(SfdObj* sfd);
s32 SFD_SetCond(SfdObj* sfd, s32 cond, s32 val);
void sfset_SetCondAll(s32 cond, s32 val);
void SFSET_SetCond(SfdObj* sfd, s32 cond, s32 val);
void sfset_SetUsrCond(SfdObj* sfd, s32 cond, s32 val);
s32 sfset_IsCondValid(SfdObj* sfd, s32 cond, s32 val);
s32 SFD_GetCond(SfdObj* sfd, s32 cond, s32* val);
s32 SFSET_GetCond(SfdObj* sfd, s32 cond);
s32 SFD_GetMvInf(SfdObj* sfd, SfdMvInf* mvinf);
s32 SFD_GetPlyInf(SfdObj* sfd, SfdPlyInf* plyinf);
s32 SFD_GetTmrInf(SfdObj* sfd, SfdTmrInf* tmrinf);
s32 SFD_GetTrHn(SfdObj* sfd, s32 trno, void** hn);
void SFSET_GetTrHn(SfdObj* sfd, s32 trno, void** hn);
s32 SFD_GetSofdecHeader(SfdObj* sfd, u8** hdr, s32* hdrsiz);

s32 SFD_GetSvrStat(void)
{
	return SFPLY_DecideSvrStat();
}

s32 SFD_GetHnStat(SfdObj* sfd)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		SFLIB_SetErr(NULL, SFSET_ERR_GETHNSTAT);
	}
	return sfd->stat;
}

s32 SFD_SetCond(SfdObj* sfd, s32 cond, s32 val)
{
	if (sfd == NULL) {
		sfset_SetCondAll(cond, val);
		SFLIB_libwork.cond[cond] = val;
	} else {
		if (SFLIB_CheckHn(sfd) != 0) {
			return SFLIB_SetErr(NULL, SFSET_ERR_SETCOND);
		}
		SFSET_SetCond(sfd, cond, val);
		sfset_SetUsrCond(sfd, cond, val);
	}
	return 0;
}

void sfset_SetCondAll(s32 cond, s32 val)
{
	SfdObj** hn;
	s32 i;
	SfdObj* sfd;

	hn = &SFLIB_libwork.hn[0];
	for (i = 0; i < SFSET_HN_NUM; i++) {
		sfd = hn[i];
		if (sfd != NULL) {
			SFSET_SetCond(sfd, cond, val);
		}
	}
}

void SFSET_SetCond(SfdObj* sfd, s32 cond, s32 val)
{
	if (sfset_IsCondValid(sfd, cond, val)) {
		sfd->cond[cond] = val;
	}
}

void sfset_SetUsrCond(SfdObj* sfd, s32 cond, s32 val)
{
	if (sfset_IsCondValid(sfd, cond, val)) {
		sfd->usrcond[cond] = val;
	}
}

s32 sfset_IsCondValid(SfdObj* sfd, s32 cond, s32 val)
{
	if (cond == SFSET_COND_AUDIO && val == 1 && SFTRN_IsSetup(sfd, SFSET_TRNO_AD) == 0) {
		return 0;
	}
	if (cond == SFSET_COND_VIDEO && val == 1 && SFTRN_IsSetup(sfd, SFSET_TRNO_VD) == 0) {
		return 0;
	}
	return 1;
}

s32 SFD_GetCond(SfdObj* sfd, s32 cond, s32* val)
{
	if (sfd == NULL) {
		*val = SFLIB_libwork.cond[cond];
	} else {
		if (SFLIB_CheckHn(sfd) != 0) {
			return SFLIB_SetErr(NULL, SFSET_ERR_GETCOND);
		}
		*val = SFSET_GetCond(sfd, cond);
	}
	return 0;
}

s32 SFSET_GetCond(SfdObj* sfd, s32 cond)
{
	return sfd->cond[cond];
}

s32 SFD_GetMvInf(SfdObj* sfd, SfdMvInf* mvinf)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSET_ERR_GETMVINF);
	}
	*mvinf = sfd->mvinf;
	return 0;
}

s32 SFD_GetPlyInf(SfdObj* sfd, SfdPlyInf* plyinf)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSET_ERR_GETPLYINF);
	}
	*plyinf = sfd->plyinf;
	return 0;
}

s32 SFD_GetTmrInf(SfdObj* sfd, SfdTmrInf* tmrinf)
{
	SfsetTsum* ts;
	s32 i;

	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSET_ERR_GETTMRINF);
	}
	*tmrinf = sfd->tmrinf;
	for (i = 1; i < 4; i++) {
		ts = &tmrinf->tsum[i];
		tmrinf->tsum[0].sum += ts->sum;
		tmrinf->tsum[0].min = (ts->min < tmrinf->tsum[0].min) ? ts->min : tmrinf->tsum[0].min;
		tmrinf->tsum[0].max = (ts->max > tmrinf->tsum[0].max) ? ts->max : tmrinf->tsum[0].max;
		tmrinf->tsum[0].cnt += ts->cnt;
	}
	return 0;
}

s32 SFD_GetTrHn(SfdObj* sfd, s32 trno, void** hn)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSET_ERR_GETTRHN);
	}
	SFSET_GetTrHn(sfd, trno, hn);
	return 0;
}

void SFSET_GetTrHn(SfdObj* sfd, s32 trno, void** hn)
{
	void** obj;

	obj = sfd->trn[trno].obj;
	if (obj == NULL) {
		*hn = NULL;
		return;
	}
	*hn = *obj;
}

s32 SFD_GetSofdecHeader(SfdObj* sfd, u8** hdr, s32* hdrsiz)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSET_ERR_GETSOFDECHEADER);
	}
	if (sfd->hdrflg != 0) {
		*hdr    = sfd->hdr;
		*hdrsiz = sfd->hdrsiz;
	} else {
		*hdr    = NULL;
		*hdrsiz = 0;
	}
	return 0;
}
