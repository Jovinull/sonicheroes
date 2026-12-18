/*
 * CRI MPEG system stream parser library (MPSLIB) for movieD.
 *
 * Initializes the MPS parser library and its handle table in a work area
 * supplied by the caller, creates and destroys parser handles, and keeps the
 * error state of the library and of each handle. The MPS_*, MPSLIB_* and
 * mpslib_* function names and their order are CORROBORATED by the PS2 build
 * symbols (the GameCube code emits them in reverse order); the variable
 * names are inferred from use (UNKNOWN in the PS2 build).
 */
#include "types.h"
#include "cri/mps.h"

/* MPSLIB_SetErr codes. */
#define MPSLIB_ERR_SETERRFN  0xFF020101
#define MPSLIB_ERR_GETERRINF 0xFF020102
#define MPSLIB_ERR_DESTROY   0xFF020103

/* Library work area (0x10 bytes and one handle per parser). */
typedef struct MpsLibWork {
	MpsErrInf err; /* 0x00 (library errors) */
	s32 nhn;       /* 0x0C */
	MpsObj hn[1];  /* 0x10 */
} MpsLibWork;

void UTY_MemsetDword(void* dst, s32 val, u32 n);

static MpsLibWork* mpslib_libwork;
static const char* mpslib_vstr;
static MPS mpslib_hn;

s32 mpslib_InitLibWork(s32 nhn, void* work);
void mpslib_InitErr(MpsErrInf* err);
void mpslib_SetErrSub(MpsErrInf* err, s32 code);
void mpslib_SetErrFnSub(MpsErrInf* err, MpsErrFn fn, void* obj);
MPS mpslib_SearchFreeHn(void);
MPS mpslib_InitHn(MPS mps);
void mpslib_InitPack(MpsPackHd* pack);
void mpslib_InitSys(MpsSysHd* sys);
void mpslib_InitPket(MpsPketHd* pket);

const char* MPS_GetVersionStr(void)
{
	return "\nCRI MPS/GC Ver.1.669 Build:May  9 2003 15:17:49\n";
}

s32 MPS_Init(s32 nhn, void* work)
{
	mpslib_vstr = MPS_GetVersionStr();
	if (mpslib_InitLibWork(nhn, work) != 0) {
		return -1;
	}
	MPSDEC_Init();
	MPSGET_Init();
	return 0;
}

s32 mpslib_InitLibWork(s32 nhn, void* work)
{
	s32 i;
	MPS mps;

	mpslib_libwork = work;
	UTY_MemsetDword(work, 0, (sizeof(MpsLibWork) + (nhn - 1) * sizeof(MpsObj)) / 4);
	mpslib_InitErr(&mpslib_libwork->err);
	mpslib_libwork->nhn = nhn;
	mps                 = mpslib_libwork->hn;
	for (i = 0; i < nhn; i++) {
		mps[i].stat = MPS_STAT_FREE;
	}
	return 0;
}

void MPS_Finish(void)
{
	MPS mps;
	s32 i;
	s32 nhn;

	nhn = mpslib_libwork->nhn;
	mps = mpslib_libwork->hn;
	for (i = 0; i < nhn; mps++, i++) {
		if (mps->stat != MPS_STAT_FREE) {
			MPS_Destroy(mps);
		}
	}
	MPSDEC_Finish();
	MPSGET_Finish();
}

void mpslib_InitErr(MpsErrInf* err)
{
	err->fn   = NULL;
	err->obj  = NULL;
	err->code = 0;
}

void MPSLIB_InitErrInf(MpsErrInf* err)
{
	err->fn   = NULL;
	err->obj  = NULL;
	err->code = 0;
}

s32 MPSLIB_SetErr(MPS mps, s32 code)
{
	if (mps == NULL) {
		mpslib_SetErrSub(&mpslib_libwork->err, code);
	} else {
		mpslib_SetErrSub(&mps->err, code);
	}
	return code;
}

void mpslib_SetErrSub(MpsErrInf* err, s32 code)
{
	err->code = code;
	if (code != 0 && err->fn != NULL) {
		err->fn(err->obj, code);
	}
}

s32 MPS_SetErrFn(MPS mps, MpsErrFn fn, void* obj)
{
	if (mps == NULL) {
		mpslib_SetErrFnSub(&mpslib_libwork->err, fn, obj);
	} else {
		if (MPSLIB_CheckHn(mps) != 0) {
			return MPSLIB_SetErr(NULL, MPSLIB_ERR_SETERRFN);
		}
		mpslib_SetErrFnSub(&mps->err, fn, obj);
	}
	return 0;
}

void mpslib_SetErrFnSub(MpsErrInf* err, MpsErrFn fn, void* obj)
{
	err->fn  = fn;
	err->obj = obj;
}

s32 MPS_GetErrInf(MPS mps, MpsErrInf* inf)
{
	if (mps == NULL) {
		*inf = mpslib_libwork->err;
	} else {
		if (MPSLIB_CheckHn(mps) != 0) {
			return MPSLIB_SetErr(NULL, MPSLIB_ERR_GETERRINF);
		}
		*inf = mps->err;
	}
	return 0;
}

s32 MPSLIB_CheckHn(MPS mps)
{
	mpslib_hn = mps;
	if (mps == NULL) {
		return -1;
	}
	if (mps->stat == MPS_STAT_FREE) {
		return -1;
	}
	return 0;
}

MPS MPS_Create(void)
{
	MPS mps;

	mps = mpslib_SearchFreeHn();
	if (mps == NULL) {
		return NULL;
	}
	return mpslib_InitHn(mps);
}

MPS mpslib_SearchFreeHn(void)
{
	MPS mps;
	s32 i;

	mps = mpslib_libwork->hn;
	for (i = 0; i < mpslib_libwork->nhn; i++, mps++) {
		if (mps->stat == MPS_STAT_FREE) {
			return mps;
		}
	}
	return NULL;
}

MPS mpslib_InitHn(MPS mps)
{
	UTY_MemsetDword(mps, 0, sizeof(MpsObj) / 4);
	mps->stat = MPS_STAT_USED;
	mpslib_InitErr(&mps->err);
	mps->lenfld = 2;
	mpslib_InitPack(&mps->pack);
	mpslib_InitSys(&mps->lastsys);
	mpslib_InitSys(&mps->sys[0]);
	mpslib_InitSys(&mps->sys[1]);
	mpslib_InitSys(&mps->sys[2]);
	mpslib_InitPket(&mps->pket);
	return mps;
}

void mpslib_InitPack(MpsPackHd* pack)
{
	pack->mpeg1   = -1;
	pack->scr     = -1;
	pack->muxrate = -1;
}

void mpslib_InitSys(MpsSysHd* sys)
{
	sys->hdlen     = -1;
	sys->ratebound = -1;
	sys->nastm     = -1;
	sys->nvstm     = -1;
	sys->fixed     = -1;
	sys->csps      = -1;
	sys->alock     = -1;
	sys->vlock     = -1;
}

void mpslib_InitPket(MpsPketHd* pket)
{
	pket->stmid   = -1;
	pket->type    = -1;
	pket->ch      = -1;
	pket->pketlen = -1;
	pket->bufsiz  = -1;
	pket->pts     = -1;
	pket->dts     = -1;
	pket->len     = -1;
}

s32 MPS_Destroy(MPS mps)
{
	if (MPSLIB_CheckHn(mps) != 0) {
		return MPSLIB_SetErr(NULL, MPSLIB_ERR_DESTROY);
	}
	mps->stat = MPS_STAT_FREE;
	return 0;
}
