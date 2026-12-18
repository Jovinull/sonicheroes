/*
 * CRI Sofdec MPEG video frame pool (SFMPVF) for movieD.
 *
 * SFMPVF keeps the state of the decoded picture frames of the MPEG video
 * transfer module: a frame is allocated for decoding, put on standby when
 * decoded (or on reference standby while the decoder still refers to it),
 * held for display in presentation order and released after drawing. The
 * SFMPVF_* and sfmpvf_IsChkFirst function names are CORROBORATED by the PS2
 * build symbols and by the retail callers in sfmpv.c and sfply.c; the PS2
 * SFMPVF_SearchFrmObj and SFMPVF_SearchVfrmData have no GameCube code. The
 * layouts are partial views; field names are inferred from use.
 */
#include "types.h"

/* Transfer module number of the video decoder (see sftrn.c). */
#define SFMPVF_TRNO_VD 2

/* Handle state while playing (see sfply.c). */
#define SFMPVF_STAT_PLAY 4

/* SFSET condition: synchronisation mode (time source, see sftim.c). */
#define SFMPVF_COND_SYNCMODE 15

/* Frame states. */
#define SFMPVF_FRM_FREE    0 /* unused */
#define SFMPVF_FRM_DEC     1 /* allocated for decoding */
#define SFMPVF_FRM_STBY    2 /* decoded, waiting for display */
#define SFMPVF_FRM_DRAW    3 /* being drawn, still referred to (HYPOTHESIS) */
#define SFMPVF_FRM_REFSTBY 4 /* decoded and still referred to by the decoder */

/* Picture frame, 0x78 bytes. */
typedef struct SfmpvfFrm {
	s32 stat;  /* 0x00 */
	s32 unk4;  /* 0x04 */
	s32 time;  /* 0x08 (presentation time) */
	s32 tunit; /* 0x0C (time unit) */
	u8 unk10[0x68];
} SfmpvfFrm;

/* MPEG video transfer work (partial, see sfmpv.c). */
typedef struct SfmpvfWork {
	u8 unk0[0x7C];
	s32 termdec; /* 0x07C (decoding terminated) */
	s32 gopstat; /* 0x080 */
	u8 unk84[0xB0];
	s32 nfrm;         /* 0x134 */
	SfmpvfFrm frm[1]; /* 0x138 (nfrm frames; the array bound is UNKNOWN) */
} SfmpvfWork;

/* Transfer module state (partial, see sfply.c), 0x44 bytes. */
typedef struct SfmpvfTrn {
	u8 unk0[0x8];
	void* wk; /* 0x08 */
	u8 unkC[0x38];
} SfmpvfTrn;

/* Sofdec handle (partial). */
typedef struct SfdObj {
	u8 unk0[0x48];
	s32 stat; /* 0x0048 */
	u8 unk4C[0x1A54];
	SfmpvfTrn trn[9]; /* 0x1AA0 */
} SfdObj;

#define SFMPVF_WK(sfd) ((SfmpvfWork*)(sfd)->trn[SFMPVF_TRNO_VD].wk)

void SFLIB_LockCs(void* cs);
void SFLIB_UnlockCs(void* cs);
s32 SFSET_GetCond(SfdObj* sfd, s32 cond);
s32 SFTIM_IsGetFrmTimeTunit(SfdObj* sfd, s32 time, s32 tunit);

void SFMPVF_TermDec(SfdObj* sfd);
s32 SFMPVF_IsTermDec(SfdObj* sfd);
void SFMPVF_SetGopStat(SfdObj* sfd, s32 stat);
s32 SFMPVF_GetNumFrm(SfdObj* sfd);
SfmpvfFrm* SFMPVF_AllocFrm(SfdObj* sfd);
void SFMPVF_FreeFrm(SfmpvfFrm* frm);
void SFMPVF_StbyFrm(SfmpvfFrm* frm);
void SFMPVF_RefStbyFrm(SfmpvfFrm* frm);
void SFMPVF_EndDrawFrm(SfmpvfFrm* frm);
void SFMPVF_EndRefFrm(SfmpvfFrm* frm);
SfmpvfFrm* SFMPVF_HoldFrm(SfdObj* sfd, s32* last);
s32 SFMPVF_IsNextFrmReady(SfdObj* sfd);
s32 sfmpvf_IsChkFirst(SfmpvfFrm* first, SfmpvfFrm* frm);

void SFMPVF_TermDec(SfdObj* sfd)
{
	SFMPVF_WK(sfd)->termdec = 1;
}

s32 SFMPVF_IsTermDec(SfdObj* sfd)
{
	return SFMPVF_WK(sfd)->termdec;
}

void SFMPVF_SetGopStat(SfdObj* sfd, s32 stat)
{
	SFMPVF_WK(sfd)->gopstat = stat;
}

s32 SFMPVF_GetNumFrm(SfdObj* sfd)
{
	SfmpvfWork* wk;
	SfmpvfFrm* frm;
	s32 cs;
	s32 i;
	s32 n;

	SFLIB_LockCs(&cs);
	wk = SFMPVF_WK(sfd);
	n  = 0;
	for (i = 0, frm = wk->frm; i < wk->nfrm; i++, frm++) {
		if (frm->stat == SFMPVF_FRM_STBY || frm->stat == SFMPVF_FRM_REFSTBY) {
			n++;
		}
	}
	if (wk->termdec == 1 && n == 0) {
		n = -1;
	}
	SFLIB_UnlockCs(&cs);
	return n;
}

