#include "types.h"
#include "MSL_C/string.h"

/*
 * CRI SFH: the Sofdec stream header (the first 0x800 bytes of an SFD file)
 * parser. .text 0x4C828--0x4FC4C, .rodata 0x15D0--0x1628, .data
 * 0x24388--0x243D0, .bss 0x1B820--0x1B838. The file name is a placeholder;
 * the original one is UNKNOWN.
 *
 * The 60 function names come from the PS2 build, which has the same 60
 * functions in the reverse order (CORROBORATED). The header and element
 * field names follow the SFH_Anly* function that reads each field; fields no
 * function reads are left unnamed. The multi-byte header fields are stored
 * little-endian and are swapped on read.
 *
 * Status: 52 of 60 functions are word-exact. Still different:
 * - the seven readers of a 32-bit little-endian field (SFH_AnlyHdrSiz,
 *   SFH_AnlyPackSiz, SFH_AnlyByteRate, SFH_AnlyMaxPlyLenAud/Vid,
 *   SFH_AnlyMaxFrmNum, SFH_AnlyElemSmpHz): retail stores the swapped value
 *   with rlwinm/rlwimi and stw, while every form of the swap tried here is
 *   recognized by the compiler and emitted as stwbrx (UNKNOWN source form);
 * - SFH_IsEffFtrInf: retail reloads sfh->ver in the inlined isEffectiveVer,
 *   this source reuses the first load.
 */

/* Stream-id classes returned by chkStmId. */
#define SFH_STM_AUD 0xC0
#define SFH_STM_VID 0xE0
#define SFH_STM_PRV 0xBD

#define SFH_MAX_ELEM 26

/* Header versions (major * 100 + minor) that change the layout. */
#define SFH_VER_107 107
#define SFH_VER_110 110
#define SFH_VER_210 210

#define SFH_SWAP32(x) ((((x) << 8) & 0xFF0000) | ((x) << 24) | (((x) >> 8) & 0xFF00) | ((x) >> 24))
#define SFH_SWAP16(x) ((u16)((((x) << 8) & 0xFF00) | (((x) >> 8) & 0xFF)))

/* The fields every elementary-stream entry starts with. */
typedef struct SfhElemCmn {
	char fname[0xC];   /* 0x00 */
	char timstmp[0xC]; /* 0x0C */
	u8 stmid;          /* 0x18 */
	u8 codec;          /* 0x19 */
} SfhElemCmn;

/* An audio entry (stream ids 0xC0..0xDF). */
typedef struct SfhElemAud {
	SfhElemCmn cmn; /* 0x00 */
	u8 layer;       /* 0x1A */
	u8 chnum;       /* 0x1B */
	u32 smphz;      /* 0x1C, little-endian */
} SfhElemAud;

/* A video entry (stream ids 0xE0..0xEF). */
typedef struct SfhElemVid {
	SfhElemCmn cmn; /* 0x00 */
	u16 bitrate;    /* 0x1A, little-endian */
	u8 picsz[3];    /* 0x1C, 12-bit width and height */
	u8 picrate;     /* 0x1F, MPEG frame_rate_code */
	u8 ftr;         /* 0x20, 1: the fields below are valid */
	u8 coltype;     /* 0x21 */
	u8 pictype;     /* 0x22 */
	u8 fixflg;      /* 0x23, bit 0 fix, bit 4 shc fix */
	u8 expand;      /* 0x24 */
	u8 gopn;        /* 0x25 */
	u8 gopm;        /* 0x26 */
	u8 fxtype;      /* 0x27 */
} SfhElemVid;

/* One elementary-stream entry of the header (0x40 bytes). */
typedef union SfhElemInf {
	SfhElemCmn cmn;
	SfhElemAud aud;
	SfhElemVid vid;
	u8 raw[0x40];
} SfhElemInf;

