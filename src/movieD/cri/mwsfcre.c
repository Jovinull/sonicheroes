#include "MSL_C/string.h"
#include "cri/mwsfd.h"

/*
 * CRI Sofdec handle creation unit: .text 0x54694--0x57E84 (40 functions),
 * .rodata 0x22B0--0x2798, .data 0x243D0--0x24528 and .bss 0x1BA78--0x1BAA0.
 * The file name is a placeholder; the original one is UNKNOWN.
 *
 * Names: the PS2 build carries the same 40 functions (mwsfcre_*,
 * MWSFCRE_*, mwPlyCreateSofdec, MWSFD_Malloc, ...) in the reverse order of
 * the GameCube ones, and they line up one to one (CORROBORATED by the error
 * strings, which name mwPlyGetHdrInf, MWSFD_Malloc, MWSFCRE_DestroySfd,
 * mwsfcre_AttachPicUsrBuf, MWSFCRE_ResetSfdHn, mwPlyAttachPicUsrBuf,
 * mwPlyCreateSofdec, MWSFCRE_SetSupplySj and mwPlyCalcWorkCprmSfd).
 *
 * Order: the functions are written in the PS2 order; CodeWarrior's
 * -inline deferred emits them reversed, which is the GameCube order, and
 * inlines the small helpers (the allocator, the size calculations, the
 * picture user-data setup and mwSfdDestroy) into their callers.
 *
 * Callees outside the unit keep their address names where the PS2 call
 * graph gives no name; the names in the comments are HYPOTHESIS.
 *
 * Status (objdiff): 35 of 40 functions are word-exact.
 * - mwsfcre_InitMemMng: retail keeps the entry test of the cleared table's
 *   unrolled loop (li/cmpwi 0x20/bge with a known zero); every loop form
 *   tried here folds it away. mwPlyCreateSofdec inlines the function and
 *   differs only by that test.
 * - mwsfcre_CreateSfd: retail calls mwsfcre_MallocRfb but inlines
 *   mwsfcre_MallocTab, and mwPlyCalcWorkCprmSfd calls mwPlyCalcWorkSfd;
 *   here both are inlined. The inliner's size limit is what differs (padding
 *   MWSFD_Malloc or MallocRfb with real statements moves it), so the
 *   original helpers are larger than these; their form is UNKNOWN.
 * - mwPlyCalcWorkSfd: the sum is associated differently (retail adds the
 *   constant parts in two places and the SFD work last).
 */

/* SFD library calls (movieD, address names). */
extern void* SFD_Create(void* crepr, s32 arg);                        /* SFD_Create */
extern s32 SFD_Destroy(void* sfd);                                    /* SFD_Destroy */
extern void SFD_SetMpvParaTbl(void* mpvprm, void** rfb, void** tab);  /* SFD_SetMpvParaTbl */
extern void SFD_SetAdxtPara(void* adxtprm);                           /* SFD_SetAdxtPara */
extern s32 SFD_GetTrHn(void* sfd, s32 type, void** hn);               /* SFD_GetTrHn */
extern s32 SFD_SetSupplySj(void* sfd, void* supply);                  /* SFD_SetSupplySj */
extern void SFD_SetPicUsrBuf(void* sfd, u8* buf, s32 nfrm, s32 size); /* SFD_SetPicUsrBuf */
extern void SFD_SetCond(void* sfd, s32 id, s32 value);                /* SFD_SetCond */
extern void SFD_SetMpvCond(void* sfd, s32 id, s32 value);
extern s32 SFD_Stop(void* sfd);
extern s32 SFD_SetErrFn(void* sfd, void (*fn)(MwsfdHn mwply, s32 code), void* obj);
extern void SFD_AnalyCreInf(u8* buf, s32 len, void* sfh); /* header analysis */

/* Other Sofdec units. */
extern void MWSFLIB_SfdErrFunc(MwsfdHn mwply, s32 code);
extern s32 MWSFD_GetUsePicUsr(void);
extern void mwSfdStopDec(MwsfdHn mwply);
extern void MWSFSVR_SetHnMwplySvrFlg(MwsfdHn mwply, s32 flag);
extern void MWSFSVR_SetHnSfdSvrFlg(MwsfdHn mwply, s32 flag);
extern void MWSFPLY_SetFlowLimit(MwsfdHn mwply);
extern void* MWSTM_Create(void* sj);
extern void MWSTM_Destroy(void* stm);
extern void MWSST_Destroy(MwsfdSst* sst);
extern void* LSC_Create(CriStream* sj);
extern void LSC_SetStmHndl(void* lsc, void* stm);
extern void fn_8021FF7C(void* lsc);                 /* LSC_Destroy */
extern CriStream* fn_80220A04(void* addr, s32 len); /* SJMEM_Create */
extern void MWSFFRM_AnalyTotalFrmNum(u8* hdr, u32 len, MwsfdHdrInf* hdrinf);
extern s32 MWSFSFX_CalcHnWorkSiz(s32 width, s32 height);
extern void* MWSFSFX_Create(void* work, s32 worksize, s32 width, s32 height);
extern void MWSFSFX_Destroy(void* sfx);
extern void MWSFSFX_SetCompoMode(MwsfdHn mwply, s32 mode);
extern CriStream* MWSFTAG_CreateAinfSj(MwsfdHn mwply);
extern void MWSFTAG_DestroyAinfSj(MwsfdHn mwply);
extern s32 MWSFTAG_SetAinfSj(MwsfdHn mwply);
extern void MWSFTAG_InitTagInf(MwsfdHn mwply);
extern s32 MWSFTAG_IsUseAinfSj(MwsfdCrePrm* cprm);

/* Number of player handles in the library work (MwsfdLibWork.objs). */
#define MWSFD_MAX_HN 8
/* Sizes of the two control buffers (mwsfcre_CalcWorkCtrl). */
#define MWSFCRE_CTRLBUF_SIZE  0x4000
#define MWSFCRE_CTRLBUF2_SIZE 0x700
/* Size of the add-info SJ buffer (mwsfcre_MallocCompoWork). */
#define MWSFCRE_AINFBUF_SIZE 0x20000

/* Bytes of one frame buffer: a luma plane rounded to 16 lines and to
 * 32-byte rows, and two chroma planes of half the size, plus 0x20. */
