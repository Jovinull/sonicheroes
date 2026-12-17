/*
 * CRI Sofdec seek support (SFSEE) for movieD.
 *
 * SFSEE analyses the head of a stream to find its byte rate, keeps the file
 * size, total time and byte rate the application or the stream supply, and
 * converts between play time and stream position for seeking. The SFD_*,
 * SFSEE_* and sfsee_* names and the callee names are CORROBORATED by the PS2
 * build symbols and relocations. The handle and seek-information layouts are
 * partial views; field names are inferred from use.
 *
 * The unit is built with -opt nocse: sfsee_UpdateEByteRate, its inlined
 * copies and sfsee_ExecHeadAnaly reload fields that common-subexpression
 * elimination would otherwise reuse (CORROBORATED by those matches).
 *
 * Status: 25 of 31 functions match. Open (source form UNKNOWN):
 * - sfsee_IsSeekAble, SFD_IsSeekAble, SFD_CnvTimeToPos, SFD_CnvPosToTime:
 *   retail materialises the inlined head-analysis result (stat == 1) and
 *   tests it; here the test folds into a direct compare.
 * - sfsee_ExecFinAnaly, SFSEE_ExecServer: retail keeps &sfd->see.pos in a
 *   saved register; here the address folds into the load.
 */
#include "types.h"

/* Header analysis states. */
#define SFSEE_STAT_ANALY 0 /* analysing the stream head */
#define SFSEE_STAT_END   1 /* analysis finished */

/* Transfer numbers (see sftrn.c). */
#define SFSEE_TRNO_SD 1 /* system demultiplexer */
#define SFSEE_TRNO_VD 2 /* video decoder */
#define SFSEE_TRNO_AD 3 /* audio decoder */

/* Conditions used here (meaning HYPOTHESIS, as in sftrn.c). */
#define SFSEE_COND_VIDEO   5
#define SFSEE_COND_AUDIO   6
#define SFSEE_COND_HDANALY 47 /* head analysis only */

/* Transfer setup command issued by SFD_Seek (meaning UNKNOWN). */
#define SFSEE_TRCMD_SEEK 13

/* Seek time that marks "no seek done" (HYPOTHESIS). */
#define SFSEE_TIME_NONE (-3)

/* Multiplex versions below this one store the mux rate in 2018-byte units
 * (HYPOTHESIS). */
#define SFSEE_MUXVER_NEW 108

/* SFLIB_SetErr codes (invalid handle). */
#define SFSEE_ERR_ENTRYSEEK      0xFF000151
#define SFSEE_ERR_SETSEEKPOSTBL  0xFF000152
#define SFSEE_ERR_STARTHEADANALY 0xFF000153
#define SFSEE_ERR_ISHEADANALYEND 0xFF000154
#define SFSEE_ERR_ISSEEKABLE     0xFF000155
#define SFSEE_ERR_CNVTIMETOPOS   0xFF000156
#define SFSEE_ERR_CNVPOSTOTIME   0xFF000157
#define SFSEE_ERR_SEEK           0xFF000158
#define SFSEE_ERR_SETFILESIZE    0xFF000159
#define SFSEE_ERR_SETTOTTIME     0xFF00015A
#define SFSEE_ERR_SETBYTERATE    0xFF00015B
#define SFSEE_ERR_SETSEEKPOS     0xFF00015C

/* Time/time-unit record (see sftim.c). */
typedef struct SftimTtu {
	s32 unk0[8]; /* 0x00 */
	s32 time;    /* 0x20 */
	s32 tunit;   /* 0x24 */
} SftimTtu;

/* Sofdec file header (SFHDS, partial), 0x894 bytes. */
typedef struct SfhdsFhd {
	s32 valid;    /* 0x000 (header found) */
	u8 unk4[0x8]; /* 0x004 */
	s32 rate;     /* 0x00C (byte rate) */
	u8 unk10[0x34 - 0x10];
	s32 tottime; /* 0x034 (total time) */
	u8 unk38[0x894 - 0x38];
} SfhdsFhd;

