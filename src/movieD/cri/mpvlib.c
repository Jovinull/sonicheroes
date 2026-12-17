/*
 * CRI MPV library management for movieD.
 *
 * Initializes the MPEG video decoder library over a caller supplied work
 * area (a pool of 0x2000 byte handles followed by the decoder work area that
 * may be kept in the locked data cache), creates and destroys handles and
 * holds the decoding conditions. The MPV_*, MPVLIB_* and mpvlib_* function
 * names, their order and the mpvlib_use_lc, mpv_clip_0_255_tbl,
 * mpv_clip_0_255_base, mpvlib_cond_dfl and mpvlib_siz_* object names are
 * CORROBORATED by the PS2 build symbols (the GameCube code emits the
 * functions in reverse order). The GameCube decoder core called here has no
 * PS2 counterpart and keeps its address names, as does fn_17_1ACE8, a
 * GameCube-only helper. The error codes, sizes and offsets are VERIFIED from
 * the retail code; the remaining object names are inferred.
 */
#include "types.h"
#include "cri/mpv.h"

#define MPVLIB_ERR_DESTROY 0xFF030201
#define MPVLIB_ERR_SETCOND 0xFF030202
#define MPVLIB_ERR_SIZE    0xFF03FF01
#define MPVLIB_ERR_BROKEN  0xFF03FF02
#define MPVLIB_ERR_VERSION 0xFF03FF03
#define MPVLIB_ERR_IGNORE  0xFF03FF05

/* Handle states (MpvObj.stat). */
#define MPVLIB_STAT_FREE 1
#define MPVLIB_STAT_USED 2

/* MPV_SetCond identifiers. */
#define MPVLIB_COND_MBCB 8  /* macroblock callback */
#define MPVLIB_COND_IIX  16 /* MPVLIB_ConvIix enable */
#define MPVLIB_COND_OIX  17 /* MPVLIB_ConvOix enable */

/* Guard value after the default conditions. */
#define MPVLIB_COND_GUARD 0x5A5A5A5A

/* Work area layout: the handles, then the locked cache area. */
#define MPVLIB_SIZ_HN  0x2000
#define MPVLIB_OFS_LC  0x14A0
#define MPVLIB_SIZ_LC  0xB60
#define MPVLIB_SIZ_CLR 0x340

/* Address bit of the uncached mirror used by MPVLIB_ConvIix/ConvOix. */
#define MPVLIB_IX_BIT 0x02000000

/* HID2 locked cache enable bit. */
#define MPVLIB_HID2_LCE 0x10000000

/* Library work (mpvlib_siz_mpvwork bytes). */
typedef struct MpvLibWork {
	s32 cond[18]; /* 0x00 (library conditions) */
	u32 hid2;     /* 0x48 (cache mode) */
	u8* hnend;    /* 0x4C (end of the handle pool) */
	u8* lc;       /* 0x50 (locked cache area) */
	s32 nhn;      /* 0x54 */
	MpvObj* hn;   /* 0x58 (handle pool) */
} MpvLibWork;

/* GameCube decoder core (address names, no PS2 counterpart). */
void fn_17_11BEC(MpvDec* dec);
void fn_17_11C14(u8* adr);
void fn_17_11D18(void);
void fn_17_13F20(u8* lc);
void fn_17_15C14(MPV mpv);
void fn_17_1FE44(u8* adr);
s32 fn_17_20070(void);
void fn_17_215B8(void);
void fn_17_21644(void);
void fn_17_25ADC(void);
void fn_17_2F10C(MPV mpv);
s32 fn_17_2F110(void);
void fn_17_2F118(void);
void fn_17_2F11C(void);
void fn_17_1A91C(MPV mpv, u8* buf, s32 size);
void fn_17_1A930(MPV mpv, s32 id, s32 arg2, s32 arg3, s32 arg4);

/* Decoder tables of the GameCube decoder core. */
extern u8* lbl_17_bss_69B8;
extern u8* lbl_17_bss_69BC;
extern u8* lbl_17_bss_69C0;
extern u8* lbl_17_bss_69C4;
extern u8* lbl_17_bss_69C8;
extern u8* lbl_17_bss_69CC;
extern u8* lbl_17_bss_69D0;
extern void* lbl_17_bss_69DC;
extern void* lbl_17_bss_69E0;

void UTY_MemcpyDword(void* dst, const void* src, u32 n);
void UTY_MemsetDword(void* dst, s32 val, u32 n);

/* Version string, followed by the build note of the original library. */
static const char mpvlib_verstr[]
    = "\nCRI MPV/GC Ver.1.852 Build:May  9 2003 15:17:54\n\0Append: MW2407 GC05Sep2002Patch3\n";