#define MWSFCRE_FRMSIZE(w16, h16)                                                                  \
	((h16) * (((w16) + 0x1F) / 32 * 32) + (h16) / 2 * (((w16) / 2 + 0x1F) / 32 * 32) * 2 + 0x20)

/* SFD creation parameters (0x44 bytes, SFD_Create). Only the fields this
 * unit writes are named; the meaning of the others is UNKNOWN. */
typedef struct MwsfcreSfdPrm {
	const void* unk0; /* 0x00 */
	void* work;       /* 0x04 */
	s32 unk8;         /* 0x08 */
	s32 unkC;         /* 0x0C */
	s32 unk10;        /* 0x10 */
	s32 unk14[5];     /* 0x14 */
	s32 sctsize;      /* 0x28 */
	s32 nfrm;         /* 0x2C */
	s32 width;        /* 0x30 */
	s32 height;       /* 0x34 */
	s32 buffmt;       /* 0x38 */
	void* ctrlbuf;    /* 0x3C */
	s32 ctrlsize;     /* 0x40 */
} MwsfcreSfdPrm;

/* MPEG video parameters (0x24 bytes, SFD_SetMpvParaTbl). */
typedef struct MwsfcreMpvPrm {
	s32 cwidth;  /* 0x00 (chroma row bytes) */
	s32 cheight; /* 0x04 */
	s32 width;   /* 0x08 */
	s32 height;  /* 0x0C */
	s32 unk10;   /* 0x10 */
	s32 width2;  /* 0x14 */
	s32 height2; /* 0x18 */
	s32 nfrm;    /* 0x1C */
	s32 unk20;   /* 0x20 */
} MwsfcreMpvPrm;

/* ADX transfer parameters (0x24 bytes, SFD_SetAdxtPara). */
typedef struct MwsfcreAdxtPrm {
	s32 unk0;    /* 0x00 */
	s32 unk4;    /* 0x04 */
	void* work;  /* 0x08 */
	s32 unkC;    /* 0x0C */
	s32 unk10;   /* 0x10 */
	s32 unk14;   /* 0x14 */
	void* buf;   /* 0x18 */
	s32 sctsize; /* 0x1C */
	s32 unk20;   /* 0x20 */
} MwsfcreAdxtPrm;

/* SJ supply description (SFD_SetSupplySj). */
typedef struct MwsfcreSupply {
	s32 type;      /* 0x00 (0 ring buffer, 1 memory, else the user's) */
	CriStream* sj; /* 0x04 */
	void* buf;     /* 0x08 */
	s32 size;      /* 0x0C */
	s32 xsize;     /* 0x10 */
	s32 unk14;     /* 0x14 */
} MwsfcreSupply;

/* Header information filled by SFD_AnalyCreInf (layout as read here). */
typedef struct MwsfcreSfhInf {
	s8 unk0;        /* 0x00 */
	s8 unk1;        /* 0x01 */
	u8 pad2[0x2];   /* 0x02 */
	u32 unk4;       /* 0x04 */
	u32 unk8;       /* 0x08 */
	u32 unkC;       /* 0x0C */
	u8 pad10[0x4];  /* 0x10 */
	s32 width;      /* 0x14 */
	s32 height;     /* 0x18 */
	u8 pad1C[0x4];  /* 0x1C */
	s32 unk20;      /* 0x20 */
	u8 pad24[0x4];  /* 0x24 */
	s8 unk28;       /* 0x28 */
	u8 pad29[0x3];  /* 0x29 */
	s32 unk2C;      /* 0x2C */
	u8 pad30[0x18]; /* 0x30 */
} MwsfcreSfhInf;

/* Work sizes of the handle being created (mwsfcre_CreateSfd). */
typedef struct MwsfcreWkSiz {
	s32 adxtwk;    /* 0x00 */
	s32 adxtbuf;   /* 0x04 */
	s32 frmbuf;    /* 0x08 */
	s32 rfbbuf;    /* 0x0C */
	s32 unk10;     /* 0x10 */
	s32 unk14;     /* 0x14 */
	s32 unk18;     /* 0x18 */
	s32 stmbuf;    /* 0x1C */
	u8* stmbufptr; /* 0x20 */
} MwsfcreWkSiz;

void mwSfdVsync(void);
s32 mwSfdExecSvrHndl(MwsfdHn mwply);
void mwSfdDestroy(void* mwply);
void mwSfdStartFname(MwsfdHn mwply, const char* fname);
void mwSfdStop(MwsfdHn mwply);
s32 mwSfdGetStat(MwsfdHn mwply);
void mwSfdGetTime(MwsfdHn mwply, s32* ncount, s32* tscale);
void mwSfdPause(MwsfdHn mwply, s32 sw);
void mwSfdSetOutVol(MwsfdHn mwply, s32 vol);
s32 mwSfdGetOutVol(MwsfdHn mwply);
void mwSfdSetOutPan(MwsfdHn mwply, s32 ch, s32 pan);
s32 mwSfdGetOutPan(MwsfdHn mwply, s32 ch);
void mwSfdStartSj(MwsfdHn mwply, CriStream* sj);
void mwSfdStartMem(MwsfdHn mwply, void* addr, s32 len);