/* Seek information of a stream, 0xDC4 bytes. */
typedef struct SfseeInf {
	s32 stat;      /* 0x000 */
	s32 rate;      /* 0x004 (byte rate found by the head analysis) */
	s32 unk8;      /* 0x008 */
	SfhdsFhd fhd;  /* 0x00C */
	s32 mps;       /* 0x8A0 (system stream) */
	s32 muxrate;   /* 0x8A4 */
	s32 unk8A8;    /* 0x8A8 */
	s32 unk8AC[6]; /* 0x8AC */
	u8 unk8C4[0xAC4 - 0x8C4];
	s32 vfin;      /* 0xAC4 (video head analysed) */
	s32 vrate;     /* 0xAC8 */
	s32 unkACC;    /* 0xACC */
	SftimTtu vttu; /* 0xAD0 */
	u8 unkAF8[0xCFC - 0xAF8];
	s32 afin;      /* 0xCFC (audio head analysed) */
	s32 arate;     /* 0xD00 */
	s32 unkD04;    /* 0xD04 */
	s32 unkD08[3]; /* 0xD08 */
	u8 unkD14[0xD94 - 0xD14];
	s32 ebyterate; /* 0xD94 (effective byte rate) */
	s32 efsize;    /* 0xD98 (file size found while playing) */
	s32 ettime;    /* 0xD9C (total time found while playing) */
	s32 etunit;    /* 0xDA0 */
	s32 vplay;     /* 0xDA4 (stream has video) */
	s32 aplay;     /* 0xDA8 (stream has audio) */
	void* postbl;  /* 0xDAC (seek position table) */
	s32 fsize;     /* 0xDB0 (file size set by the application) */
	s32 ttime;     /* 0xDB4 (total time set by the application) */
	s32 tunit;     /* 0xDB8 */
	s32 byterate;  /* 0xDBC (byte rate set by the application) */
	s32 seekpos;   /* 0xDC0 (stream position of the seek) */
} SfseeInf;

/* Seek request. */
typedef struct SfdSeekPos {
	s32 pos;   /* 0x0 */
	s32 time;  /* 0x4 */
	s32 tunit; /* 0x8 */
} SfdSeekPos;

/* Seek part of a Sofdec handle. */
typedef struct SfseeHn {
	SfseeInf* inf;  /* 0x0 */
	SfdSeekPos pos; /* 0x4 */
} SfseeHn;

/* Transfer module state (partial), 0x44 bytes (see sftrn.c). */
typedef struct SfseeTrn {
	u8 unk0[0x14];
	s32 obufno[3]; /* 0x14 */
	s32 rdtot;     /* 0x20 (bytes read so far) */
	u8 unk24[0x20];
} SfseeTrn;

/* Transfer buffer state (partial), 0x74 bytes (see sftrn.c). */
typedef struct SfseeBuf {
	s32 itrno; /* 0x00 */
	s32 otrno; /* 0x04 */
	u8 unk8[0x6C];
} SfseeBuf;

/* Sofdec handle (partial). */
typedef struct SfdObj {
	u8 unk0[0xD4C];
	s32 lasttime;  /* 0x0D4C (tim.ttu6C.time in sftim.c) */
	s32 lasttunit; /* 0x0D50 (tim.ttu6C.tunit) */
	u8 unkD54[0x118C - 0xD54];
	SfseeBuf buf[8]; /* 0x118C */
	u8 unk152C[0x1AA0 - 0x152C];
	SfseeTrn trn[9]; /* 0x1AA0 */
	u8 unk1D04[0x2908 - 0x1D04];
	SfseeHn see; /* 0x2908 */
} SfdObj;

s32 SFCON_IsEndcodeSkip(SfdObj* sfd);
s32 SFHDS_GetMuxVerNum(SfdObj* sfd);
void SFHDS_InitFhd(SfhdsFhd* fhd);
s32 SFLIB_CheckHn(SfdObj* sfd);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);
void SFPL2_Standby(SfdObj* sfd);
s32 SFPLY_Stop(SfdObj* sfd);
s32 SFSET_GetCond(SfdObj* sfd, s32 cond);
void SFSET_SetCond(SfdObj* sfd, s32 cond, s32 val);
void SFTIM_InitTtu(SftimTtu* ttu, s32 time);
s32 SFTRN_CallTrSetup(SfdObj* sfd, s32 cmd, s32 arg);
s32 SFTRN_IsSetup(SfdObj* sfd, s32 trno);
void UTY_MemsetDword(void* dst, s32 val, s32 num);
s32 UTY_MulDiv(s32 a, s32 b, s32 c);