SfmpvfFrm* SFMPVF_AllocFrm(SfdObj* sfd)
{
	SfmpvfFrm* frm;
	s32 cs;
	s32 i;
	SfmpvfWork* wk;
	s32 nfrm;

	SFLIB_LockCs(&cs);
	wk   = SFMPVF_WK(sfd);
	nfrm = wk->nfrm;
	for (i = 0, frm = wk->frm; i < nfrm; i++, frm++) {
		if (frm->stat == SFMPVF_FRM_FREE) {
			frm->stat = SFMPVF_FRM_DEC;
			break;
		}
	}
	if (i == nfrm) {
		frm = NULL;
	}
	SFLIB_UnlockCs(&cs);
	return frm;
}

void SFMPVF_FreeFrm(SfmpvfFrm* frm)
{
	if (frm != NULL) {
		frm->stat = SFMPVF_FRM_FREE;
	}
}

void SFMPVF_StbyFrm(SfmpvfFrm* frm)
{
	if (frm != NULL) {
		frm->stat = SFMPVF_FRM_STBY;
	}
}

void SFMPVF_RefStbyFrm(SfmpvfFrm* frm)
{
	if (frm != NULL) {
		frm->stat = SFMPVF_FRM_REFSTBY;
	}
}

void SFMPVF_EndDrawFrm(SfmpvfFrm* frm)
{
	if (frm != NULL) {
		if (frm->stat == SFMPVF_FRM_REFSTBY) {
			frm->stat = SFMPVF_FRM_DRAW;
		} else {
			frm->stat = SFMPVF_FRM_FREE;
		}
	}
}

void SFMPVF_EndRefFrm(SfmpvfFrm* frm)
{
	if (frm != NULL) {
		if (frm->stat == SFMPVF_FRM_REFSTBY) {
			frm->stat = SFMPVF_FRM_STBY;
		} else {
			frm->stat = SFMPVF_FRM_FREE;
		}
	}
}

SfmpvfFrm* SFMPVF_HoldFrm(SfdObj* sfd, s32* last)
{
	SfmpvfFrm* first;
	s32 cs;
	s32 i;
	s32 n;
	SfmpvfFrm* frm;
	SfmpvfWork* wk;
	s32 nfrm;

	SFLIB_LockCs(&cs);
	wk    = SFMPVF_WK(sfd);
	first = NULL;
	n     = 0;
	nfrm  = wk->nfrm;
	frm   = wk->frm;
	*last = 0;
	for (i = 0; i < nfrm; i++, frm++) {
		if (frm->stat == SFMPVF_FRM_STBY || frm->stat == SFMPVF_FRM_REFSTBY) {
			n++;
			if (sfmpvf_IsChkFirst(first, frm) != 0) {
				first = frm;
			}
		}
	}
	if (n == 1) {
		if (wk->termdec != 0) {
			*last = 1;
		} else if (wk->gopstat == 0) {
			first = NULL;
		}
	}
	SFLIB_UnlockCs(&cs);
	return first;
}

s32 SFMPVF_IsNextFrmReady(SfdObj* sfd)
{
	s32 n;
	SfmpvfFrm* frm;
	SfmpvfFrm* second;
	s32 ret;
	SfmpvfFrm* first;
	SfmpvfWork* wk;
	s32 i;
	s32 cs;

	SFLIB_LockCs(&cs);
	wk     = SFMPVF_WK(sfd);
	second = NULL;
	first  = NULL;
	n      = 0;
	for (i = 0, frm = wk->frm; i < wk->nfrm; i++, frm++) {
		if (frm->stat == SFMPVF_FRM_STBY || frm->stat == SFMPVF_FRM_REFSTBY) {
			n++;
			if (sfmpvf_IsChkFirst(first, frm) != 0) {
				second = first;
				first  = frm;
			} else if (sfmpvf_IsChkFirst(second, frm) != 0) {
				second = frm;
			}
		}
	}
	if (sfd->stat != SFMPVF_STAT_PLAY) {
		ret = 0;
	} else if (n <= 1) {
		ret = 0;
	} else if (n == 2 && wk->termdec == 0) {
		ret = 0;
	} else if (SFSET_GetCond(sfd, SFMPVF_COND_SYNCMODE) == 0) {
		ret = 1;
	} else if (SFTIM_IsGetFrmTimeTunit(sfd, second->time, second->tunit) != 0) {
		ret = 1;
	} else {
		ret = 0;
	}
	SFLIB_UnlockCs(&cs);
	return ret;
}

/* Returns whether frm is presented before first (any frame if first is NULL). */
s32 sfmpvf_IsChkFirst(SfmpvfFrm* first, SfmpvfFrm* frm)
{
	if (first == NULL) {
		return 1;
	}
	if (first->time > frm->time) {
		return 1;
	}
	return 0;
}