static const s32 mpvlib_cond_dfl[17] = {
	0,
	1,
	1,
	0,
	0,
	0,
	1,
	0x7FFFFFFF,
	(s32)MPV_MbCbFn,
	0,
	0,
	0,
	0,
	0,
	0,
	0,
	MPVLIB_COND_GUARD,
};
const s32 mpvlib_siz_mpvwork      = sizeof(MpvLibWork);
const s32 mpvlib_siz_mpvobj       = 0x1FEC;
const s32 mpvlib_siz_mpvobj_mbpos = 0xCA8;
const s32 mpvlib_siz_mpvixa       = MPVLIB_SIZ_LC;

static const char* mpvlib_vstr;
static MpvLibWork mpvlib_libwork;
s32 mpvlib_iix;
s32 mpvlib_oix;
static MPV mpvlib_hn;
u8* mpv_clip_0_255_base;
u8 mpv_clip_0_255_tbl[0x400];
s32 mpvlib_use_lc;

void mpvlib_SetCondAll(s32 id, s32 val);
s32 mpvlib_ChkFatal(void);
void mpvlib_ChkCacheMode(void);
void mpvlib_InitClip(u8* buf);
void mpvlib_InitClip0255(void);
void mpvlib_InitObjTbl(void);
void mpvlib_InitObj(MPV mpv);
void mpvlib_InitUseLib(u8* lc);
void mpvlib_InitWork(s32 nhn, void* work);
void mpvlib_InitPicAtr(MpvPicAtr* atr);
MPV mpvlib_SearchFreeHn(void);
MPV mpvlib_InitHn(MPV mpv);
void fn_17_1ACE8(MPV mpv);
void mpvlib_AllocLc(void* adr, s32 siz);
void mpvlib_FreeLc(void* adr, s32 siz);

const char* MPV_GetVersionStr(void)
{
	return mpvlib_verstr;
}

s32 MPV_Init(s32 nhn, void* work)
{
	s32 err;
	u8* lc;

	mpvlib_vstr = mpvlib_verstr;
	err         = mpvlib_ChkFatal();
	if (err != 0) {
		if (err == MPVLIB_ERR_IGNORE) {
			return err;
		}
		for (;;) {
		}
	}
	mpvlib_ChkCacheMode();
	mpvlib_InitWork(nhn, (void*)MPVLIB_ConvOix((u32)work));
	lc = mpvlib_libwork.lc;
	MPVERR_Init();
	MPVFRM_Init();
	fn_17_1FE44(lc + 0x1B0);
	fn_17_13F20(lc);
	fn_17_215B8();
	mpvlib_InitClip(lc + 0x760);
	mpvlib_InitObjTbl();
	mpvlib_InitUseLib(lc);
	fn_17_2F11C();
	return 0;
}

s32 mpvlib_ChkFatal(void)
{
	s32 clrsiz;
	u32 hnsiz;

	clrsiz = MPVLIB_SIZ_CLR;
	hnsiz  = MPVLIB_SIZ_HN;
	if (clrsiz & 0x1F) {
		return MPVERR_SetCode(NULL, MPVLIB_ERR_SIZE);
	}
	if (fn_17_20070() != 0) {
		return MPVERR_SetCode(NULL, MPVLIB_ERR_VERSION);
	}
	if (hnsiz > MPVLIB_SIZ_HN) {
		return MPVERR_SetCode(NULL, MPVLIB_ERR_SIZE);
	}
	if (mpvlib_cond_dfl[16] != MPVLIB_COND_GUARD) {
		return MPVERR_SetCode(NULL, MPVLIB_ERR_BROKEN);
	}
	return 0;
}

void mpvlib_ChkCacheMode(void)
{
	u32 hid2;

	/* HID2 is special purpose register 920. */
	asm {
		mfspr r0, 920
		stw r0, hid2
	}
	if (mpvlib_use_lc == 0)
	{
		hid2 &= ~MPVLIB_HID2_LCE;
	}
	mpvlib_libwork.hid2 = hid2;
}

u32 MPVLIB_ConvIix(u32 adr)
{
	if (mpvlib_libwork.cond[MPVLIB_COND_IIX] != 0) {
		adr |= MPVLIB_IX_BIT;
	}
	return adr;
}

u32 MPVLIB_ConvOix(u32 adr)
{
	if (mpvlib_libwork.cond[MPVLIB_COND_OIX] != 0) {
		adr |= MPVLIB_IX_BIT;
	}
	return adr;
}

void mpvlib_InitClip(u8* buf)
{
	mpvlib_InitClip0255();
	if (buf != NULL) {
		UTY_MemcpyDword(buf, mpv_clip_0_255_tbl, sizeof(mpv_clip_0_255_tbl) / 4);
		mpv_clip_0_255_base = buf + 0x180;
	}
}