void SFSEE_InitHn(SfseeHn* see);
void SFD_InitSeek(SfseeInf* inf, s32 num);
void sfsee_InitSeekInf(SfseeInf* inf);
void sfsee_InitHeadInf(SfseeInf* inf);
s32 SFD_EntrySeek(SfdObj* sfd, SfseeInf* inf);
s32 SFD_SetSeekPosTbl(SfdObj* sfd, void* tbl);
void SFD_StartHeadAnaly(SfdObj* sfd);
s32 SFD_IsHeadAnalyEnd(SfdObj* sfd, s32* end);
void sfsee_IsHeadAnalyEnd(SfseeInf* inf, s32* end);
void SFSEE_FixAvPlay(SfdObj* sfd, s32 vplay, s32 aplay);
void SFSEE_ExecServer(SfdObj* sfd);
void sfsee_ExecHeadAnaly(SfdObj* sfd);
s32 sfsee_IsAudioAnalyzing(SfdObj* sfd, s32* fin, s32* on);
s32 sfsee_IsVideoAnalyzing(SfdObj* sfd, s32* fin, s32* on);
s32 sfsee_IsMpsStream(SfdObj* sfd);
s32 SFD_IsSeekAble(SfdObj* sfd, s32* able);
void sfsee_IsSeekAble(SfseeInf* inf, s32* able);
s32 SFD_CnvTimeToPos(SfdObj* sfd, s32 time, s32 tunit, s32* pos);
void sfsee_CnvTimeToPos(SfseeInf* inf, s32 time, s32 tunit, s32* pos);
void sfsee_SearchTimeToPos(SfseeInf* inf, s32 time, s32 tunit, s32* pos);
s32 SFD_CnvPosToTime(SfdObj* sfd, s32 pos, s32* time, s32* tunit);
void sfsee_CnvPosToTime(SfseeInf* inf, s32 pos, s32* time, s32* tunit);
void sfsee_SearchPosToTime(SfseeInf* inf, s32 pos, s32* time, s32* tunit);
s32 SFD_Seek(SfdObj* sfd, SfdSeekPos* pos);
s32 SFD_SetFileSize(SfdObj* sfd, s32 fsize);
s32 SFD_SetTotTime(SfdObj* sfd, s32 ttime, s32 tunit);
s32 SFD_SetByteRate(SfdObj* sfd, s32 byterate);
s32 SFD_SetSeekPos(SfdObj* sfd, s32 seekpos);
void sfsee_ExecFinAnaly(SfdObj* sfd);
s32 sfsee_GetInSjReadTot(SfdObj* sfd);
void sfsee_UpdateEByteRate(SfdObj* sfd);

void SFSEE_InitHn(SfseeHn* see)
{
	see->inf       = NULL;
	see->pos.pos   = 0;
	see->pos.time  = SFSEE_TIME_NONE;
	see->pos.tunit = 1;
}

void SFD_InitSeek(SfseeInf* inf, s32 num)
{
	s32 i;

	for (i = 0; i < num; i++) {
		sfsee_InitSeekInf(&inf[i]);
	}
}

void sfsee_InitSeekInf(SfseeInf* inf)
{
	UTY_MemsetDword(inf, 0, sizeof(SfseeInf) / 4);
	sfsee_InitHeadInf(inf);
	inf->ebyterate = 0;
	inf->efsize    = 0;
	inf->ettime    = -8;
	inf->etunit    = 1;
	inf->vplay     = -1;
	inf->aplay     = -1;
	inf->postbl    = NULL;
	inf->fsize     = 0;
	inf->ttime     = -8;
	inf->tunit     = 1;
	inf->byterate  = 0;
	inf->seekpos   = -1;
}

void sfsee_InitHeadInf(SfseeInf* inf)
{
	inf->stat = SFSEE_STAT_ANALY;
	inf->rate = 0;
	inf->unk8 = 0;
	SFHDS_InitFhd(&inf->fhd);
	inf->mps       = 0;
	inf->muxrate   = 0;
	inf->unk8A8    = 0;
	inf->unk8AC[0] = 0;
	inf->unk8AC[1] = 0;
	inf->unk8AC[2] = 0;
	inf->unk8AC[3] = 0;
	inf->unk8AC[4] = 0;
	inf->unk8AC[5] = 0;
	inf->vfin      = 0;
	inf->vrate     = 0;
	inf->unkACC    = 0;
	SFTIM_InitTtu(&inf->vttu, 0x7FFFFFFF);
	inf->afin      = 0;
	inf->arate     = 0;
	inf->unkD08[0] = 0;
	inf->unkD08[1] = 0;
	inf->unkD08[2] = 0;
	inf->unkD04    = 1;
}

