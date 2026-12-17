#include "movieD/movie_manager.h"

// MovieManager: one Sofdec movie decoded through the handle's interface table
// and copied into a RenderWare texture each frame.
//
// Boundary: .text 0xB4-0x8E8 and .rodata 0x0-0x8 (the two display rates).
// The module prolog unit ends at 0xB4. The unit ends at 0x8E8 because none of
// these methods is ever inlined into the MOVIE_PLAYSUB code that follows,
// although that code calls several of them and inlines its own methods
// freely, while inside this range UsrLoadMvFrmFx/bekiUp and StopMovie/
// ReleaseMovie are inlined into their later callers (VERIFIED by the inlining
// pattern; the file name is UNKNOWN).
//
// Names: the PS2 MOVIE.BIN overlay has these methods in the same order with
// the same call structure (CORROBORATED). 0xB4 and 0xB8 are two empty methods
// where the PS2 build has StopDMA_for_PS2 and DispDebugInfo (HYPOTHESIS).

extern "C" {
void* memset(void* dst, int c, size_t n);
char* strcpy(char* dst, const char* src);
}

struct RwEngineMemoryFuncs {
	u8 pad0[0x134];
	void* (*rwmalloc)(size_t size);
	void (*rwfree)(void* p);
};

extern "C" {
extern RwEngineMemoryFuncs* lbl_8042C9A4; // RwEngineInstance

RwRaster* fn_801A19D4(s32 width, s32 height, s32 depth, s32 flags); // RwRasterCreate
RwTexture* fn_801A4874(RwRaster* raster);                           // RwTextureCreate
u8* fn_801A1AC8(RwRaster* raster, u8 level, s32 lockMode);          // RwRasterLock
void fn_801A16A0(RwRaster* raster);                                 // RwRasterUnlock
void fn_801A491C(RwTexture* texture);                               // RwTextureDestroy
void fn_801A173C(RwRaster* raster);                                 // RwRasterDestroy

// movieD CRI units (their CRI names in comments).
s32 fn_17_510C0(MwsfdHn hn, MwsfdFrmObj* frm);           // mwPlyGetCurFrm
void fn_17_504E8(MwsfdHn hn);                            // mwPlyRelCurFrm
void fn_17_537E8(MwsfdHn hn, s32 width, s32 height);     // mwPlyFxSetOutBufSize
void fn_17_53DE4(MwsfdHn hn, MwsfdFrmObj* frm, u8* out); // mwPlyFxCnvFrmARGB8888
s32 fn_17_57910(MwsfdCrePrm* cprm);                      // mwPlyCalcWorkCprmSfd
MwsfdHn fn_17_551D0(MwsfdCrePrm* cprm);                  // mwPlyCreateSofdec
void fn_17_58118(void);                                  // mwPlyFinishSfdFx
void fn_17_58384(MwsfdInitPrm* iprm);                    // mwPlyInitSfdFx
}

#define RwMalloc(size) (lbl_8042C9A4->rwmalloc(size))
#define RwFree(p)      (lbl_8042C9A4->rwfree(p))

enum { MWE_PLY_STAT_PLAYEND = 3, MWE_PLY_STAT_ERROR = 4 };

MovieManager::MovieManager()
{
	mTexture = NULL;
	mRaster  = NULL;
	unk10    = 0;
	mSound   = 0;
	mSound2  = 0;
	unk08    = 0;
	unk0C    = 0;
}

MovieManager::~MovieManager()
{
	StopMovie();
	ReleaseMovie();
	if (mTexture != NULL) {
		fn_801A491C(mTexture);
	} else if (mRaster != NULL) {
		fn_801A173C(mRaster);
	}
}

void MovieManager::ap_mwply_err_func(void* obj, char* msg)
{
	while (TRUE) {
	}
}

int MovieManager::EntryMovie(char* fname, int sound)
{
	MovieSfdInfo* info = &mInfo;

	memset(info, 0, sizeof(MovieSfdInfo));
	info->hn    = NULL;
	info->unkEC = 1;
	info->unkE8 = 0;
	strcpy(info->fname, fname);

	MwsfdInitPrm* iprm = &info->iprm;
	memset(iprm, 0, sizeof(MwsfdInitPrm));
	if (MODESWITCH_GET(0x11) == 2) {
		iprm->vhz = 50.0f;
	} else {
		iprm->vhz = 59.94f;
	}
	iprm->disp_cycle   = 1;
	iprm->disp_latency = 1;
	iprm->dec_svr      = 0;
	fn_17_58384(iprm);

	if (sound != 0 && MODESWITCH_GET(0x12) == 2) {
		mSound2 = 1;
	} else {
		mSound2 = 0;
	}
	return 1;
}

