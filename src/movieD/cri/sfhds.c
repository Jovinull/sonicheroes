/*
 * CRI Sofdec file header analysis (SFHDS) for movieD.
 *
 * SFHDS finds the Sofdec header at the start of a stream, keeps a copy of it
 * in the handle and decodes it through the SFH library into the handle's
 * header record (tool version, byte rate, pack layout, element counts, stream
 * ids and the audio and video element information). The SFHDS_* and sfhds_*
 * function names are CORROBORATED by the PS2 build symbols and relocations;
 * the PS2 build calls sfhds_CallN, sfhds_CallS and sfhds_AnlyUsedStmid where
 * this build inlines them. The layouts are partial views; field names are
 * inferred from the SFH function that fills them.
 *
 * Status: 25 of 26 functions match. SFHDS_SetHdr differs only in the saved
 * registers of the packet pointer and the result pointer (r28 and r30 are
 * swapped).
 */
#include "types.h"

/* Size of the header copy kept in the handle. */
#define SFHDS_HDR_MAX 0x800

/* Stream id of private stream 2 packets, which carry the Sofdec header. */
#define SFHDS_PRIVATE2_ID 0x1BF

/* Size of a pack header before the private stream 2 packet. */
#define SFHDS_PACK_HDR_SIZE 0xC

/* Number of SFH handles. */
#define SFHDS_SFH_NUM 0x20

/* Muxer tool version below which the byte rate is stored negated. */
#define SFHDS_VER_BYTERATE 110

typedef void* SfhHn;

typedef s32 (*SfhdsAnlyN)(SfhHn sfh, s32* val);
typedef s32 (*SfhdsAnlyS)(SfhHn sfh, u8 stmid, s32* val);

/* System information of the header, 0x1C bytes. */
typedef struct SfhdsSys {
	s32 nelem;     /* 0x00 */
	s32 naud;      /* 0x04 */
	s32 nvid;      /* 0x08 */
	s32 nprv;      /* 0x0C */
	s32 maxlenaud; /* 0x10 (maximum play length of the audio) */
	s32 maxlenvid; /* 0x14 (maximum play length of the video) */
	s32 maxfrm;    /* 0x18 (maximum number of frames) */
} SfhdsSys;

/* Audio element information of the header, 0x10 bytes. */
typedef struct SfhdsAud {
	s32 codec; /* 0x00 */
	s32 layer; /* 0x04 */
	s32 nch;   /* 0x08 */
	s32 sfreq; /* 0x0C */
} SfhdsAud;

/* Video element information of the header, 0x34 bytes. */
typedef struct SfhdsVid {
	s32 codec;     /* 0x00 */
	s32 bitrate;   /* 0x04 */
	s32 width;     /* 0x08 */
	s32 height;    /* 0x0C */
	s32 picrate;   /* 0x10 */
	s32 ftrvalid;  /* 0x14 (footer information present) */
	s32 coltype;   /* 0x18 */
	s32 pictype;   /* 0x1C */
	s32 fixflg;    /* 0x20 */
	s32 shcfixflg; /* 0x24 */
	s32 expand;    /* 0x28 */
	s32 gopn;      /* 0x2C */
	s32 gopm;      /* 0x30 */
} SfhdsVid;

/* Sofdec file header record, 0x894 bytes. */
typedef struct SfhdsFhd {
	s32 valid;             /* 0x000 (header analysed) */
	s32 vermajor;          /* 0x004 (muxer tool version) */
	s32 verminor;          /* 0x008 */
	s32 byterate;          /* 0x00C */
	s32 hdrsiz;            /* 0x010 */
	s32 packtype;          /* 0x014 */
	s32 pketsizlen;        /* 0x018 */
	s32 packsiz;           /* 0x01C */
	SfhdsSys sys;          /* 0x020 */
	s32 prv1id;            /* 0x03C (private stream 1 present) */
	s32 prv2id;            /* 0x040 (private stream 2 present) */
	s32 audid;             /* 0x044 (first audio stream id) */
	s32 vidid;             /* 0x048 (first video stream id) */
	SfhdsAud aud;          /* 0x04C */
	SfhdsVid vid;          /* 0x05C */
	s32 len;               /* 0x090 */
	u8 hdr[SFHDS_HDR_MAX]; /* 0x094 */
} SfhdsFhd;