/* The stream header sector. */
typedef struct SfhHdr {
	u8 unk0[0x20];                 /* 0x000 */
	char sign[0x18];               /* 0x020, "SofdecStream" */
	u8 unk38[0x8];                 /* 0x038 */
	char fname[0xC];               /* 0x040 */
	char timstmp[0xC];             /* 0x04C */
	u8 unk58[0x8];                 /* 0x058 */
	char toolinf[0x20];            /* 0x060 */
	u32 hdrsiz;                    /* 0x080 */
	u8 packtype;                   /* 0x084 */
	u8 unk85[0x3];                 /* 0x085 */
	s16 pketsizlen;                /* 0x088 */
	u8 unk8A[0x2];                 /* 0x08A */
	u32 packsiz;                   /* 0x08C */
	u8 unk90[0x20];                /* 0x090 */
	u8 numelemtot;                 /* 0x0B0 */
	u8 numelemaud;                 /* 0x0B1 */
	u8 numelemvid;                 /* 0x0B2 */
	u8 numelemprv;                 /* 0x0B3 */
	u32 byterate;                  /* 0x0B4 */
	u32 maxplylenaud;              /* 0x0B8 */
	u32 maxplylenvid;              /* 0x0BC */
	u32 maxfrmnum;                 /* 0x0C0 */
	u8 unkC4[0x1C];                /* 0x0C4 */
	char comment[0x40];            /* 0x0E0 */
	u8 unk120[0x60];               /* 0x120 */
	SfhElemInf elem[SFH_MAX_ELEM]; /* 0x180 */
} SfhHdr;

/* A header handle (0x10 bytes). stat: 0 free, 1 created, 2 parsed, -1 bad. */
typedef struct SfhObj {
	s32 stat;    /* 0x00 */
	SfhHdr* hdr; /* 0x04 */
	u32 size;    /* 0x08 */
	s32 ver;     /* 0x0C */
} SfhObj;

typedef SfhObj* SfhHn;

/* The handle table. */
typedef struct SfhObjInf {
	s32 nobj;     /* 0x00 */
	s32 nused;    /* 0x04 */
	SfhObj* objs; /* 0x08 */
} SfhObjInf;

SfhElemInf* searchStmId(SfhHdr* hdr, u32 stmid);
SfhElemInf* getElemInfPtr(SfhHn sfh, u32 stmid);
s32 SFH_AnlyHdrToolInf(SfhHn sfh, char* toolinf);
s32 getToolVer(char* toolinf, s32* major, s32* minor);
char* convAsciiToDigit(char* str, s32* val);
s32 getPicRate(u32 code);
s32 isEnableAudFtr(u32 stmid, SfhElemInf* elem);
s32 isEnableVidFtr(u32 stmid, SfhElemInf* elem);
u32 chkStmId(u32 stmid);
void clearObjInf(SfhObjInf* inf);
void initObjInf(SfhObjInf* inf, s32 nobj, SfhObj* objs);
void initSfhObj(SfhObj* obj);
void setHnCreate(SfhObj* obj, SfhHdr* hdr, u32 size);
void initLibWork(s32 nobj, SfhObj* objs);
s32 isFreeObj(SfhObj* obj);
s32 isEffectiveVer(SfhObj* obj);
s32 isEffectiveObj(SfhObj* obj);

/* Library work; defined in the reverse of their .bss order. */
static const char* sfh_sbver;
static SfhObjInf sfh_objinf;
static s32 sfh_initcnt;

/* Unreferenced version strings (PS2 local symbols ver_str and cpy_str). */
static const char ver_str[] = " SFH Version 1.14"
                              "SFH_VER_DATE";
static const char cpy_str[] = "Copyright (c) 1999-2003 CRI-MW";

const char SFH_sbver_str[] = "\nCRI SFH/GC Ver.1.14 Build:May  9 2003 15:19:31\n";

const char* SFH_GetSbverStr(void)
{
	return SFH_sbver_str;
}

s32 SFH_CheckStructSiz(s32 siz)
{
	return siz == 2;
}

void SFH_Init(s32 nobj, SfhObj* objs)
{
	if (sfh_initcnt > 0) {
		return;
	}
	sfh_initcnt++;
	sfh_sbver = SFH_sbver_str;
	initLibWork(nobj, objs);
	initObjInf(&sfh_objinf, nobj, objs);
}

void SFH_Finish(void)
{
	sfh_initcnt--;
	if (sfh_initcnt <= 0) {
		clearObjInf(&sfh_objinf);
	}
}