void* MWSFD_Malloc(MwsfdHn mwply, s32 size);
void MWSFD_Free(MwsfdHn mwply, void* ptr);
void mwsfcre_AllFree(MwsfdHn mwply);
s32 mwsfcre_GetMallocCnt(MwsfdHn mwply);
void mwsfcre_IncMallocCnt(MwsfdHn mwply);
void mwsfcre_DecMallocCnt(MwsfdHn mwply);
void* mwsfcre_OrgMalloc(MwsfdHn mwply, s32 size);
void* mwsfcre_UsrMalloc(s32 size);
void mwsfcre_OrgFree(MwsfdHn mwply, void* ptr);
void mwsfcre_UsrFree(void* ptr);
s32 mwsfcre_DecideFtypeByHdrInf(MwsfcreSfhInf* sfh);
s32 mwsfdcre_IsPlayableByHdrInf(MwsfdHdrInf* hdrinf);
s32 mwsfcre_IsOkCprm(MwsfdCrePrm* cprm);
void mwsfcre_InitMemMng(MwsfdHn mwply, MwsfdCrePrm* cprm);
s32 mwsfcre_IsOkUsrMalloc(MwsfdCrePrm* cprm);
s32 mwsfcre_MallocCompoWork(MwsfdHn mwply);
CriStream* mwsfcre_CreateSj(MwsfdHn mwply);
void MWSFCRE_SetCondSfd(MwsfdHn mwply, MwsfdCrePrm* cprm, s32 dispcycle, s32 latency);
void MWSFCRE_DestroySfd(void* sfd);
void mwsfcre_AttachPicUsrBuf(MwsfdHn mwply);
void mwsfcre_SetupInnerPicUsrBuf(MwsfdHn mwply, u8* buf, s32 bufsize, s32 size);
void* mwsfcre_CreateSfd(MwsfdHn mwply, MwsfdCrePrm* cprm);
s32 mwsfcre_MallocTab(MwsfdHn mwply, MwsfdCrePrm* cprm, void** tab);
s32 mwsfcre_MallocRfb(MwsfdHn mwply, MwsfdCrePrm* cprm, void** rfb);
s32 mwPlyCalcWorkSfd(MwsfdCrePrm* cprm);
s32 mwPlyCalcWorkCompo(MwsfdCrePrm* cprm);
s32 mwsfcre_GetMaxFname(void);
s32 mwsfcre_CalcWorkCtrl(MwsfdCrePrm* cprm, s32* ctrl, s32* ctrl2);
s32 mwsfcre_ConvBufFmtFromMwsfd(s32 buffmt);
void mwsfcre_CalcWorkFrmBuf(MwsfdCrePrm* cprm, s32* rfbsize, s32* tabsize);
void mwsfcre_CalcFrmRes(MwsfdCrePrm* cprm, s32* width, s32* height, s32* cwidth, s32* cheight);
void mwsfcre_CalcWorkStmBuf(
    MwsfdCrePrm* cprm, s32* stmbuf, s32* unk18, s32* unk14, s32* unk10, s32* adxtwk, s32* adxtbuf);

/* Interface table of every handle (mwPlyCreateSofdec, mwSfdDestroy). */
static MwsfdIf mwsfcre_vtbl = {
	{ NULL, NULL, NULL },
	mwSfdVsync,
	mwSfdExecSvrHndl,
	mwSfdDestroy,
	mwSfdStartFname,
	mwSfdStop,
	mwSfdGetStat,
	mwSfdGetTime,
	mwSfdPause,
	mwSfdSetOutVol,
	mwSfdGetOutVol,
	mwSfdSetOutPan,
	mwSfdGetOutPan,
	mwSfdStartSj,
	mwSfdStartMem,
};

static const u8 mwsfcre_sfdtbl_sfd[0x24] = { 0 };
static const u8 mwsfcre_sfdtbl_m1v[0x24] = { 0 };
static const u8 mwsfcre_sfdtbl_adx[0x24] = { 0 };

/* Default SFD creation parameters by file type (SFD, M1V, audio-only). */
static MwsfcreSfdPrm mwsfcre_sfdprm_sfd = {
	mwsfcre_sfdtbl_sfd,
	NULL,
	0x10000,
	0x50800,
	0x12000,
	{ 0, 0, 0, 0, 0 },
	0x800,
	3,
	0x2D0,
	0x240,
	3,
	NULL,
	0,
};
static MwsfcreSfdPrm mwsfcre_sfdprm_m1v = {
	mwsfcre_sfdtbl_m1v,
	NULL,
	0x10000,
	0x50800,
	0x12000,
	{ 0, 0, 0, 0, 0 },
	0x800,
	3,
	0x2D0,
	0x240,
	3,
	NULL,
	0,
};
static MwsfcreSfdPrm mwsfcre_sfdprm_adx = {
	mwsfcre_sfdtbl_adx,
	NULL,
	0x10000,
	0x50800,
	0x12000,
	{ 0, 0, 0, 0, 0 },
	0x800,
	3,
	0x2D0,
	0x240,
	3,
	NULL,
	0,
};
static MwsfcreMpvPrm mwsfcre_mpvprm = { 0xC0, 0xF0, 0x160, 0x1E0, 0, 0x160, 0x1E0, 4, 0 };
static MwsfcreAdxtPrm mwsfcre_adxtprm
    = { 0, 0x5DCC, (void*)0x120, 0, 2, 0xBB80, (void*)0xC1C0, 0, 0x800 };

static MwsfcreWkSiz mwsfcre_wksiz;

void mwsfcre_CalcWorkStmBuf(
    MwsfdCrePrm* cprm, s32* stmbuf, s32* unk18, s32* unk14, s32* unk10, s32* adxtwk, s32* adxtbuf)
{
	s32 nstm;
	s32 ftype;
	s32 bps;

	nstm  = cprm->max_stm;
	ftype = cprm->ftype;
	bps   = cprm->max_bps;
	if (nstm <= 0) {
		nstm = 1;
	}
	if (ftype == 2) {
		*stmbuf  = nstm * (bps / 8 / 2048 * 2048);
		*unk18   = 0;
		*unk14   = 0;
		*unk10   = 0;
		*adxtwk  = 0;
		*adxtbuf = 0;
	} else if (ftype == 3) {
		*stmbuf  = nstm * (bps / 8 / 2048 * 2048);
		*unk18   = 0;
		*unk14   = (bps / 8 / 2048 * 2048) / 2 + 0x800;
		*unk10   = 0;
		*adxtwk  = 0;
		*adxtbuf = 0;
	} else {
		*stmbuf  = nstm * (bps / 8 / 2048 * 2048);
		*unk18   = 0;
		*unk14   = (bps / 8 / 2048 * 2048) / 2 + 0x800;
		*unk10   = 0x5DCC;
		*adxtwk  = 0x5F0C;
		*adxtbuf = 0xC1C0;
	}
}

void mwsfcre_CalcFrmRes(MwsfdCrePrm* cprm, s32* width, s32* height, s32* cwidth, s32* cheight)
{
	s32 w;
	s32 h;

	w        = cprm->max_width;
	h        = cprm->max_height;
	*cwidth  = (w / 2 + 0x1F) / 32 * 32;
	*cheight = h / 2;
	*width   = w;
	*height  = h;
}