int MovieManager::ReleaseMovie()
{
	fn_17_58118();
	return 1;
}

int MovieManager::StartMovie(MovieCPRMInfo* info, int sound)
{
	MwsfdCrePrm* cprm = &mInfo.cprm;

	memset(cprm, 0, sizeof(MwsfdCrePrm));
	if (info != NULL) {
		cprm->compo_mode   = info->compo_mode;
		cprm->ftype        = info->ftype;
		cprm->max_bps      = info->max_bps;
		cprm->max_width    = info->max_width;
		cprm->max_height   = info->max_height;
		cprm->nfrm_pool_wk = info->nfrm_pool_wk;
	} else {
		cprm->compo_mode   = 0;
		cprm->ftype        = 1;
		cprm->max_bps      = 6000000;
		cprm->max_width    = 0x200;
		cprm->max_height   = 0x200;
		cprm->nfrm_pool_wk = 3;
	}
	cprm->max_stm = 1;
	cprm->wksize  = fn_17_57910(cprm);
	cprm->work    = RwMalloc(cprm->wksize);
	if (cprm->work == NULL) {
		while (TRUE) {
		}
	}
	mInfo.work = cprm->work;

	MwsfdHn hn = fn_17_551D0(cprm);
	if (hn == NULL) {
		RwFree(mInfo.work);
		while (TRUE) {
		}
	}
	mInfo.hn = hn;

	if (sound == 1 && MODESWITCH_GET(0x12) == 2) {
		mSound = 1;
	} else {
		mSound = 0;
	}
	if (mSound == 0) {
		mInfo.unkF0 = NULL;
	}
	hn->vtbl->StartFname(hn, mInfo.fname);
	return 1;
}

int MovieManager::StopMovie()
{
	mInfo.hn->vtbl->Destroy(mInfo.hn);
	mInfo.hn = NULL;
	if (mInfo.unkF0 != NULL) {
		RwFree(mInfo.unkF0);
		mInfo.unkF0 = NULL;
	}
	RwFree(mInfo.work);
	return 1;
}

void MovieManager::PauseMovie(int sw)
{
	mInfo.hn->vtbl->Pause(mInfo.hn, sw);
}

int MovieManager::ExecMovie()
{
	MwsfdFrmObj frm;

	fn_17_510C0(mInfo.hn, &frm);
	if (frm.bufadr != NULL) {
		UsrLoadMvFrmFx(&frm);
		mInfo.frm = frm;
		fn_17_504E8(mInfo.hn);
	}

	s32 stat = mInfo.hn->vtbl->GetStat(mInfo.hn);
	if (stat == MWE_PLY_STAT_PLAYEND || stat == MWE_PLY_STAT_ERROR) {
		return 0;
	}
	mInfo.stat = stat;
	return 1;
}

int MovieManager::bekiUp(int n)
{
	if (n <= 0) {
		return 0;
	}

	int i = 0;
	while (n > (1 << i)) {
		i++;
	}
	return 1 << i;
}

void MovieManager::UsrLoadMvFrmFx(MwsfdFrmObj* frm)
{
	if (mTexture == NULL) {
		mRaster    = fn_801A19D4(bekiUp(frm->width), bekiUp(frm->height), 32, 4);
		mTexture   = fn_801A4874(mRaster);
		u8* pixels = fn_801A1AC8(mRaster, 0, 9);
		memset(pixels, 0, mRaster->stride * mRaster->height);
		fn_801A16A0(mRaster);
	}

	u8* out = fn_801A1AC8(mRaster, 0, 9);
	fn_17_537E8(mInfo.hn, mInfo.cprm.max_width, mInfo.cprm.max_height);
	fn_17_53DE4(mInfo.hn, frm, out);
	fn_801A16A0(mRaster);
}

void MovieManager::DispDebugInfo() { }

void MovieManager::StopDMA_for_PS2() { }