SfhHn SFH_Create(SfhHdr* hdr, u32 size)
{
	SfhObj* obj;
	SfhObj* p;
	s32 i;
	s32 nobj;
	nobj = sfh_objinf.nobj;
	obj  = NULL;
	p    = sfh_objinf.objs;
	if (sfh_objinf.nused >= nobj) {
		return NULL;
	}
	for (i = 0; i < nobj; i++) {
		obj = &p[i];
		if (isFreeObj(obj)) {
			break;
		}
	}
	setHnCreate(obj, hdr, size);
	sfh_objinf.nused++;
	return obj;
}

void SFH_Destroy(SfhHn sfh)
{
	initSfhObj(sfh);
	sfh_objinf.nused--;
}

void clearObjInf(SfhObjInf* inf)
{
	inf->nobj  = 0;
	inf->nused = 0;
	inf->objs  = NULL;
}

void initObjInf(SfhObjInf* inf, s32 nobj, SfhObj* objs)
{
	inf->nobj  = nobj;
	inf->nused = 0;
	inf->objs  = objs;
}

void initSfhObj(SfhObj* obj)
{
	obj->stat = 0;
	obj->hdr  = NULL;
	obj->size = 0;
	obj->ver  = 0;
}

void setHnCreate(SfhObj* obj, SfhHdr* hdr, u32 size)
{
	obj->stat = 1;
	obj->hdr  = hdr;
	obj->size = size;
}

void initLibWork(s32 nobj, SfhObj* objs)
{
	s32 i;

	for (i = 0; i < nobj; i++) {
		initSfhObj(&objs[i]);
	}
}

s32 isFreeObj(SfhObj* obj)
{
	if (obj->stat == 0) {
		return 1;
	}
	return 0;
}

s32 isEffectiveVer(SfhObj* obj)
{
	if (isEffectiveObj(obj) == 0) {
		return 0;
	}
	if ((obj->ver == SFH_VER_107 || obj->ver >= SFH_VER_110) == 0) {
		return 0;
	}
	return 1;
}

s32 isEffectiveObj(SfhObj* obj)
{
	switch (obj->stat) {
		case -1:
		case 0:
		case 1:
			return 0;
		default:
			return 1;
	}
}

s32 SFH_IsSfdHeader(SfhHn sfh, s32* is_sfd)
{
	char* sign;
	s32 major;
	s32 minor;

	*is_sfd = 0;
	sign    = sfh->hdr->sign;
	if (isFreeObj(sfh) == 1) {
		return 0;
	}
	if (sfh->size < 0x800) {
		sfh->stat = -1;
		return 0;
	}
	if (memcmp(sign, "SofdecStream            ", 0x18) != 0) {
		sfh->stat = -1;
		return 0;
	}
	sfh->stat = 2;
	if (SFH_AnlyHdrToolVer(sfh, &major, &minor) == 0) {
		return 0;
	}
	sfh->ver = major * 100 + minor;
	*is_sfd  = 1;
	return 1;
}

s32 SFH_IsExistStmId(SfhHn sfh, u8 stmid, s32* exist)
{
	SfhHdr* hdr;
	SfhElemInf* elem;

	*exist = 0;
	hdr    = sfh->hdr;
	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	elem = searchStmId(hdr, stmid);
	if (elem != NULL) {
		*exist = 1;
	} else {
		*exist = 0;
	}
	return 1;
}

s32 SFH_IsEffFtrInf(SfhHn sfh, u8 stmid, s32* eff)
{
	SfhElemInf* elem;

	if (sfh->ver < SFH_VER_110) {
		return 0;
	}
	switch (chkStmId(stmid)) {
		case SFH_STM_AUD:
			elem = getElemInfPtr(sfh, stmid);
			if (elem == NULL) {
				return 0;
			}
			*eff = isEnableAudFtr(stmid, elem);
			break;
		case SFH_STM_VID:
			elem = getElemInfPtr(sfh, stmid);
			if (elem == NULL) {
				return 0;
			}
			*eff = isEnableVidFtr(stmid, elem);
			break;
		default:
			return 0;
	}
	return 1;
}

SfhElemInf* searchStmId(SfhHdr* hdr, u32 stmid)
{
	s32 i;
	SfhElemInf* elem;
	SfhElemInf* ret;

	ret = NULL;
	for (i = 0; i < SFH_MAX_ELEM; i++) {
		elem = &hdr->elem[i];
		if (elem->cmn.stmid == stmid) {
			ret = elem;
			break;
		}
	}
	return ret;
}