void mwsfcre_CalcWorkFrmBuf(MwsfdCrePrm* cprm, s32* rfbsize, s32* tabsize)
{
	s32 buffmt;
	s32 nfrm;
	s32 height;
	s32 width;
	s32 w16;
	s32 h16;
	s32 size;

	buffmt = cprm->buffmt;
	nfrm   = cprm->nfrm_pool_wk;
	width  = cprm->max_width;
	height = cprm->max_height;
	mwsfcre_ConvBufFmtFromMwsfd(buffmt);
	w16      = (width + 0xF) / 16 * 16;
	h16      = (height + 0xF) / 16 * 16;
	size     = MWSFCRE_FRMSIZE(w16, h16);
	*rfbsize = size * 2;
	*tabsize = nfrm * size;
}

s32 mwsfcre_ConvBufFmtFromMwsfd(s32 buffmt)
{
	switch (buffmt) {
		case 0:
			return 3;
		case 1:
			return 1;
		case 2:
			return 2;
		case 3:
			return 3;
		default:
			MWSFSVM_Error("E206011: MwsfdCrePrm: illigal buffmt.");
			return 3;
	}
}

s32 mwsfcre_CalcWorkCtrl(MwsfdCrePrm* cprm, s32* ctrl, s32* ctrl2)
{
	*ctrl  = MWSFCRE_CTRLBUF_SIZE;
	*ctrl2 = MWSFCRE_CTRLBUF2_SIZE;
	return *ctrl + *ctrl2;
}

s32 mwsfcre_GetMaxFname(void)
{
	return 0x100;
}

s32 mwPlyCalcWorkSfd(MwsfdCrePrm* cprm)
{
	s32 stmbuf;
	s32 unk18;
	s32 unk14;
	s32 unk10;
	s32 adxtwk;
	s32 adxtbuf;
	s32 rfbsize;
	s32 tabsize;
	s32 ctrl;
	s32 ctrl2;
	s32 size;

	mwsfcre_CalcWorkStmBuf(cprm, &stmbuf, &unk18, &unk14, &unk10, &adxtwk, &adxtbuf);
	mwsfcre_CalcWorkFrmBuf(cprm, &rfbsize, &tabsize);
	mwsfcre_CalcWorkCtrl(cprm, &ctrl, &ctrl2);
	size = 0;
	size += unk18 + unk14 + unk10 + 0x20;
	size += stmbuf + 0x40;
	size += 0x800;
	size += rfbsize;
	size += tabsize;
	size += adxtwk;
	size += adxtbuf;
	size += ctrl;
	size += ctrl2;
	size += mwsfcre_GetMaxFname();
	return size;
}

s32 mwPlyCalcWorkCompo(MwsfdCrePrm* cprm)
{
	s32 size;

	size = MWSFSFX_CalcHnWorkSiz(cprm->max_width, cprm->max_height);
	if (MWSFTAG_IsUseAinfSj(cprm) == 1) {
		return size + MWSFCRE_AINFBUF_SIZE;
	}
	return size;
}

s32 mwPlyCalcWorkCprmSfd(MwsfdCrePrm* cprm)
{
	if (cprm == NULL) {
		MWSFSVM_Error("E1122613 mwPlyCalcWorkCprmSfd: cprm is NULL.");
		return 0;
	}
	return mwPlyCalcWorkSfd(cprm) + mwPlyCalcWorkCompo(cprm);
}

void MWSFCRE_SetSupplySj(MwsfdHn mwply)
{
	MwsfcreSupply supply;
	CriStream* sj;
	void* sfd;

	sfd = mwply->sfd;
	sj  = mwply->sj128;
	if (sj == NULL) {
		return;
	}
	if (sj == mwply->sjmem) {
		supply.type  = 1;
		supply.sj    = sj;
		supply.buf   = mwply->memaddr;
		supply.size  = mwply->memlen;
		supply.xsize = 0;
		supply.unk14 = 0;
	} else if (sj == mwply->sji) {
		supply.type  = 0;
		supply.sj    = sj;
		supply.buf   = mwply->sjbuf;
		supply.size  = mwply->sjbufsize;
		supply.xsize = mwply->sjxsize;
		supply.unk14 = 0;
	} else {
		supply.type  = mwply->unk13C;
		supply.sj    = sj;
		supply.buf   = (void*)mwply->unk140;
		supply.size  = mwply->unk144;
		supply.xsize = mwply->unk148;
		supply.unk14 = 0;
	}
	if (SFD_SetSupplySj(sfd, &supply) != 0) {
		MWSFLIB_SetErrCode(-0x138);
		MWSFSVM_Error("E20010703B MWSFCRE_SetSupplySj: ");
	}
}

s32 mwsfcre_MallocRfb(MwsfdHn mwply, MwsfdCrePrm* cprm, void** rfb)
{
	s32 w16;
	s32 h16;
	s32 size;
	s32 ret;

	ret    = 0;
	w16    = (cprm->max_width + 0xF) / 16 * 16;
	h16    = (cprm->max_height + 0xF) / 16 * 16;
	size   = MWSFCRE_FRMSIZE(w16, h16);
	rfb[0] = MWSFD_Malloc(mwply, size);
	rfb[1] = MWSFD_Malloc(mwply, size);
	if (rfb[0] == NULL || rfb[1] == NULL) {
		ret = -1;
	}
	return ret;
}

s32 mwsfcre_MallocTab(MwsfdHn mwply, MwsfdCrePrm* cprm, void** tab)
{
	s32 buffmt;
	s32 width;
	s32 size;
	s32 height;
	s32 nfrm;
	s32 i;
	s32 ret;
	s32 w16;
	s32 h16;

	ret    = 0;
	buffmt = cprm->buffmt;
	nfrm   = cprm->nfrm_pool_wk;
	width  = cprm->max_width;
	height = cprm->max_height;
	mwsfcre_ConvBufFmtFromMwsfd(buffmt);
	w16  = (width + 0xF) / 16 * 16;
	h16  = (height + 0xF) / 16 * 16;
	size = MWSFCRE_FRMSIZE(w16, h16);
	for (i = 0; i < nfrm; i++) {
		tab[i] = MWSFD_Malloc(mwply, size);
		if (tab[i] == NULL) {
			ret = -1;
		}
	}
	return ret;
}

