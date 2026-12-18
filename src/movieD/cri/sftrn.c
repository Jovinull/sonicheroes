/*
 * CRI Sofdec transfer manager (SFTRN) for movieD.
 *
 * A Sofdec handle holds nine transfer modules (input, system demultiplexer,
 * video and audio decoders and outputs, user-data output) and eight buffers
 * between them. SFTRN initializes the transfer modules, connects transfers
 * and buffers into the playback graph the handle's transfer table allows and
 * dispatches calls through each module's interface. The SFTRN_* and sftrn_*
 * names and the callee names are CORROBORATED by the PS2 build symbols and
 * relocations. The handle layout is a partial view: only the fields used
 * here are named, and the field names are inferred from their use.
 */
#include "types.h"

/* Transfer numbers (roles inferred from the graph SFTRN builds). */
#define SFTRN_IN  0 /* input */
#define SFTRN_SD  1 /* system demultiplexer */
#define SFTRN_VD  2 /* video decoder */
#define SFTRN_AD  3 /* audio decoder */
#define SFTRN_V4  4 /* optional video stage (UNKNOWN role) */
#define SFTRN_A5  5 /* optional audio stage (UNKNOWN role) */
#define SFTRN_VO  6 /* video output */
#define SFTRN_AO  7 /* audio output */
#define SFTRN_UO  8 /* user-data output */
#define SFTRN_NUM 9

/* Number of buffers; also the buffer number meaning "not connected". */
#define SFTRN_BUF_NUM 8

/* Number of entries of the transfer entry table SFTRN_Init copies. */
#define SFTRN_ENTRY_NUM 15

/* SFSET_SetCond conditions turned off when a stream kind is absent. */
#define SFTRN_COND_VIDEO 5 /* HYPOTHESIS */
#define SFTRN_COND_AUDIO 6 /* HYPOTHESIS */

/* SFLIB_SetErr code for a transfer table SFTRN cannot connect. */
#define SFTRN_ERR_BUILD 0xFF000302

struct SfdObj;

/* Transfer interface entry: every interface entry is called through this. */
typedef s32 (*SftrnFn)(struct SfdObj* sfd, s32 arg1, s32 arg2, s32 arg3);

/* Transfer module interface (an array of 14 entries). */
typedef struct SfdTrIf {
	SftrnFn fn[14];
} SfdTrIf;

/* Transfer module state, 0x44 bytes. */
typedef struct SftrnObj {
	s32 prepflg;    /* 0x00 */
	s32 termflg;    /* 0x04 */
	void* obj;      /* 0x08 (module-owned object) */
	SfdTrIf* trif;  /* 0x0C */
	s32 ibufno;     /* 0x10 (input buffer number) */
	s32 obufno[3];  /* 0x14 (output buffer numbers) */
	s32 unk20;      /* 0x20 */
	u8 unk24[0x20]; /* 0x24 */
} SftrnObj;

/* Buffer state (partial), 0x74 bytes. */
typedef struct SftrnBuf {
	s32 itrno;     /* 0x00 (transfer writing the buffer) */
	s32 otrno;     /* 0x04 (transfer reading the buffer) */
	u8 unk8[0x6C]; /* 0x08 */
} SftrnBuf;

/* Sofdec handle (partial). */
typedef struct SfdObj {
	u8 unk0[0xB44];
	s32 unkB44; /* 0x0B44 (cleared without video) */
	s32 unkB48; /* 0x0B48 (cleared without audio) */
	u8 unkB4C[0x118C - 0xB4C];
	SftrnBuf buf[SFTRN_BUF_NUM]; /* 0x118C */
	u8 unk152C[0x1AA0 - 0x152C];
	SftrnObj trn[SFTRN_NUM]; /* 0x1AA0 */
} SfdObj;

/* Transfer entry table, one interface per entry. */
typedef struct SftrnEntry {
	SfdTrIf* trif[SFTRN_ENTRY_NUM];
} SftrnEntry;

/* Creation parameters (partial). */
typedef struct SftrnCrePara {
	SfdTrIf** trtbl; /* 0x00 (interface of each transfer, NULL if absent) */
} SftrnCrePara;

s32 SFLIB_SetErr(SfdObj* sfd, s32 code);
s32 SFSET_SetCond(SfdObj* sfd, s32 cond, s32 val);