void mpvlib_InitClip0255(void)
{
	u8* p;
	s32 i;

	p = mpv_clip_0_255_tbl;
	for (i = 0; i < 0x180; i++) {
		*p++ = 0;
	}
	for (i = 0; i < 0x100; i++) {
		*p++ = i;
	}
	for (i = 0; i < 0x180; i++) {
		*p++ = 0xFF;
	}
	mpv_clip_0_255_base = mpv_clip_0_255_tbl + 0x180;
}

void mpvlib_InitObjTbl(void)
{
	MPV mpv;
	s32 nhn;
	s32 i;

	nhn = mpvlib_libwork.nhn;
	mpv = mpvlib_libwork.hn;
	for (i = 0; i < nhn; i++, mpv++) {
		mpv->stat = MPVLIB_STAT_FREE;
	}
}

void mpvlib_InitObj(MPV mpv)
{
	u8* lc;

	lc           = mpvlib_libwork.lc;
	mpv->tbl[0]  = lbl_17_bss_69B8;
	mpv->tbl[1]  = lbl_17_bss_69BC - 0x10;
	mpv->tbl[2]  = lbl_17_bss_69C0 - 0x20;
	mpv->tbl[3]  = lbl_17_bss_69C4 - 0x20;
	mpv->tbl[4]  = lbl_17_bss_69C8;
	mpv->tbl[5]  = lbl_17_bss_69CC;
	mpv->tbl[6]  = lbl_17_bss_69D0;
	mpv->tbl[10] = lc + 0x160;
	mpv->tbl[11] = lc + 0x180;
	mpv->tbl[7]  = lc + 0x20;
	mpv->tbl[8]  = lc;
	mpv->tbl[9]  = lc + 0x60;
	mpv->clip    = mpv_clip_0_255_base;
	mpv->unk110  = mpv->clip;
	mpv->unk114  = mpv->buf340;
	mpv->unk118  = mpv->bufCC0;
	mpv->unk11C  = mpv->unk118 + 0x180;
	mpv->buf[0]  = mpv->buf440;
	mpv->buf[1]  = mpv->buf4C0;
	mpv->buf[2]  = mpv->buf540;
	mpv->buf[3]  = mpv->buf5C0;
	mpv->buf[4]  = mpv->buf340;
	mpv->buf[5]  = mpv->buf3C0;
	mpv->unk2B8  = 0;
}

void mpvlib_InitUseLib(u8* lc)
{
	fn_17_11D18();
	fn_17_11C14(lc + 0x60);
}

void mpvlib_InitWork(s32 nhn, void* work)
{
	u8* hn;
	u8* hnend;
	u8* lc;

	hn = (u8*)(((u32)work + 31) & ~31);
	UTY_MemsetDword(hn, 0, (u32)(nhn * MPVLIB_SIZ_HN + MPVLIB_SIZ_HN) >> 2);
	hnend = hn + nhn * MPVLIB_SIZ_HN;
	lc    = hnend + MPVLIB_OFS_LC;
	mpvlib_AllocLc(lc, MPVLIB_SIZ_LC);
	UTY_MemcpyDword(&mpvlib_libwork, mpvlib_cond_dfl, MPV_COND_NUM);
	mpvlib_libwork.hnend = hnend;
	mpvlib_libwork.lc    = lc;
	mpvlib_libwork.nhn   = nhn;
	mpvlib_libwork.hn    = (MpvObj*)hn;
}

void mpvlib_InitPicAtr(MpvPicAtr* atr)
{
	atr->width    = 0;
	atr->height   = 0;
	atr->unk8     = 0;
	atr->unkC     = 0;
	atr->frate    = 0;
	atr->tref     = 0;
	atr->ptype    = 0;
	atr->drop     = 0;
	atr->hour     = 0;
	atr->min      = 0;
	atr->sec      = 0;
	atr->frm      = 0;
	atr->seqid    = 0;
	atr->unk34[0] = 3;
	atr->unk34[1] = 1;
	atr->unk34[2] = -1;
	atr->unk34[3] = -1;
	atr->unk34[4] = -1;
	atr->unk34[5] = 1;
	atr->unk34[6] = 1;
}

void MPV_Finish(void)
{
	fn_17_2F118();
	mpvlib_FreeLc(mpvlib_libwork.lc, MPVLIB_SIZ_LC);
}

MPV MPV_Create(void)
{
	MPV mpv;

	mpv = mpvlib_SearchFreeHn();
	if (mpv == NULL) {
		return NULL;
	}
	mpvlib_AllocLc(mpv, MPVLIB_SIZ_HN);
	mpv          = mpvlib_InitHn(mpv);
	mpv->unk1300 = fn_17_2F110();
	return mpv;
}