s32 SFD_EntrySeek(SfdObj* sfd, SfseeInf* inf)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSEE_ERR_ENTRYSEEK);
	}
	sfd->see.inf = inf;
	return 0;
}

s32 SFD_SetSeekPosTbl(SfdObj* sfd, void* tbl)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSEE_ERR_SETSEEKPOSTBL);
	}
	sfd->see.inf->postbl = tbl;
	return 0;
}

void SFD_StartHeadAnaly(SfdObj* sfd)
{
	if (SFLIB_CheckHn(sfd) != 0) {
		SFLIB_SetErr(NULL, SFSEE_ERR_STARTHEADANALY);
		return;
	}
	SFSET_SetCond(sfd, SFSEE_COND_HDANALY, 1);
	SFPL2_Standby(sfd);
}

s32 SFD_IsHeadAnalyEnd(SfdObj* sfd, s32* end)
{
	*end = 0;
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSEE_ERR_ISHEADANALYEND);
	}
	sfsee_IsHeadAnalyEnd(sfd->see.inf, end);
	return 0;
}

void sfsee_IsHeadAnalyEnd(SfseeInf* inf, s32* end)
{
	if (inf->stat == SFSEE_STAT_END) {
		*end = 1;
	} else {
		*end = 0;
	}
}

void SFSEE_FixAvPlay(SfdObj* sfd, s32 vplay, s32 aplay)
{
	SfseeInf* inf;

	inf = sfd->see.inf;
	if (inf == NULL) {
		return;
	}
	if (inf->vplay < 0) {
		inf->vplay = vplay;
	}
	if (inf->aplay < 0) {
		inf->aplay = aplay;
	}
}

void SFSEE_ExecServer(SfdObj* sfd)
{
	if (sfd->see.inf == NULL) {
		return;
	}
	sfsee_ExecHeadAnaly(sfd);
	sfsee_ExecFinAnaly(sfd);
}

void sfsee_ExecHeadAnaly(SfdObj* sfd)
{
	SfseeInf* inf;
	s32 aon;
	s32 von;
	s32 rate;
	s32 unit;
	s32 valid;
	s32 fsize;
	s32 ttime;

	inf = sfd->see.inf;
	if (inf->stat != SFSEE_STAT_ANALY) {
		return;
	}
	if (sfsee_IsAudioAnalyzing(sfd, &inf->afin, &aon)) {
		return;
	}
	if (sfsee_IsVideoAnalyzing(sfd, &inf->vfin, &von)) {
		return;
	}
	if (sfsee_IsMpsStream(sfd) != 0) {
		inf->mps = 1;
		valid    = inf->fhd.valid;
		if (valid != 0 && inf->fhd.rate > 0) {
			fsize = inf->fsize;
			ttime = inf->fhd.tottime;
			if (fsize > 0 && ttime > 0) {
				rate = UTY_MulDiv(fsize, 1000, ttime);
			} else {
				rate = inf->fhd.rate;
			}
		} else if (valid != 0 && SFHDS_GetMuxVerNum(sfd) < SFSEE_MUXVER_NEW) {
			rate = (inf->muxrate << 11) / 2018;
		} else {
			rate = inf->muxrate;
		}
		unit = inf->unk8A8;
	} else if (von) {
		rate = inf->vrate;
		unit = inf->unkACC;
	} else if (aon) {
		rate = inf->arate;
		unit = inf->unkD04;
	} else {
		return;
	}
	inf->rate = rate;
	inf->unk8 = unit;
	inf->stat = SFSEE_STAT_END;
	sfsee_UpdateEByteRate(sfd);
}