void* mwsfcre_CreateSfd(MwsfdHn mwply, MwsfdCrePrm* cprm)
{
	MwsfcreSfdPrm crepr;
	void* rfb[2];
	void* tab[16];
	void* sfd;
	void* work;
	void* stm;
	void* adxtwk;
	void* adxtbuf;
	void* picusr;
	void* ctrlbuf;
	void* ctrlbuf2;
	void* fname;
	s32 rfbret;
	s32 tabret;
	s32 ftype;
	s32 nfrm;
	s32 width;
	s32 height;
	s32 buffmt;

	ftype  = cprm->ftype;
	nfrm   = cprm->nfrm_pool_wk;
	height = cprm->max_height;
	width  = cprm->max_width;
	mwsfcre_CalcWorkStmBuf(cprm, &mwsfcre_wksiz.stmbuf, &mwsfcre_wksiz.unk18, &mwsfcre_wksiz.unk14,
	    &mwsfcre_wksiz.unk10, &mwsfcre_wksiz.adxtwk, &mwsfcre_wksiz.adxtbuf);
	mwsfcre_CalcWorkFrmBuf(cprm, &mwsfcre_wksiz.rfbbuf, &mwsfcre_wksiz.frmbuf);
	work = MWSFD_Malloc(
	    mwply, mwsfcre_wksiz.unk18 + mwsfcre_wksiz.unk14 + mwsfcre_wksiz.unk10 + 0x20);
	stm      = MWSFD_Malloc(mwply, mwsfcre_wksiz.stmbuf + 0x40);
	rfbret   = mwsfcre_MallocRfb(mwply, cprm, rfb);
	tabret   = mwsfcre_MallocTab(mwply, cprm, tab);
	adxtwk   = MWSFD_Malloc(mwply, mwsfcre_wksiz.adxtwk);
	adxtbuf  = MWSFD_Malloc(mwply, mwsfcre_wksiz.adxtbuf);
	picusr   = MWSFD_Malloc(mwply, 0x800);
	ctrlbuf  = MWSFD_Malloc(mwply, MWSFCRE_CTRLBUF_SIZE);
	ctrlbuf2 = MWSFD_Malloc(mwply, MWSFCRE_CTRLBUF2_SIZE);
	fname    = MWSFD_Malloc(mwply, mwsfcre_GetMaxFname());
	if (work == NULL || stm == NULL || rfbret != 0 || tabret != 0 || adxtwk == NULL
	    || adxtbuf == NULL || picusr == NULL || ctrlbuf == NULL || fname == NULL
	    || ctrlbuf2 == NULL) {
		MWSFSVM_Error("E2053002: not enough work");
		mwsfcre_AllFree(mwply);
		return NULL;
	}
	mwsfcre_wksiz.stmbufptr = (u8*)(((u32)stm + 0x3F) & ~0x3F);
	mwsfcre_CalcFrmRes(cprm, &mwsfcre_mpvprm.width, &mwsfcre_mpvprm.height, &mwsfcre_mpvprm.cwidth,
	    &mwsfcre_mpvprm.cheight);
	mwsfcre_mpvprm.unk10   = 0;
	mwsfcre_mpvprm.width2  = cprm->max_width;
	mwsfcre_mpvprm.height2 = cprm->max_height;
	mwsfcre_mpvprm.nfrm    = nfrm;
	mwsfcre_mpvprm.unk20   = 0;
	mwsfcre_adxtprm.work   = adxtwk;
	mwsfcre_adxtprm.buf    = adxtbuf;
	switch (ftype) {
		case 1:
			crepr            = mwsfcre_sfdprm_sfd;
			mwply->sjbuf     = mwsfcre_wksiz.stmbufptr;
			mwply->sjbufsize = mwsfcre_wksiz.stmbuf - 0x800;
			mwply->sjxsize   = 0x800;
			break;
		case 2:
			crepr            = mwsfcre_sfdprm_m1v;
			mwply->sjbuf     = mwsfcre_wksiz.stmbufptr;
			mwply->sjbufsize = mwsfcre_wksiz.stmbuf - 0x800;
			mwply->sjxsize   = 0x800;
			break;
		case 3:
			crepr            = mwsfcre_sfdprm_adx;
			mwply->sjbuf     = mwsfcre_wksiz.stmbufptr;
			mwply->sjbufsize = mwsfcre_wksiz.stmbuf - 0x800;
			mwply->sjxsize   = 0x800;
			break;
	}
	crepr.sctsize = mwsfcre_adxtprm.sctsize;
	if (mwsfcre_wksiz.unk18 != 0) {
		mwsfcre_wksiz.unk18 -= mwsfcre_wksiz.unk18 % mwsfcre_adxtprm.sctsize;
	}
	buffmt         = mwsfcre_ConvBufFmtFromMwsfd(cprm->buffmt);
	crepr.work     = work;
	crepr.unk8     = mwsfcre_wksiz.unk18;
	crepr.unkC     = mwsfcre_wksiz.unk14;
	crepr.unk10    = mwsfcre_wksiz.unk10;
	crepr.nfrm     = nfrm;
	crepr.width    = width;
	crepr.height   = height;
	crepr.buffmt   = buffmt;
	crepr.ctrlbuf  = ctrlbuf;
	crepr.ctrlsize = MWSFCRE_CTRLBUF_SIZE;
	SFD_SetMpvParaTbl(&mwsfcre_mpvprm, rfb, tab);
	switch (ftype) {
		case 1:
			SFD_SetAdxtPara(&mwsfcre_adxtprm);
			break;
	}
	sfd = SFD_Create(&crepr, 0);
	if (sfd == NULL) {
		MWSFLIB_SetErrCode(-0x131);
		MWSFSVM_Error("E20010703C mwPlyCreateSofdec: create error");
		return NULL;
	}
	if (SFD_SetErrFn(sfd, MWSFLIB_SfdErrFunc, mwply) != 0) {
		MWSFLIB_SetErrCode(-0x12F);
		MWSFSVM_Error("E20010703D mwPlyCreateSofdec: set errcb");
		return NULL;
	}
	mwply->fname    = fname;
	mwply->fnamelen = mwsfcre_GetMaxFname();
	mwsfcre_SetupInnerPicUsrBuf(mwply, picusr, 0x800, 0x40);
	return sfd;
}