s32 SFH_AnlySfdFname(SfhHn sfh, char* fname)
{
	char* src = sfh->hdr->fname;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	memset(fname, 0, sizeof(sfh->hdr->fname) + 1);
	memcpy(fname, src, sizeof(sfh->hdr->fname));
	return 1;
}

s32 SFH_AnlySfdTimStmp(SfhHn sfh, char* timstmp)
{
	SfhHdr* hdr = sfh->hdr;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	memset(timstmp, 0, sizeof(hdr->timstmp) + 1);
	memcpy(timstmp, hdr->timstmp, sizeof(hdr->timstmp));
	return 1;
}

s32 SFH_AnlyHdrToolInf(SfhHn sfh, char* toolinf)
{
	char* src = sfh->hdr->toolinf;

	if (isEffectiveObj(sfh) == 0) {
		return 0;
	}
	memset(toolinf, 0, sizeof(sfh->hdr->toolinf) + 1);
	memcpy(toolinf, src, sizeof(sfh->hdr->toolinf));
	return 1;
}

s32 SFH_AnlyHdrToolVer(SfhHn sfh, s32* major, s32* minor)
{
	char toolinf[0x21];

	if (SFH_AnlyHdrToolInf(sfh, toolinf) == 0) {
		return 0;
	}
	if (getToolVer(toolinf, major, minor) == 0) {
		return 0;
	}
	return 1;
}

s32 SFH_AnalyHdrComment(SfhHn sfh, char* comment)
{
	char* src = sfh->hdr->comment;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	memset(comment, 0, sizeof(sfh->hdr->comment) + 1);
	memcpy(comment, src, sizeof(sfh->hdr->comment));
	return 1;
}

s32 SFH_AnlyHdrSiz(SfhHn sfh, s32* siz)
{
	SfhHdr* hdr = sfh->hdr;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	*siz = SFH_SWAP32(hdr->hdrsiz);
	return 1;
}

s32 SFH_AnlyPackType(SfhHn sfh, s32* type)
{
	SfhHdr* hdr = sfh->hdr;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	*type = hdr->packtype;
	return 1;
}

s32 SFH_AnlyPketSizLen(SfhHn sfh, s32* len)
{
	SfhHdr* hdr = sfh->hdr;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	*len = (s16)SFH_SWAP16(hdr->pketsizlen);
	return 1;
}

s32 SFH_AnlyPackSiz(SfhHn sfh, s32* siz)
{
	SfhHdr* hdr = sfh->hdr;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	*siz = SFH_SWAP32(hdr->packsiz);
	return 1;
}

s32 getToolVer(char* toolinf, s32* major, s32* minor)
{
	char* p;

	p = strstr(toolinf, "Ver.");
	if (p == NULL) {
		return 0;
	}
	p = convAsciiToDigit(p + 4, major);
	convAsciiToDigit(p + 1, minor);
	return 1;
}

char* convAsciiToDigit(char* str, s32* val)
{
	s32 c;
	s32 n;
	s32 isdigit;

	n = 0;
	while (1) {
		c = *str;
		if (c == '.' || c == ' ' || c == '\0') {
			break;
		}
		isdigit = 0;
		if (c >= '0' && c <= '9') {
			isdigit = 1;
		}
		if (isdigit == 0) {
			break;
		}
		n = c - '0' + n * 10;
		str++;
	}
	*val = n;
	return str;
}

s32 SFH_AnlyNumElemTot(SfhHn sfh, s32* num)
{
	SfhHdr* hdr = sfh->hdr;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	*num = hdr->numelemtot;
	return 1;
}

s32 SFH_AnlyNumElemAud(SfhHn sfh, s32* num)
{
	SfhHdr* hdr = sfh->hdr;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	*num = hdr->numelemaud;
	return 1;
}

s32 SFH_AnlyNumElemVid(SfhHn sfh, s32* num)
{
	SfhHdr* hdr = sfh->hdr;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	*num = hdr->numelemvid;
	return 1;
}

s32 SFH_AnlyNumElemPrv(SfhHn sfh, s32* num)
{
	SfhHdr* hdr = sfh->hdr;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	*num = hdr->numelemprv;
	return 1;
}