s32 sfsee_IsAudioAnalyzing(SfdObj* sfd, s32* fin, s32* on)
{
	s32 ret;

	if (SFTRN_IsSetup(sfd, SFSEE_TRNO_AD) != 0 && SFSET_GetCond(sfd, SFSEE_COND_AUDIO) == 1) {
		*on = 1;
		if (*fin == 0) {
			ret = 1;
		} else {
			ret = 0;
		}
	} else {
		*on = 0;
		ret = 0;
	}
	return ret;
}

s32 sfsee_IsVideoAnalyzing(SfdObj* sfd, s32* fin, s32* on)
{
	s32 ret;

	if (SFTRN_IsSetup(sfd, SFSEE_TRNO_VD) != 0 && SFSET_GetCond(sfd, SFSEE_COND_VIDEO) == 1) {
		*on = 1;
		if (*fin == 0) {
			ret = 1;
		} else {
			ret = 0;
		}
	} else {
		*on = 0;
		ret = 0;
	}
	return ret;
}

s32 sfsee_IsMpsStream(SfdObj* sfd)
{
	return SFTRN_IsSetup(sfd, SFSEE_TRNO_SD) != 0;
}

s32 SFD_IsSeekAble(SfdObj* sfd, s32* able)
{
	*able = 0;
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSEE_ERR_ISSEEKABLE);
	}
	sfsee_IsSeekAble(sfd->see.inf, able);
	return 0;
}

void sfsee_IsSeekAble(SfseeInf* inf, s32* able)
{
	s32 end;

	*able = 0;
	if (inf == NULL) {
		return;
	}
	sfsee_IsHeadAnalyEnd(inf, &end);
	if (end == 1 && (inf->postbl != NULL || inf->ebyterate > 0)) {
		*able = 1;
	}
}

s32 SFD_CnvTimeToPos(SfdObj* sfd, s32 time, s32 tunit, s32* pos)
{
	SfseeInf* inf;
	s32 able;

	*pos = 0;
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSEE_ERR_CNVTIMETOPOS);
	}
	inf = sfd->see.inf;
	sfsee_IsSeekAble(inf, &able);
	if (able == 0) {
		return 0;
	}
	sfsee_CnvTimeToPos(inf, time, tunit, pos);
	return 0;
}

void sfsee_CnvTimeToPos(SfseeInf* inf, s32 time, s32 tunit, s32* pos)
{
	if (inf->postbl != NULL) {
		sfsee_SearchTimeToPos(inf, time, tunit, pos);
		return;
	}
	*pos = UTY_MulDiv(inf->ebyterate, time, tunit);
}

void sfsee_SearchTimeToPos(SfseeInf* inf, s32 time, s32 tunit, s32* pos)
{
	*pos = 0;
}

s32 SFD_CnvPosToTime(SfdObj* sfd, s32 pos, s32* time, s32* tunit)
{
	SfseeInf* inf;
	s32 able;

	*time  = 0;
	*tunit = 1;
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSEE_ERR_CNVPOSTOTIME);
	}
	inf = sfd->see.inf;
	sfsee_IsSeekAble(inf, &able);
	if (able == 0) {
		return 0;
	}
	sfsee_CnvPosToTime(inf, pos, time, tunit);
	return 0;
}

void sfsee_CnvPosToTime(SfseeInf* inf, s32 pos, s32* time, s32* tunit)
{
	if (inf->postbl != NULL) {
		sfsee_SearchPosToTime(inf, pos, time, tunit);
		return;
	}
	if (inf->ebyterate <= 0) {
		*time = 0;
	} else {
		*time = UTY_MulDiv(pos, 1000, inf->ebyterate);
	}
	*tunit = 1000;
}

void sfsee_SearchPosToTime(SfseeInf* inf, s32 pos, s32* time, s32* tunit)
{
	*time  = 0;
	*tunit = 1000;
}

s32 SFD_Seek(SfdObj* sfd, SfdSeekPos* pos)
{
	SfseeInf* inf;
	s32 ret;
	s32 ofs;

	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSEE_ERR_SEEK);
	}
	inf = sfd->see.inf;
	if (inf == NULL) {
		return 0;
	}
	ret = SFPLY_Stop(sfd);
	if (ret != 0) {
		return ret;
	}
	SFSET_SetCond(sfd, SFSEE_COND_HDANALY, 0);
	if (inf->vplay == 0) {
		SFSET_SetCond(sfd, SFSEE_COND_VIDEO, 0);
	}
	if (inf->aplay == 0) {
		SFSET_SetCond(sfd, SFSEE_COND_AUDIO, 0);
	}
	ofs          = pos->pos;
	sfd->see.pos = *pos;
	return SFTRN_CallTrSetup(sfd, SFSEE_TRCMD_SEEK, ofs);
}