void mwsfcre_SetupInnerPicUsrBuf(MwsfdHn mwply, u8* buf, s32 bufsize, s32 size)
{
	MwsfdPicUsrBuf* inner;

	inner                = &mwply->innerpicusr;
	mwply->picusrbuf     = buf;
	mwply->picusrbufsize = size;
	mwply->picusrdat     = NULL;
	mwply->picusrlen     = 0;
	inner->buf           = buf + size;
	inner->bufsize       = bufsize - size;
	inner->size          = size;
	mwply->picusrbufptr  = inner;
}

void mwsfcre_AttachPicUsrBuf(MwsfdHn mwply)
{
	MwsfdPicUsrBuf* picusr;
	u8* buf;
	s32 size;
	s32 nfrm;

	picusr = mwply->picusrbufptr;
	if (picusr == NULL) {
		MWSFSVM_Error("E02120501: Internal Error: mwsfcre_AttachPicUsrBuf().");
		return;
	}
	nfrm = mwply->cprm.nfrm_pool_wk;
	size = picusr->size;
	buf  = picusr->buf;
	if (picusr->bufsize < (nfrm + 3) * size) {
		MWSFSVM_Error("E02120502: mwsfcre_AttachPicUsrBuf(): usrdatbuf is short.");
		return;
	}
	if (MWSFD_GetUsePicUsr() == 1) {
		SFD_SetPicUsrBuf(mwply->sfd, buf, nfrm + 3, size);
	}
}

void mwPlyAttachPicUsrBuf(MwsfdHn mwply, u8* buf, s32 bufsize, s32 size)
{
	MwsfdPicUsrBuf* usr;
	MwsfdPicUsrBuf* inner;

	usr   = &mwply->usrpicusr;
	inner = &mwply->innerpicusr;
	if (buf == NULL) {
		usr->buf            = NULL;
		usr->bufsize        = 0;
		usr->size           = 0;
		mwply->picusrbufptr = inner;
	} else {
		if (bufsize < (mwply->cprm.nfrm_pool_wk + 3) * size) {
			MWSFSVM_Error("E02120503: mwPlyAttachPicUsrBuf(): bufsize is short.");
			return;
		}
		usr->buf            = buf;
		usr->bufsize        = bufsize;
		usr->size           = size;
		mwply->picusrbufptr = usr;
	}
	mwsfcre_AttachPicUsrBuf(mwply);
}

void MWSFCRE_DestroySfd(void* sfd)
{
	if (SFD_Destroy(sfd) != 0) {
		MWSFLIB_SetErrCode(-0x132);
		MWSFSVM_Error("E20010703E MWSFCRE_DestroySfd: ");
	}
}

void MWSFCRE_SetCondSfd(MwsfdHn mwply, MwsfdCrePrm* cprm, s32 dispcycle, s32 latency)
{
	void* sfd;
	f64 x;
	s32 cond;

	sfd = mwply->sfd;
	SFD_SetCond(sfd, 8, 0);
	SFD_SetCond(sfd, 1, 1);
	SFD_SetCond(sfd, 0, 0);
	SFD_SetCond(sfd, 0x17, 4);
	x    = 0.5 + (f64)(dispcycle * latency * 1000);
	cond = ((f64)(s32)x > x) ? (s32)x - 1 : (s32)x;
	SFD_SetCond(sfd, 0x2D, cond);
	SFD_SetCond(sfd, 0x2C, cond);
	SFD_SetCond(sfd, 0x2A, cond);
	SFD_SetCond(sfd, 0xF, 2);
	SFD_SetCond(sfd, 0x33, 0);
	SFD_SetCond(sfd, 0xE, 0);
	SFD_SetCond(sfd, 0x1C, 0);
	SFD_SetMpvCond(sfd, 5, 0);
}

s32 MWSFCRE_ResetSfdHn(MwsfdHn mwply)
{
	void* sfd;

	sfd = mwply->sfd;
	if (SFD_Stop(sfd) != 0) {
		MWSFSVM_Error("E0203261: MWSFCRE_ResetSfdHn: SFD_Stop() failed.");
		return -1;
	}
	if (SFD_SetErrFn(sfd, MWSFLIB_SfdErrFunc, mwply) != 0) {
		MWSFLIB_SetErrCode(-0x12F);
		MWSFSVM_Error("E0203262: MWSFCRE_ResetSfdHn: SFD_SetErrFn() failed.");
		return -1;
	}
	mwsfcre_AttachPicUsrBuf(mwply);
	return 0;
}

CriStream* mwsfcre_CreateSj(MwsfdHn mwply)
{
	return fn_80221300(mwply->sjbuf, mwply->sjbufsize, mwply->sjxsize);
}