s32 SFH_AnlyByteRate(SfhHn sfh, s32* rate)
{
	SfhHdr* hdr = sfh->hdr;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	if (sfh->ver < SFH_VER_110) {
		return 0;
	}
	*rate = SFH_SWAP32(hdr->byterate);
	return 1;
}

s32 SFH_AnlyMaxPlyLenAud(SfhHn sfh, s32* len)
{
	SfhHdr* hdr = sfh->hdr;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	*len = SFH_SWAP32(hdr->maxplylenaud);
	return 1;
}

s32 SFH_AnlyMaxPlyLenVid(SfhHn sfh, s32* len)
{
	SfhHdr* hdr = sfh->hdr;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	*len = SFH_SWAP32(hdr->maxplylenvid);
	return 1;
}

s32 SFH_AnlyMaxFrmNum(SfhHn sfh, s32* num)
{
	SfhHdr* hdr = sfh->hdr;

	if (isEffectiveVer(sfh) == 0) {
		return 0;
	}
	*num = SFH_SWAP32(hdr->maxfrmnum);
	return 1;
}

s32 SFH_AnlyElemFname(SfhHn sfh, u8 stmid, char* fname)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	memset(fname, 0, sizeof(elem->cmn.fname) + 1);
	memcpy(fname, elem->cmn.fname, sizeof(elem->cmn.fname));
	return 1;
}

s32 SFH_AnlyElemTimStmp(SfhHn sfh, u8 stmid, char* timstmp)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	memset(timstmp, 0, sizeof(elem->cmn.timstmp) + 1);
	memcpy(timstmp, elem->cmn.timstmp, sizeof(elem->cmn.timstmp));
	return 1;
}

SfhElemInf* getElemInfPtr(SfhHn sfh, u32 stmid)
{
	SfhHdr* hdr = sfh->hdr;

	if (isEffectiveVer(sfh) == 0) {
		return NULL;
	}
	return searchStmId(hdr, stmid);
}

s32 SFH_AnlyElemCodecAud(SfhHn sfh, u8 stmid, s32* codec)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (chkStmId(stmid) != SFH_STM_AUD) {
		return 0;
	}
	*codec = elem->cmn.codec;
	return 1;
}

s32 SFH_AnlyElemLayer(SfhHn sfh, u8 stmid, s32* layer)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (chkStmId(stmid) != SFH_STM_AUD) {
		return 0;
	}
	if (elem->cmn.codec != 1) {
		return 0;
	}
	*layer = elem->aud.layer;
	return 1;
}

s32 SFH_AnlyElemChNum(SfhHn sfh, u8 stmid, s32* chnum)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (chkStmId(stmid) != SFH_STM_AUD) {
		return 0;
	}
	*chnum = elem->aud.chnum;
	return 1;
}

s32 SFH_AnlyElemSmpHz(SfhHn sfh, u8 stmid, s32* smphz)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (chkStmId(stmid) != SFH_STM_AUD) {
		return 0;
	}
	*smphz = SFH_SWAP32(elem->aud.smphz);
	return 1;
}

s32 SFH_AnlyElemCodecVid(SfhHn sfh, u8 stmid, s32* codec)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (chkStmId(stmid) != SFH_STM_VID) {
		return 0;
	}
	*codec = elem->cmn.codec;
	return 1;
}

s32 SFH_AnlyElemBitRate(SfhHn sfh, u8 stmid, s32* bitrate)
{
	SfhElemInf* elem;
	s32 rate;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (chkStmId(stmid) != SFH_STM_VID) {
		return 0;
	}
	rate = (s16)(u16)(((elem->vid.bitrate << 8) & 0xFF00) | (u8)(elem->vid.bitrate >> 8));
	/* Never true: rate is sign-extended (retail compares with 0xFFFF). */
	if (rate == 0xFFFF) {
		rate = 0;
	}
	*bitrate = rate;
	return 1;
}

s32 SFH_AnlyElemPicSz(SfhHn sfh, u8 stmid, s32* width, s32* height)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (chkStmId(stmid) != SFH_STM_VID) {
		return 0;
	}
	*width = elem->vid.picsz[0];
	*width = (*width << 4) | ((elem->vid.picsz[1] >> 4) & 0xF);
	*width &= 0xFFF;
	*height = elem->vid.picsz[1];
	*height = (*height << 8) | elem->vid.picsz[2];
	*height &= 0xFFF;
	return 1;
}