s32 SFD_SetFileSize(SfdObj* sfd, s32 fsize)
{
	SfseeInf* inf;

	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSEE_ERR_SETFILESIZE);
	}
	inf = sfd->see.inf;
	if (inf == NULL) {
		return 0;
	}
	inf->fsize = fsize;
	sfsee_UpdateEByteRate(sfd);
	return 0;
}

s32 SFD_SetTotTime(SfdObj* sfd, s32 ttime, s32 tunit)
{
	SfseeInf* inf;

	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSEE_ERR_SETTOTTIME);
	}
	inf = sfd->see.inf;
	if (inf == NULL) {
		return 0;
	}
	inf->ttime = ttime;
	inf->tunit = tunit;
	sfsee_UpdateEByteRate(sfd);
	return 0;
}

s32 SFD_SetByteRate(SfdObj* sfd, s32 byterate)
{
	SfseeInf* inf;

	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSEE_ERR_SETBYTERATE);
	}
	inf = sfd->see.inf;
	if (inf == NULL) {
		return 0;
	}
	inf->byterate = byterate;
	sfsee_UpdateEByteRate(sfd);
	return 0;
}

s32 SFD_SetSeekPos(SfdObj* sfd, s32 seekpos)
{
	SfseeInf* inf;

	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFSEE_ERR_SETSEEKPOS);
	}
	inf = sfd->see.inf;
	if (inf == NULL) {
		return 0;
	}
	inf->seekpos = seekpos;
	return 0;
}

void sfsee_ExecFinAnaly(SfdObj* sfd)
{
	SfdSeekPos* pos;
	SfseeInf* inf;
	s32 upd;
	s32 ofs;
	s32 rdtot;

	pos = &sfd->see.pos;
	inf = sfd->see.inf;
	if (SFCON_IsEndcodeSkip(sfd) != 0) {
		return;
	}
	upd = 0;
	if (inf->efsize <= 0) {
		ofs = (pos->time == SFSEE_TIME_NONE) ? 0 : inf->seekpos;
		if (ofs >= 0) {
			rdtot = sfsee_GetInSjReadTot(sfd);
			if (rdtot != -1) {
				inf->efsize = ofs + rdtot;
				upd         = 1;
			}
		}
	}
	if (inf->ettime <= 0 && sfd->lasttime > 0) {
		inf->ettime = sfd->lasttime;
		upd         = 1;
		inf->etunit = sfd->lasttunit;
	}
	if (upd != 0) {
		sfsee_UpdateEByteRate(sfd);
	}
}

s32 sfsee_GetInSjReadTot(SfdObj* sfd)
{
	s32 rdtot;
	s32 ret;
	SfseeTrn* trn;

	trn   = sfd->trn;
	rdtot = ((s32*)&trn[sfd->buf[trn[0].obufno[0]].otrno])[8];
	if (rdtot < 0) {
		ret = -1;
	} else {
		ret = rdtot;
	}
	return ret;
}

void sfsee_UpdateEByteRate(SfdObj* sfd)
{
	SfseeInf* inf;
	s32 fsize;
	s32 ttime;
	s32 tunit;

	inf = sfd->see.inf;
	if (inf->byterate > 0) {
		inf->ebyterate = inf->byterate;
		return;
	}
	fsize = inf->fsize;
	ttime = inf->ttime;
	tunit = inf->tunit;
	if (fsize > 0 && ttime > 0) {
		inf->ebyterate = UTY_MulDiv(fsize, tunit, ttime);
		return;
	}
	if (inf->rate > 0) {
		inf->ebyterate = inf->rate;
		return;
	}
	if (fsize <= 0) {
		fsize = inf->efsize;
	}
	if (ttime <= 0) {
		ttime = inf->ettime;
		tunit = inf->etunit;
	}
	if (fsize > 0 && ttime > 0) {
		inf->ebyterate = UTY_MulDiv(fsize, tunit, ttime);
		return;
	}
	inf->ebyterate = inf->rate;
}