s32 SFTRN_Init(SftrnEntry* entry, SftrnEntry* src);
s32 SFTRN_Finish(SftrnEntry* entry);
s32 sftrn_CallTrEntry(SftrnEntry* entry, s32 no);
s32 SFTRN_InitHn(SfdObj* sfd, SftrnObj* trn, SftrnCrePara* cpara, void* arg3);
void sftrn_InitTrData(SftrnObj* trn, SfdTrIf* trif);
s32 sftrn_BuildAll(SfdObj* sfd, SfdTrIf** trtbl);
void sftrn_BuildSystem(SfdObj* sfd, SfdTrIf** trtbl);
void sftrn_BuildVideo(SfdObj* sfd, SfdTrIf** trtbl);
void sftrn_BuildAudio(SfdObj* sfd, SfdTrIf** trtbl);
void sftrn_BuildUsr(SfdObj* sfd, SfdTrIf** trtbl);
void sftrn_ConnTrnBuf0(SfdObj* sfd, s32 trno, s32 bufno);
void sftrn_ConnTrnBufV(SfdObj* sfd, s32 trno, s32 bufno);
void sftrn_ConnTrnBufA(SfdObj* sfd, s32 trno, s32 bufno);
void sftrn_ConnTrnBufU(SfdObj* sfd, s32 trno, s32 bufno);
void sftrn_ConnTrnBuf(SfdObj* sfd, s32 trno, s32 idx, s32 bufno);
void sftrn_ConnBufTrn(SfdObj* sfd, s32 bufno, s32 trno);
s32 SFTRN_CallTrSetup(SfdObj* sfd, s32 no);
s32 SFTRN_CallTrtTrif(SfdObj* sfd, s32 trno, s32 no, s32 arg1, s32 arg2);
void SFTRN_SetPrepFlg(SfdObj* sfd, s32 trno, s32 flg);
s32 SFTRN_GetPrepFlg(SfdObj* sfd, s32 trno);
void SFTRN_SetTermFlg(SfdObj* sfd, s32 trno, s32 flg);
s32 SFTRN_GetTermFlg(SfdObj* sfd, s32 trno);
s32 SFTRN_IsSetup(SfdObj* sfd, s32 trno);

s32 SFTRN_Init(SftrnEntry* entry, SftrnEntry* src)
{
	*entry = *src;
	return sftrn_CallTrEntry(src, 0);
}

s32 SFTRN_Finish(SftrnEntry* entry)
{
	return sftrn_CallTrEntry(entry, 1);
}

s32 sftrn_CallTrEntry(SftrnEntry* entry, s32 no)
{
	s32 ret;
	s32 i;

	ret = 0;
	for (i = 0; i < SFTRN_ENTRY_NUM; i++) {
		if (entry->trif[i] == NULL) {
			break;
		}
		ret = entry->trif[i]->fn[no](NULL, 0, 0, 0);
		if (ret != 0) {
			break;
		}
	}
	return ret;
}

s32 SFTRN_InitHn(SfdObj* sfd, SftrnObj* trn, SftrnCrePara* cpara, void* arg3)
{
	SfdTrIf** trtbl;
	s32 i;

	trtbl = cpara->trtbl;
	for (i = 0; i < SFTRN_NUM; i++) {
		trn[i].obj = NULL;
		sftrn_InitTrData(&trn[i], trtbl[i]);
	}
	if (sftrn_BuildAll(sfd, trtbl) != 0) {
		return SFLIB_SetErr(sfd, SFTRN_ERR_BUILD);
	}
	return 0;
}

void sftrn_InitTrData(SftrnObj* trn, SfdTrIf* trif)
{
	trn->termflg   = 0;
	trn->prepflg   = 0;
	trn->trif      = trif;
	trn->ibufno    = SFTRN_BUF_NUM;
	trn->obufno[0] = SFTRN_BUF_NUM;
	trn->obufno[1] = SFTRN_BUF_NUM;
	trn->obufno[2] = SFTRN_BUF_NUM;
	trn->unk20     = -1;
}

s32 sftrn_BuildAll(SfdObj* sfd, SfdTrIf** trtbl)
{
	if (trtbl[SFTRN_SD] != NULL) {
		sftrn_ConnTrnBuf0(sfd, SFTRN_IN, 0);
		sftrn_BuildSystem(sfd, trtbl);
	} else if (trtbl[SFTRN_VD] != NULL) {
		sftrn_ConnTrnBuf0(sfd, SFTRN_IN, 1);
		sftrn_BuildVideo(sfd, trtbl);
		SFSET_SetCond(sfd, SFTRN_COND_AUDIO, 0);
		sfd->unkB48 = 0;
	} else if (trtbl[SFTRN_AD] != NULL) {
		sftrn_ConnTrnBuf0(sfd, SFTRN_IN, 2);
		sftrn_BuildAudio(sfd, trtbl);
		SFSET_SetCond(sfd, SFTRN_COND_VIDEO, 0);
		sfd->unkB44 = 0;
	} else if (trtbl[SFTRN_UO] != NULL) {
		sftrn_ConnTrnBuf0(sfd, SFTRN_IN, 7);
		sftrn_BuildUsr(sfd, trtbl);
		SFSET_SetCond(sfd, SFTRN_COND_AUDIO, 0);
		SFSET_SetCond(sfd, SFTRN_COND_VIDEO, 0);
		sfd->unkB48 = 0;
		sfd->unkB44 = 0;
	} else {
		return -1;
	}
	return 0;
}