s32 SFH_AnlyElemPicRate(SfhHn sfh, u8 stmid, s32* rate)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (chkStmId(stmid) != SFH_STM_VID) {
		return 0;
	}
	*rate = getPicRate(elem->vid.picrate);
	return 1;
}

s32 SFH_AnlyFtrColType(SfhHn sfh, u8 stmid, s32* type)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (isEnableVidFtr(stmid, elem) == 0) {
		return 0;
	}
	*type = elem->vid.coltype;
	return 1;
}

s32 SFH_AnlyFtrPicType(SfhHn sfh, u8 stmid, s32* type)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (isEnableVidFtr(stmid, elem) == 0) {
		return 0;
	}
	*type = elem->vid.pictype;
	return 1;
}

s32 SFH_AnlyFtrFixFlg(SfhHn sfh, u8 stmid, s32* flg)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (isEnableVidFtr(stmid, elem) == 0) {
		return 0;
	}
	*flg = elem->vid.fixflg & 1;
	return 1;
}

s32 SFH_AnlyFtrShcFixFlg(SfhHn sfh, u8 stmid, s32* flg)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (isEnableVidFtr(stmid, elem) == 0) {
		return 0;
	}
	*flg = (elem->vid.fixflg >> 4) & 1;
	return 1;
}

s32 SFH_AnlyFtrExpand(SfhHn sfh, u8 stmid, s32* expand)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (isEnableVidFtr(stmid, elem) == 0) {
		return 0;
	}
	*expand = elem->vid.expand;
	return 1;
}

s32 SFH_AnlyFtrGopN(SfhHn sfh, u8 stmid, s32* n)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (isEnableVidFtr(stmid, elem) == 0) {
		return 0;
	}
	*n = elem->vid.gopn;
	if (*n > 63) {
		*n = -1;
	}
	return 1;
}

s32 SFH_AnlyFtrGopM(SfhHn sfh, u8 stmid, s32* m)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (isEnableVidFtr(stmid, elem) == 0) {
		return 0;
	}
	*m = elem->vid.gopm;
	if (*m > 63) {
		*m = -1;
	}
	return 1;
}

s32 SFH_AnlyFtrFxType(SfhHn sfh, u8 stmid, s32* type)
{
	SfhElemInf* elem;

	elem = getElemInfPtr(sfh, stmid);
	if (elem == NULL) {
		return 0;
	}
	if (isEnableVidFtr(stmid, elem) == 0) {
		return 0;
	}
	if (sfh->ver < SFH_VER_210) {
		return 0;
	}
	*type = elem->vid.fxtype;
	return 1;
}

s32 getPicRate(u32 code)
{
	switch (code) {
		case 1:
			return 23976;
		case 2:
			return 24000;
		case 3:
			return 25000;
		case 4:
			return 29970;
		case 5:
			return 30000;
		case 6:
			return 50000;
		case 7:
			return 59940;
		case 8:
			return 60000;
		default:
			return 0;
	}
}

s32 isEnableAudFtr(u32 stmid, SfhElemInf* elem)
{
	if (chkStmId(stmid) != SFH_STM_AUD) {
		return 0;
	}
	if (elem->vid.ftr > 1) {
		return 0;
	}
	if (elem->vid.ftr == 0) {
		return 0;
	}
	return 1;
}

s32 isEnableVidFtr(u32 stmid, SfhElemInf* elem)
{
	if (chkStmId(stmid) != SFH_STM_VID) {
		return 0;
	}
	if (elem->vid.ftr > 1) {
		return 0;
	}
	if (elem->vid.ftr == 0) {
		return 0;
	}
	return 1;
}

u32 chkStmId(u32 stmid)
{
	if (stmid >= 0xC0 && stmid <= 0xDF) {
		return SFH_STM_AUD;
	}
	if (stmid >= 0xE0 && stmid <= 0xEF) {
		return SFH_STM_VID;
	}
	if (stmid == 0xBD || stmid == 0xBF) {
		return SFH_STM_PRV;
	}
	return 0;
}