MwsfdHn mwPlyCreateSofdec(MwsfdCrePrm* cprm)
{
	MwsfdLibWork* lib;
	MwsfdHn mwply;
	void* sfd;
	void* sfx;
	s32 i;
	s32 stmbuf;
	s32 unk18;
	s32 unk14;
	s32 unk10;
	s32 adxtwk;
	s32 adxtbuf;

	if (cprm == NULL) {
		MWSFSVM_Error("E1122612 mwPlyCreateSofdec : cprm is NULL.");
		return NULL;
	}
	if (mwsfcre_IsOkCprm(cprm) != 1) {
		return NULL;
	}
	lib = MWSFLIB_GetLibWorkPtr();
	for (i = 0; i < MWSFD_MAX_HN; i++) {
		mwply = &lib->objs[i];
		if (mwply->used == 0) {
			break;
		}
	}
	if (i == MWSFD_MAX_HN) {
		MWSFLIB_SetErrCode(-0xB);
		MWSFSVM_Error("W2000 mwPlyCreateSofdec:can't create handle");
		return NULL;
	}
	if (mwsfcre_IsOkUsrMalloc(cprm) == -1) {
		MWSFSVM_Error("E2053006 mwPlyCreateSofdec: Didn't set malloc/free func.");
		return NULL;
	}
	if (mwply != NULL) {
		memset(mwply, 0, sizeof(MwsfdObj));
	}
	mwsfcre_InitMemMng(mwply, cprm);
	sfd        = mwsfcre_CreateSfd(mwply, cprm);
	mwply->sfd = sfd;
	if (mwply->sfd == NULL) {
		MWSFSVM_Error("E2012 mwPlyCreate:can't create SFD");
		mwSfdDestroy(mwply);
		return NULL;
	}
	mwsfcre_AttachPicUsrBuf(mwply);
	mwsfcre_CalcWorkStmBuf(cprm, &stmbuf, &unk18, &unk14, &unk10, &adxtwk, &adxtbuf);
	MWSFCRE_SetCondSfd(mwply, cprm, lib->dispcycle, lib->latency);
	mwply->sji = mwsfcre_CreateSj(mwply);
	if (mwply->sji == NULL) {
		MWSFSVM_Error("E2013 mwPlyCreate:can't create SJ");
		mwSfdDestroy(mwply);
		return NULL;
	}
	mwply->sjmem = fn_80220A04(NULL, 0);
	if (mwply->sjmem == NULL) {
		MWSFSVM_Error("E2020 mwPlyCreate:can't create SJ");
		mwSfdDestroy(mwply);
		return NULL;
	}
	mwply->vtbl       = &mwsfcre_vtbl;
	mwply->stmbufsize = stmbuf;
	mwply->cprm       = *cprm;
	mwply->unk3C      = 1;
	mwply->unk68      = 0;
	mwply->stat       = 0;
	mwply->unk50      = cprm->compo_mode;
	if (SFD_GetTrHn(sfd, 3, &mwply->adxt) != 0) {
		mwply->adxt = NULL;
	}
	mwply->unk6C     = 1;
	mwply->unk70     = 0;
	mwply->unk71     = 0;
	mwply->pausesw   = 0;
	mwply->unk73     = 0;
	mwply->reqsvrbdr = 0;
	MWSFSVR_SetHnMwplySvrFlg(mwply, 0);
	MWSFSVR_SetHnSfdSvrFlg(mwply, 0);
	mwply->frmsync = 0;
	mwply->unk84   = 0;
	mwply->stm     = MWSTM_Create(mwply->sji);
	if (mwply->stm == NULL) {
		mwSfdDestroy(mwply);
		return NULL;
	}
	MWSFPLY_SetFlowLimit(mwply);
	mwply->lsc   = LSC_Create(mwply->sji);
	mwply->unk74 = 0;
	LSC_SetStmHndl(mwply->lsc, mwply->stm);
	if (mwsfcre_MallocCompoWork(mwply) == -1) {
		mwSfdDestroy(mwply);
		return NULL;
	}
	sfx = MWSFSFX_Create(mwply->sfxwk, mwply->sfxwksize, cprm->max_width, cprm->max_height);
	if (sfx == NULL) {
		MWSFSVM_Error("E201185: can't create SfxHn");
		mwSfdDestroy(mwply);
		return NULL;
	}
	mwply->sfx = sfx;
	MWSFSFX_SetCompoMode(mwply, mwply->cprm.compo_mode);
	mwply->ainfsj = MWSFTAG_CreateAinfSj(mwply);
	if (MWSFTAG_SetAinfSj(mwply) != 0) {
		MWSFSVM_Error("E201212 mwPlyCreate: can't set AddInfSJ");
		mwSfdDestroy(mwply);
		return NULL;
	}
	MWSFTAG_InitTagInf(mwply);
	mwply->used = 1;
	return mwply;
}

s32 mwsfcre_IsOkUsrMalloc(MwsfdCrePrm* cprm)
{
	MwsfdLibWork* lib;
	s32 ret;

	lib = MWSFLIB_GetLibWorkPtr();
	ret = 0;
	if (cprm->work == NULL) {
		if (lib->mallocfn == NULL) {
			ret = -1;
		}
		if (lib->freefn == NULL) {
			ret = -1;
		}
	}
	return ret;
}

void mwsfcre_InitMemMng(MwsfdHn mwply, MwsfdCrePrm* cprm)
{
	s32 i;

	mwply->orgbuf    = cprm->work;
	mwply->orgsize   = cprm->wksize;
	mwply->orgptr    = cprm->work;
	mwply->orgused   = 0;
	mwply->malloccnt = 0;
	for (i = 0; i < MWSFD_MAX_MALLOC; i++) {
		mwply->malloctbl[i] = NULL;
	}
}

s32 mwsfcre_IsOkCprm(MwsfdCrePrm* cprm)
{
	s32 ret;

	ret = 1;
	if (cprm->buffmt != 0 && cprm->buffmt != 3) {
		MWSFSVM_Error("E3012102: Buffer format is invalid.");
		ret = 0;
	}
	return ret;
}

s32 mwsfcre_MallocCompoWork(MwsfdHn mwply)
{
	MwsfdCrePrm* cprm;
	s32 size;
	void* work;
	void* buf;

	cprm = &mwply->cprm;
	size = MWSFSFX_CalcHnWorkSiz(cprm->max_width, cprm->max_height);
	work = MWSFD_Malloc(mwply, size);
	if (work == NULL) {
		MWSFSVM_Error("E2053003: not enough work: sfx_wk");
		mwsfcre_AllFree(mwply);
		return -1;
	}
	mwply->sfxwk     = work;
	mwply->sfxwksize = size;
	if (MWSFTAG_IsUseAinfSj(cprm) == 1) {
		buf = MWSFD_Malloc(mwply, MWSFCRE_AINFBUF_SIZE);
		if (buf == NULL) {
			MWSFSVM_Error("E2053004: not enough work: ainfsj_buf");
			mwsfcre_AllFree(mwply);
			return -1;
		}
		mwply->ainfbuf     = buf;
		mwply->ainfbufsize = MWSFCRE_AINFBUF_SIZE;
	} else {
		mwply->ainfbuf     = NULL;
		mwply->ainfbufsize = 0;
	}
	return 0;
}

/* The handle comes in untyped, as the interface table passes it; the
 * conversion is what makes every inlined copy in mwPlyCreateSofdec move it
 * to a new register first (VERIFIED by objdiff). */