void sftrn_BuildSystem(SfdObj* sfd, SfdTrIf** trtbl)
{
	sftrn_ConnBufTrn(sfd, 0, SFTRN_SD);
	if (trtbl[SFTRN_VD] != NULL) {
		sftrn_ConnTrnBufV(sfd, SFTRN_SD, 1);
		sftrn_BuildVideo(sfd, trtbl);
	} else {
		SFSET_SetCond(sfd, SFTRN_COND_VIDEO, 0);
		sfd->unkB44 = 0;
	}
	if (trtbl[SFTRN_AD] != NULL) {
		sftrn_ConnTrnBufA(sfd, SFTRN_SD, 2);
		sftrn_BuildAudio(sfd, trtbl);
	} else {
		SFSET_SetCond(sfd, SFTRN_COND_AUDIO, 0);
		sfd->unkB48 = 0;
	}
	if (trtbl[SFTRN_UO] != NULL) {
		sftrn_ConnTrnBufU(sfd, SFTRN_SD, 7);
		sftrn_BuildUsr(sfd, trtbl);
	}
}

void sftrn_BuildVideo(SfdObj* sfd, SfdTrIf** trtbl)
{
	sftrn_ConnBufTrn(sfd, 1, SFTRN_VD);
	sftrn_ConnTrnBuf0(sfd, SFTRN_VD, 3);
	if (trtbl[SFTRN_V4] != NULL) {
		sftrn_ConnBufTrn(sfd, 3, SFTRN_V4);
		sftrn_ConnTrnBuf0(sfd, SFTRN_V4, 5);
		sftrn_ConnBufTrn(sfd, 5, SFTRN_VO);
	} else {
		sftrn_ConnBufTrn(sfd, 3, SFTRN_VO);
	}
}

void sftrn_BuildAudio(SfdObj* sfd, SfdTrIf** trtbl)
{
	sftrn_ConnBufTrn(sfd, 2, SFTRN_AD);
	sftrn_ConnTrnBuf0(sfd, SFTRN_AD, 4);
	if (trtbl[SFTRN_A5] != NULL) {
		sftrn_ConnBufTrn(sfd, 4, SFTRN_A5);
		sftrn_ConnTrnBuf0(sfd, SFTRN_A5, 6);
		sftrn_ConnBufTrn(sfd, 6, SFTRN_AO);
	} else {
		sftrn_ConnBufTrn(sfd, 4, SFTRN_AO);
	}
}

void sftrn_BuildUsr(SfdObj* sfd, SfdTrIf** trtbl)
{
	sftrn_ConnBufTrn(sfd, 7, SFTRN_UO);
}

void sftrn_ConnTrnBuf0(SfdObj* sfd, s32 trno, s32 bufno)
{
	sftrn_ConnTrnBuf(sfd, trno, 0, bufno);
}

void sftrn_ConnTrnBufV(SfdObj* sfd, s32 trno, s32 bufno)
{
	sftrn_ConnTrnBuf(sfd, trno, 0, bufno);
}

void sftrn_ConnTrnBufA(SfdObj* sfd, s32 trno, s32 bufno)
{
	sftrn_ConnTrnBuf(sfd, trno, 1, bufno);
}

void sftrn_ConnTrnBufU(SfdObj* sfd, s32 trno, s32 bufno)
{
	sftrn_ConnTrnBuf(sfd, trno, 2, bufno);
}

void sftrn_ConnTrnBuf(SfdObj* sfd, s32 trno, s32 idx, s32 bufno)
{
	sfd->trn[trno].obufno[idx] = bufno;
	sfd->buf[bufno].itrno      = trno;
}

void sftrn_ConnBufTrn(SfdObj* sfd, s32 bufno, s32 trno)
{
	sfd->buf[bufno].otrno = trno;
	sfd->trn[trno].ibufno = bufno;
}

s32 SFTRN_CallTrSetup(SfdObj* sfd, s32 no)
{
	s32 ret;
	s32 i;
	SftrnObj* trn;

	ret = 0;
	trn = sfd->trn;
	for (i = 0; i < SFTRN_NUM; i++, trn++) {
		if (trn->trif != NULL) {
			ret = trn->trif->fn[no](sfd, 0, 0, 0);
			if (ret != 0) {
				break;
			}
		}
	}
	return ret;
}

s32 SFTRN_CallTrtTrif(SfdObj* sfd, s32 trno, s32 no, s32 arg1, s32 arg2)
{
	SfdTrIf* trif;

	trif = sfd->trn[trno].trif;
	if (trif == NULL) {
		return 0;
	}
	return trif->fn[no](sfd, arg1, arg2, 0);
}

void SFTRN_SetPrepFlg(SfdObj* sfd, s32 trno, s32 flg)
{
	sfd->trn[trno].prepflg = flg;
}

s32 SFTRN_GetPrepFlg(SfdObj* sfd, s32 trno)
{
	return sfd->trn[trno].prepflg;
}

void SFTRN_SetTermFlg(SfdObj* sfd, s32 trno, s32 flg)
{
	sfd->trn[trno].termflg = flg;
}

s32 SFTRN_GetTermFlg(SfdObj* sfd, s32 trno)
{
	return sfd->trn[trno].termflg;
}

s32 SFTRN_IsSetup(SfdObj* sfd, s32 trno)
{
	return sfd->trn[trno].trif != NULL;
}