MPV mpvlib_SearchFreeHn(void)
{
	MPV mpv;
	s32 i;

	mpv = mpvlib_libwork.hn;
	for (i = 0; i < mpvlib_libwork.nhn; i++) {
		if (mpv->stat == MPVLIB_STAT_FREE) {
			return mpv;
		}
		mpv++;
	}
	return NULL;
}

MPV mpvlib_InitHn(MPV mpv)
{
	s32 i;

	mpvlib_InitObj(mpv);
	mpv->unk18C = 0;
	UTY_MemcpyDword(mpv->cond, mpvlib_libwork.cond, MPV_COND_NUM);
	MPVERR_InitErrInf(&mpv->err);
	fn_17_15C14(mpv);
	fn_17_1ACE8(mpv);
	mpvlib_InitPicAtr(&mpv->atr);
	mpv->unk12C0 = 0;
	mpv->unk12C4 = 0;
	mpv->unk12F8 = lbl_17_bss_69E0;
	mpv->unk12FC = lbl_17_bss_69DC;
	mpv->unk12D4 = 0;
	mpv->unk12D8 = 0;
	mpv->unk12DC = 0;
	mpv->unk12E0 = 0;
	mpv->unk12E4 = 0;
	mpv->unk12E8 = fn_17_25ADC;
	mpv->unk12EC = fn_17_21644;
	mpv->unk12F4 = mpv->cond[7];
	for (i = 0; i < 4; i++) {
		fn_17_1A930(mpv, i, 0, 0, 0);
	}
	fn_17_1A91C(mpv, NULL, 0);
	mpv->stat = MPVLIB_STAT_USED;
	return mpv;
}

void fn_17_1ACE8(MPV mpv)
{
	MpvDec* dec;

	dec = &mpv->dec;
	fn_17_11BEC(dec);
	dec->unk48 = mpv->bufCC0;
	dec->unk2C = mpv->buf640;
	dec->unk30 = mpv->buf;
}

void MPV_GetDctCnt(MPV mpv, s32* cnt0, s32* cnt1)
{
	*cnt0 = mpv->dec.dctcnt0;
	*cnt1 = mpv->dec.dctcnt1;
}

s32 MPV_Destroy(MPV mpv)
{
	if (MPVLIB_CheckHn(mpv) != 0) {
		return MPVERR_SetCode(NULL, MPVLIB_ERR_DESTROY);
	}
	fn_17_2F10C(mpv);
	mpvlib_FreeLc(mpv, MPVLIB_SIZ_HN);
	mpv->stat = MPVLIB_STAT_FREE;
	return 0;
}

void mpvlib_AllocLc(register void* adr, register s32 siz)
{
	register s32 ofs;

	if (mpvlib_libwork.hid2 & MPVLIB_HID2_LCE) {
		for (ofs = 0; ofs < siz; ofs += 32) {
			asm {
				dcbi adr, ofs
				dcbz_l adr, ofs
			}
		}
	}
}

void mpvlib_FreeLc(register void* adr, register s32 siz)
{
	register s32 ofs;

	if (mpvlib_libwork.hid2 & MPVLIB_HID2_LCE) {
		for (ofs = 0; ofs < siz; ofs += 32) {
			asm { dcbi adr, ofs }
		}
	}
}

void MPV_MbCbFn(void) { }

s32 MPV_SetCond(MPV mpv, s32 id, s32 val)
{
	s32* cond;

	if (id == MPVLIB_COND_MBCB && val == 0) {
		val = (s32)MPV_MbCbFn;
	}
	if (mpv == NULL) {
		mpvlib_SetCondAll(id, val);
		cond = mpvlib_libwork.cond;
	} else {
		if (MPVLIB_CheckHn(mpv) != 0) {
			return MPVERR_SetCode(NULL, MPVLIB_ERR_SETCOND);
		}
		cond = mpv->cond;
	}
	cond[id] = val;
	return 0;
}

void mpvlib_SetCondAll(s32 id, s32 val)
{
	MPV mpv;
	s32 nhn;
	s32 i;

	nhn = mpvlib_libwork.nhn;
	mpv = mpvlib_libwork.hn;
	for (i = 0; i < nhn; i++) {
		if (mpv->stat == MPVLIB_STAT_USED) {
			mpv->cond[id] = val;
		}
		mpv++;
	}
}

s32 MPVLIB_CheckHn(MPV mpv)
{
	mpvlib_hn = mpv;
	if (mpv == NULL) {
		return -1;
	}
	if (mpv->stat != MPVLIB_STAT_USED) {
		return -1;
	}
	return 0;
}