/* Seek information of a stream (partial, see sfsee.c). */
typedef struct SfhdsSeeInf {
	u8 unk0[0xC];
	SfhdsFhd fhd; /* 0x00C (header of the first file) */
} SfhdsSeeInf;

/* Sofdec handle (partial). */
typedef struct SfdObj {
	u8 unk0[0x78];
	SfhdsFhd fhd; /* 0x0078 */
	u8 unk90C[0x930 - 0x90C];
	s32 mvnaud; /* 0x0930 (movie information) */
	s32 mvnvid; /* 0x0934 */
	s32 mvnprv; /* 0x0938 */
	u8 unk93C[0x2908 - 0x93C];
	SfhdsSeeInf* seeinf; /* 0x2908 */
} SfdObj;

void MEM_Copy(void* dst, const void* src, s32 n);
void SFH_Init(s32 nhn, void* work);
void SFH_Finish(void);
SfhHn SFH_Create(void* hdr, s32 len);
void SFH_Destroy(SfhHn sfh);
s32 SFH_IsSfdHeader(SfhHn sfh, s32* sfd);
s32 SFH_AnlyHdrToolVer(SfhHn sfh, s32* major, s32* minor);
s32 SFH_AnlyByteRate(SfhHn sfh, s32* byterate);
s32 SFH_AnlyHdrSiz(SfhHn sfh, s32* val);
s32 SFH_AnlyPackType(SfhHn sfh, s32* val);
s32 SFH_AnlyPketSizLen(SfhHn sfh, s32* val);
s32 SFH_AnlyPackSiz(SfhHn sfh, s32* val);
s32 SFH_AnlyNumElemTot(SfhHn sfh, s32* val);
s32 SFH_AnlyNumElemAud(SfhHn sfh, s32* val);
s32 SFH_AnlyNumElemVid(SfhHn sfh, s32* val);
s32 SFH_AnlyNumElemPrv(SfhHn sfh, s32* val);
s32 SFH_AnlyMaxPlyLenAud(SfhHn sfh, s32* val);
s32 SFH_AnlyMaxPlyLenVid(SfhHn sfh, s32* val);
s32 SFH_AnlyMaxFrmNum(SfhHn sfh, s32* val);
s32 SFH_IsExistStmId(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_AnlyElemCodecAud(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_AnlyElemLayer(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_AnlyElemChNum(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_AnlyElemSmpHz(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_AnlyElemCodecVid(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_AnlyElemBitRate(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_AnlyElemPicSz(SfhHn sfh, u8 stmid, s32* width, s32* height);
s32 SFH_AnlyElemPicRate(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_IsEffFtrInf(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_AnlyFtrColType(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_AnlyFtrPicType(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_AnlyFtrFixFlg(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_AnlyFtrShcFixFlg(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_AnlyFtrExpand(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_AnlyFtrGopN(SfhHn sfh, u8 stmid, s32* val);
s32 SFH_AnlyFtrGopM(SfhHn sfh, u8 stmid, s32* val);
s32 SFMPS_GetConcatCnt(SfdObj* sfd);

void SFHDS_Init(void);
void SFHDS_Finish(void);
void SFHDS_InitFhd(SfhdsFhd* fhd);
void SFHDS_FinishFhd(SfhdsFhd* fhd);
s32 SFHDS_SetHdr(SfdObj* sfd, s32 pketlen, u8* data, s32 size, s32* set);
s32 sfhds_IsPrvate2PketStart(u8* data);
s32 sfhds_ReadLong(u8* data);
s32 SFHDS_IsSfdHeader(u8* hdr, s32 len);
s32 sfhds_SetHdrRaw(SfdObj* sfd, u8* hdr, s32 len);
void sfhds_SetHdrSeek(SfdObj* sfd);
void sfhds_CopyFhd(SfhdsFhd* dst, SfhdsFhd* src);
void SFHDS_ReprocessHdr(SfdObj* sfd);
SfhdsFhd* sfhds_GetHd(SfdObj* sfd);
void SFHDS_ProcessHdr(SfhdsFhd* fhd);
void sfhds_DoProcessHdr(SfhHn sfh, SfhdsFhd* fhd);
void sfhds_AnlyHead(SfhHn sfh, SfhdsFhd* fhd);
void sfhds_AnlySys(SfhHn sfh, SfhdsSys* sys);
s32 sfhds_AnlyUsedStmid(SfhHn sfh, s32 first, s32 last);
void sfhds_AnlyAudio(SfhHn sfh, s32 stmid, SfhdsAud* aud);
void sfhds_AnlyVideo(SfhHn sfh, s32 stmid, SfhdsVid* vid);
s32 sfhds_CallN(SfhHn sfh, SfhdsAnlyN func);
s32 sfhds_CallS(SfhHn sfh, s32 stmid, SfhdsAnlyS func);
void sfhds_SetMvInf(SfdObj* sfd);
s32 SFHDS_GetPketLenField(SfdObj* sfd);
s32 SFHDS_GetMuxVerNum(SfdObj* sfd);
s32 SFHDS_GetColType(SfdObj* sfd);

/* Work area of the SFH handles; name UNKNOWN (static in the PS2 build). */
static u8 sfhds_sfhwork[0x208];

void SFHDS_Init(void)
{
	SFH_Init(SFHDS_SFH_NUM, sfhds_sfhwork);
}

void SFHDS_Finish(void)
{
	SFH_Finish();
}

void SFHDS_InitFhd(SfhdsFhd* fhd)
{
	fhd->valid    = 0;
	fhd->vermajor = 0;
	fhd->verminor = 0;
	fhd->byterate = 0;
	fhd->len      = 0;
}

void SFHDS_FinishFhd(SfhdsFhd* fhd)
{
	fhd->valid    = 0;
	fhd->byterate = 0;
	fhd->len      = 0;
}

s32 SFHDS_SetHdr(SfdObj* sfd, s32 pketlen, u8* data, s32 size, s32* set)
{
	u8* pket;
	s32 len;

	*set = 0;
	if (pketlen != 2) {
		return 0;
	}
	pket = data - 6;
	len  = size + 6;
	if (sfhds_IsPrvate2PketStart(pket) == 0) {
		pket -= 2;
		len += 2;
		if (sfhds_IsPrvate2PketStart(pket) == 0) {
			return 0;
		}
	}
	if (SFHDS_IsSfdHeader(pket - SFHDS_PACK_HDR_SIZE, len + SFHDS_PACK_HDR_SIZE) == 0) {
		return 0;
	}
	*set = sfhds_SetHdrRaw(sfd, pket - SFHDS_PACK_HDR_SIZE, len + SFHDS_PACK_HDR_SIZE);
	return 1;
}

s32 sfhds_IsPrvate2PketStart(u8* data)
{
	return sfhds_ReadLong(data) == SFHDS_PRIVATE2_ID;
}

s32 sfhds_ReadLong(u8* data)
{
	s32 v;

	v = (data[0] << 8) | data[1];
	v <<= 8;
	v |= data[2];
	v <<= 8;
	v |= data[3];
	return v;
}

s32 SFHDS_IsSfdHeader(u8* hdr, s32 len)
{
	SfhHn sfh;
	s32 sfd;

	sfh = SFH_Create(hdr, len);
	if (sfh == NULL) {
		return 0;
	}
	if (SFH_IsSfdHeader(sfh, &sfd) == 0) {
		sfd = 0;
	}
	SFH_Destroy(sfh);
	return sfd;
}

s32 sfhds_SetHdrRaw(SfdObj* sfd, u8* hdr, s32 len)
{
	s32 n;

	if (sfd->fhd.valid != 0) {
		return 0;
	}
	n = SFHDS_HDR_MAX;
	if (len < SFHDS_HDR_MAX) {
		n = len;
	}
	MEM_Copy(sfd->fhd.hdr, hdr, n);
	sfd->fhd.len = n;
	SFHDS_ProcessHdr(&sfd->fhd);
	sfhds_SetMvInf(sfd);
	sfhds_SetHdrSeek(sfd);
	return 1;
}

void sfhds_SetHdrSeek(SfdObj* sfd)
{
	SfhdsFhd* hd;

	hd = sfhds_GetHd(sfd);
	if (hd != NULL) {
		sfhds_CopyFhd(hd, &sfd->fhd);
	}
}

void sfhds_CopyFhd(SfhdsFhd* dst, SfhdsFhd* src)
{
	*dst = *src;
}

void SFHDS_ReprocessHdr(SfdObj* sfd)
{
	SfhdsFhd* hd;

	hd = sfhds_GetHd(sfd);
	if (hd != NULL) {
		sfhds_CopyFhd(&sfd->fhd, hd);
		SFHDS_ProcessHdr(&sfd->fhd);
		sfhds_SetMvInf(sfd);
	}
}

SfhdsFhd* sfhds_GetHd(SfdObj* sfd)
{
	if (sfd->seeinf == NULL) {
		return NULL;
	}
	if (SFMPS_GetConcatCnt(sfd) > 0) {
		return NULL;
	}
	return &sfd->seeinf->fhd;
}

void SFHDS_ProcessHdr(SfhdsFhd* fhd)
{
	SfhHn sfh;

	sfh = SFH_Create(fhd->hdr, fhd->len);
	if (sfh != NULL) {
		sfhds_DoProcessHdr(sfh, fhd);
		SFH_Destroy(sfh);
	}
}

void sfhds_DoProcessHdr(SfhHn sfh, SfhdsFhd* fhd)
{
	s32 sfd;
	s32 byterate;
	s32 major;
	s32 minor;
	s32 ver;

	if (SFH_IsSfdHeader(sfh, &sfd) == 0) {
		sfd = 0;
	}
	if (sfd == 0) {
		return;
	}
	if (SFH_AnlyHdrToolVer(sfh, &major, &minor) == 0) {
		major = 0;
		minor = 0;
	}
	fhd->vermajor = major;
	fhd->verminor = minor;
	ver           = fhd->vermajor * 100 + fhd->verminor;
	if (SFH_AnlyByteRate(sfh, &byterate) == 0) {
		byterate = 0;
	}
	if (ver < SFHDS_VER_BYTERATE) {
		byterate = -byterate;
	}
	fhd->byterate = byterate;
	sfhds_AnlyHead(sfh, fhd);
	sfhds_AnlySys(sfh, &fhd->sys);
	fhd->prv1id = sfhds_AnlyUsedStmid(sfh, 0xBD, 0xBD);
	fhd->prv2id = sfhds_AnlyUsedStmid(sfh, 0xBF, 0xBF);
	fhd->audid  = sfhds_AnlyUsedStmid(sfh, 0xC0, 0xDF);
	fhd->vidid  = sfhds_AnlyUsedStmid(sfh, 0xE0, 0xEF);
	sfhds_AnlyAudio(sfh, fhd->audid, &fhd->aud);
	sfhds_AnlyVideo(sfh, fhd->vidid, &fhd->vid);
	fhd->valid = 1;
}

void sfhds_AnlyHead(SfhHn sfh, SfhdsFhd* fhd)
{
	fhd->hdrsiz     = sfhds_CallN(sfh, SFH_AnlyHdrSiz);
	fhd->packtype   = sfhds_CallN(sfh, SFH_AnlyPackType);
	fhd->pketsizlen = sfhds_CallN(sfh, SFH_AnlyPketSizLen);
	if (fhd->pketsizlen == -1) {
		fhd->pketsizlen = 2;
	}
	fhd->packsiz = sfhds_CallN(sfh, SFH_AnlyPackSiz);
}

void sfhds_AnlySys(SfhHn sfh, SfhdsSys* sys)
{
	sys->nelem     = sfhds_CallN(sfh, SFH_AnlyNumElemTot);
	sys->naud      = sfhds_CallN(sfh, SFH_AnlyNumElemAud);
	sys->nvid      = sfhds_CallN(sfh, SFH_AnlyNumElemVid);
	sys->nprv      = sfhds_CallN(sfh, SFH_AnlyNumElemPrv);
	sys->maxlenaud = sfhds_CallN(sfh, SFH_AnlyMaxPlyLenAud);
	sys->maxlenvid = sfhds_CallN(sfh, SFH_AnlyMaxPlyLenVid);
	sys->maxfrm    = sfhds_CallN(sfh, SFH_AnlyMaxFrmNum);
}

s32 sfhds_AnlyUsedStmid(SfhHn sfh, s32 first, s32 last)
{
	s32 stmid;
	s32 exist;

	for (stmid = first; stmid <= last; stmid++) {
		if (SFH_IsExistStmId(sfh, stmid, &exist) != 0 && exist != 0) {
			return stmid;
		}
	}
	return 0;
}

void sfhds_AnlyAudio(SfhHn sfh, s32 stmid, SfhdsAud* aud)
{
	if (stmid == 0) {
		return;
	}
	aud->codec = sfhds_CallS(sfh, stmid, SFH_AnlyElemCodecAud);
	aud->layer = sfhds_CallS(sfh, stmid, SFH_AnlyElemLayer);
	aud->nch   = sfhds_CallS(sfh, stmid, SFH_AnlyElemChNum);
	aud->sfreq = sfhds_CallS(sfh, stmid, SFH_AnlyElemSmpHz);
}

void sfhds_AnlyVideo(SfhHn sfh, s32 stmid, SfhdsVid* vid)
{
	s32 ftr;

	vid->codec   = sfhds_CallS(sfh, stmid, SFH_AnlyElemCodecVid);
	vid->bitrate = sfhds_CallS(sfh, stmid, SFH_AnlyElemBitRate);
	if (SFH_AnlyElemPicSz(sfh, stmid, &vid->width, &vid->height) == 0) {
		vid->width  = -1;
		vid->height = -1;
	}
	vid->picrate = sfhds_CallS(sfh, stmid, SFH_AnlyElemPicRate);
	if (SFH_IsEffFtrInf(sfh, stmid, &ftr) == 0) {
		ftr = 0;
	}
	vid->ftrvalid = ftr != 0;
	if (ftr == 0) {
		return;
	}
	vid->coltype   = sfhds_CallS(sfh, stmid, SFH_AnlyFtrColType);
	vid->pictype   = sfhds_CallS(sfh, stmid, SFH_AnlyFtrPicType);
	vid->fixflg    = sfhds_CallS(sfh, stmid, SFH_AnlyFtrFixFlg);
	vid->shcfixflg = sfhds_CallS(sfh, stmid, SFH_AnlyFtrShcFixFlg);
	vid->expand    = sfhds_CallS(sfh, stmid, SFH_AnlyFtrExpand);
	vid->gopn      = sfhds_CallS(sfh, stmid, SFH_AnlyFtrGopN);
	vid->gopm      = sfhds_CallS(sfh, stmid, SFH_AnlyFtrGopM);
}

s32 sfhds_CallN(SfhHn sfh, SfhdsAnlyN func)
{
	s32 val;

	if (func(sfh, &val) == 0) {
		return -1;
	}
	return val;
}

s32 sfhds_CallS(SfhHn sfh, s32 stmid, SfhdsAnlyS func)
{
	s32 val;

	if (func(sfh, stmid, &val) == 0) {
		return -1;
	}
	return val;
}

void sfhds_SetMvInf(SfdObj* sfd)
{
	sfd->mvnaud = sfd->fhd.sys.naud;
	sfd->mvnvid = sfd->fhd.sys.nvid;
	sfd->mvnprv = sfd->fhd.sys.nprv;
}

s32 SFHDS_GetPketLenField(SfdObj* sfd)
{
	return 2;
}

s32 SFHDS_GetMuxVerNum(SfdObj* sfd)
{
	if (sfd->fhd.valid != 0) {
		return sfd->fhd.vermajor * 100 + sfd->fhd.verminor;
	}
	return 0;
}

s32 SFHDS_GetColType(SfdObj* sfd)
{
	SfhdsFhd* fhd;
	SfhdsVid* vid;

	fhd = &sfd->fhd;
	vid = &fhd->vid;
	if (fhd->valid == 0) {
		return -1;
	}
	if (vid->ftrvalid != 0) {
		return vid->coltype;
	}
	return -1;
}