void mwSfdDestroy(void* mwply)
{
	MwsfdHn mwsfd;

	mwsfd = (MwsfdHn)mwply;
	if (mwsfd == NULL) {
		return;
	}
	mwSfdStopDec(mwsfd);
	mwsfd->used = 0;
	MWSFTAG_DestroyAinfSj(mwsfd);
	if (mwsfd->sfx != NULL) {
		MWSFSFX_Destroy(mwsfd->sfx);
	}
	if (mwsfd->lsc != NULL) {
		fn_8021FF7C(mwsfd->lsc);
	}
	if (mwsfd->stm != NULL) {
		MWSTM_Destroy(mwsfd->stm);
	}
	if (mwsfd->sji != NULL) {
		mwsfd->sji->vtbl->destroy(mwsfd->sji);
	}
	if (mwsfd->sjmem != NULL) {
		mwsfd->sjmem->vtbl->destroy(mwsfd->sjmem);
	}
	if (mwsfd->sfd != NULL) {
		MWSFCRE_DestroySfd(mwsfd->sfd);
	}
	MWSST_Destroy(&mwsfd->sst);
	mwsfcre_AllFree(mwsfd);
	if (mwsfcre_GetMallocCnt(mwsfd) != 0) {
		MWSFSVM_Error("E2053005: forgot free.");
	}
	memset(mwsfd, 0, sizeof(MwsfdObj));
	mwsfd->used = 0;
	mwsfd->vtbl = &mwsfcre_vtbl;
}

void mwPlyGetHdrInf(u8* buf, s32 len, MwsfdHdrInf* hdrinf)
{
	MwsfdHdrInf hi;
	MwsfcreSfhInf sfh;

	if (buf == NULL || hdrinf == NULL) {
		MWSFSVM_Error("E204161: mwPlyGetHdrInf(): NULL pointer");
		return;
	}
	if (len <= 0) {
		MWSFSVM_Error("E204162: mwPlyGetHdrInf(): bufsize error");
		return;
	}
	memset(&hi, 0, sizeof(hi));
	SFD_AnalyCreInf(buf, len, &sfh);
	if (sfh.unk0 == 0 || sfh.unk1 == 0) {
		*hdrinf          = hi;
		hdrinf->playable = 0;
		return;
	}
	hi.ftype  = mwsfcre_DecideFtypeByHdrInf(&sfh);
	hi.width  = sfh.width;
	hi.height = sfh.height;
	hi.unk10  = sfh.unk20;
	hi.unk14  = sfh.unk2C;
	hi.unk18  = sfh.unk28;
	MWSFFRM_AnalyTotalFrmNum(buf, len, &hi);
	hi.playable = mwsfdcre_IsPlayableByHdrInf(&hi);
	*hdrinf     = hi;
}

s32 mwsfcre_DecideFtypeByHdrInf(MwsfcreSfhInf* sfh)
{
	s32 ftype;

	ftype = 0;
	if (sfh->unk4 == 0) {
		if (sfh->unk8 != 0 && sfh->unkC == 0) {
			ftype = 2;
		}
	} else if (sfh->unkC == 0) {
		ftype = 3;
	} else {
		ftype = 1;
	}
	return ftype;
}

s32 mwsfdcre_IsPlayableByHdrInf(MwsfdHdrInf* hdrinf)
{
	if (hdrinf->ftype == 0) {
		return 0;
	}
	if (hdrinf->width * hdrinf->height > 0x65400) {
		return 0;
	}
	return 1;
}

void mwPlySetMallocFn(
    void* (*mallocfn)(void* obj, s32 size), void (*freefn)(void* obj, void* ptr), void* obj)
{
	MwsfdLibWork* lib;

	lib            = MWSFLIB_GetLibWorkPtr();
	lib->mallocfn  = mallocfn;
	lib->freefn    = freefn;
	lib->mallocobj = obj;
}

void* MWSFD_Malloc(MwsfdHn mwply, s32 size)
{
	void* ptr;

	if (mwply->malloccnt >= MWSFD_MAX_MALLOC) {
		MWSFSVM_Error("E2053001 MWSFD_Malloc: cnt over.");
		return NULL;
	}
	if (size < 0) {
		return NULL;
	}
	if (mwply->orgbuf != NULL) {
		ptr = mwsfcre_OrgMalloc(mwply, size);
	} else {
		ptr = mwsfcre_UsrMalloc(size);
	}
	if (ptr != NULL) {
		mwply->malloctbl[mwply->malloccnt] = ptr;
		mwsfcre_IncMallocCnt(mwply);
	}
	return ptr;
}

void* mwsfcre_OrgMalloc(MwsfdHn mwply, s32 size)
{
	void* ptr;

	if ((u32)(mwply->orgused + size) > (u32)mwply->orgsize) {
		ptr = NULL;
	} else {
		ptr = mwply->orgptr;
		mwply->orgptr += size;
		mwply->orgused += size;
	}
	return ptr;
}

void* mwsfcre_UsrMalloc(s32 size)
{
	MwsfdLibWork* lib;

	lib = MWSFLIB_GetLibWorkPtr();
	return lib->mallocfn(lib->mallocobj, size);
}

void MWSFD_Free(MwsfdHn mwply, void* ptr)
{
	if (mwply->orgbuf != NULL) {
		mwsfcre_OrgFree(mwply, ptr);
	} else {
		mwsfcre_UsrFree(ptr);
	}
	mwsfcre_DecMallocCnt(mwply);
}

void mwsfcre_OrgFree(MwsfdHn mwply, void* ptr) { }

void mwsfcre_UsrFree(void* ptr)
{
	MwsfdLibWork* lib;

	lib = MWSFLIB_GetLibWorkPtr();
	lib->freefn(lib->mallocobj, ptr);
}

void mwsfcre_AllFree(MwsfdHn mwply)
{
	s32 i;
	s32 no;
	void* ptr;

	for (i = 0; i < MWSFD_MAX_MALLOC; i++) {
		no  = MWSFD_MAX_MALLOC - 1 - i;
		ptr = mwply->malloctbl[no];
		if (ptr != NULL) {
			MWSFD_Free(mwply, ptr);
			mwply->malloctbl[no] = NULL;
		}
	}
}

void mwsfcre_IncMallocCnt(MwsfdHn mwply)
{
	mwply->malloccnt++;
}

void mwsfcre_DecMallocCnt(MwsfdHn mwply)
{
	mwply->malloccnt--;
}

s32 mwsfcre_GetMallocCnt(MwsfdHn mwply)
{
	return mwply->malloccnt;
}
