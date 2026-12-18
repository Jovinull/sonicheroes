#include "movieD/movie_manager.h"
#include "game/mobject.h"

// MOVIE_PLAYSUB: the story-movie sequence, the movie select screen and the
// small staff-roll movies, plus the MoviePlay hooks main.dol calls into this
// module through (registered by the global object's constructor).
//
// Boundary: .text 0x8E8-0x29D0, the module's only .ctors entry, .rodata
// 0x8-0x80, .data 0x18-0x108 and .bss 0x10-0x60 (VERIFIED by the references
// of these functions; data 0x0-0x18 and bss 0x0-0x10 belong to no unit dtk
// can name). The next unit (0x29D0) is the staff-roll/select cluster these
// methods call into. File name: the PS2 MOVIE.BIN overlay has a static
// initializer record for moviePlaySub.cpp, and this unit owns the module's
// only static initializer (CORROBORATED).
//
// Names: the PS2 MOVIE.BIN overlay has these methods in the same order with
// the same call structure (CORROBORATED); there the global object is called
// MoviePlaySub, a name main.dol uses for another object, so it keeps its dtk
// label here. On the GameCube IsDolby returns 0.

// ---------------------------------------------------------------------------
// RenderWare (main DOL)

struct RsGlobalType {
	const char* appName;
	s32 maximumWidth;
	s32 maximumHeight;
};

extern "C" {
extern RsGlobalType RsGlobal;
extern RwRGBA lbl_8042AEB0; // camera clear colour

void fn_8019CF28(RwCamera* camera, RwRGBA* colour, s32 mode); // RwCameraClear
void fn_8019CFB8(RwCamera* camera, s32 value);
void fn_8019CC28(RwCamera* camera);     // RwCameraBeginUpdate
void fn_8019CC00(RwCamera* camera);     // RwCameraEndUpdate
void fn_80194234(s32 state, s32 value); // RwRenderStateSet
void RsCameraShowRaster(RwCamera* camera);
}

// ---------------------------------------------------------------------------
// Game (main DOL)

enum MVBUF_TYPE { MVBUF_TYPE_DEFAULT, MVBUF_TYPE_SMALL };

struct MOVIE_LIST {
	const char* filename; // 0x00
	s32 eventNumber;      // 0x04
	s32 width;            // 0x08
	s32 height;           // 0x0C
	MVBUF_TYPE type;      // 0x10
	s32 staffroll;        // 0x14 (the movie ends a story: the staff roll follows)
};

// main.dol's MoviePlaySub object (0x10 bytes).
class MOVIE_PLAY : public MObject
{
public:
	s32 movieNo; // 0x04
	s32 retry;   // 0x08
	s32 unk0C;   // 0x0C

	static MOVIE_LIST MovieLists[29];
};

// The hooks main.dol calls (its MoviePlay object).
struct MOVIE_PLAY_HOOKS {
	void (*Initialize)(void);
	void (*Finalize)(void);
	void (*LoopExec)(void);
	void (*Stop)(void);
	void (*Cansel)(void);
};

class THeapCtrl
{
public:
	void* Malloc(u32 size);
};

extern "C" THeapCtrl* lbl_8042C148; // the task heap

class TObject
{
public:
	TObject(TObject* parent);

	static void* operator new(size_t size);
	void Kill() { flags |= 1; }

	void* vtbl; // 0x00
	u16 flags;  // 0x04
	u8 pad06[0x28 - 0x06];
};

inline void* TObject::operator new(size_t size)
{
	return lbl_8042C148->Malloc(size);
}

// main.dol's per-controller state array (0x4C bytes each); only the fields
// used here are named.
struct GAME_PAD_STATE {
	u8 pad00[0x18];
	s32 unk18[6];   // 0x18
	u8 pad30[0x18]; // 0x30
	u8 key[4];      // 0x48 (what repCheck_D reads)
};

extern "C" {
extern MOVIE_PLAY MoviePlaySub;
extern MOVIE_PLAY_HOOKS MoviePlay;
extern TObject* lbl_8042C110;
extern u8 StoryManage[];
extern s32 lbl_802408F8;
extern GAME_PAD_STATE lbl_8029BBD0[];
extern u8 lbl_8029C2E4[];
extern u8 lbl_80303EC8[];

void InitializeMoviePlaySub(void* owner, s32 event, void** rasters);
void FinalizeMoviePlaySub(void* owner);
void RenderMovieSubtitles(void* owner, s32 frame);
s32 repCheck_D(void* pad, u32 key, s32 repTime, s32 repInt);
void MakeGameKeyData(void);
s32 CheckSoftReset(s32 mode);
s32 fn_801383F0(void* story);
void fn_80138704(void* story);
void StepMovieSeq__11STORYMANAGEFv(void* story, s32 movieNo);
void fn_800184C8(TObject* task);
void fn_800CB95C(void);
void fn_800CCC6C(const char* music);
s32 fn_800CB5BC(void);
void fn_800D5488(f32 x, f32 y, f32 w, f32 h, RwRaster* raster, RwRGBA* colour);
void fn_8001D718(void);
void fn_80016BBC(void* task);
void fn_80016AD8(void* task);
void fn_80177C50(void);
void fn_80159754(void* world);
void fn_800A92CC(void* obj, s32 a, s32 b);
void fn_801306BC(void);
void fn_8013057C(void);
s32 fn_80130484(void);
void fn_8020577C(void);
void fn_80205624(void);
void fn_800CD05C(void);
void fn_800CD138(void);
void fn_8016EF70(void);
void fn_8016F084(void);
}

void njPrint2(int loc, const char* fmt, ...);
void njPrintColor(unsigned int colour);
void RemoveLangMessage();
void OnLangChange();
void fn_800A7594();
void fn_800A74BC(int mode);

#define GAME_PAD (lbl_8029BBD0[lbl_802408F8].key)

// ---------------------------------------------------------------------------
// The staff-roll unit of this module (0x29D0-0x87CC).

extern "C" {
void fn_17_4DB0(TObject* parent, f32* param);
void fn_17_4EB8(void);
void fn_17_4FC8(void);
extern s32 lbl_17_bss_68;
}

// ---------------------------------------------------------------------------
// Module data

struct MovieAdxStart {
	s32 movieNo;
	s32 frame;
	const char* music;
};

extern "C" {
// Placement of the small staff-roll movie.
s32 lbl_17_data_18    = -146;
s32 lbl_17_data_1C    = -74;
s32 lbl_17_data_20    = 256;
s32 lbl_17_data_24[2] = { 198, -1 }; // [1] is never read
extern void* lbl_17_data_188AC[];
extern void* lbl_17_data_39F8[];
extern void* lbl_17_data_8ECC[];
extern void* lbl_17_data_21F4C[];
extern void* lbl_17_data_EA40[];
extern void* lbl_17_data_139E4[];
extern void* lbl_17_data_1D058[];
// Subtitle tables per language.
void* lbl_17_data_2C[7] = {
	lbl_17_data_188AC,
	lbl_17_data_39F8,
	lbl_17_data_8ECC,
	lbl_17_data_21F4C,
	lbl_17_data_EA40,
	lbl_17_data_139E4,
	lbl_17_data_1D058,
};
// Staff-roll parameters; [3] is its length.
f32 lbl_17_data_48[4] = { 320.0f, 160.0f, 0.0f, 600.0f };
f32 lbl_17_data_58[5] = { 10920.0f, 12600.0f, 11820.0f, 12000.0f, 11040.0f };
s32 lbl_17_data_6C[5] = { 6000, 3300, 3600, 3120, 6000 };

s32 lbl_17_bss_10; // the movie volume, never set in this module
}

// The staff-roll fade colour. Only the first four bytes are used; the object
// fills the unit's .bss up to 0x60 (its size is a HYPOTHESIS). Defined after
// the global MOVIE_PLAYSUB, where retail places it.
struct MovieFadeColour {
	RwRGBA colour;
	u8 unk04[0x14];
};
extern "C" MovieFadeColour lbl_17_bss_48;

// ---------------------------------------------------------------------------

class MOVIE_PLAYSUB
{
public:
	MOVIE_PLAYSUB();
	~MOVIE_PLAYSUB();

	int IsDolby() const;
	void retryCover();
	void Stop();
	void Cansel();
	void checkStartAdx();
	void restartSmallMovie();
	int getNextStaffrollMovie(int movieNo, int start);
	void startMovieType(MVBUF_TYPE type);
	void selectLoop();
	static void _Draw2DSquare(f32 x, f32 y, f32 w, f32 h, RwRaster* raster, RwRGBA* colour);
	void Wait30FPS();
	int DefaultPlay(int playing);
	int Loop();
	void End();
	void Init();

	MovieManager* mMovie; // 0x00
	s32 mState;           // 0x04
	s32 mSelect;          // 0x08
	s32 unk0C;            // 0x0C
	TObject* mTask;       // 0x10
	s32 mStaffRoll;       // 0x14 (a small staff-roll movie is playing)
	s32 mLastFrame;       // 0x18
	s32 mMovieNo;         // 0x1C
	s32 mLastRoll;        // 0x20 (the final staff roll: every movie follows)
	s32 mTimer;           // 0x24
};

// ---------------------------------------------------------------------------
// MOVIE_PLAYSUB

extern "C" MOVIE_PLAYSUB lbl_17_bss_20;

static void MovieSubInitialize()
{
	lbl_17_bss_20.Init();
}

static void MovieSubFinalize()
{
	lbl_17_bss_20.End();
}

static void MovieSubLoopExec()
{
	lbl_17_bss_20.Loop();
}

static void MovieSubStop()
{
	lbl_17_bss_20.Stop();
}

static void MovieSubCansel()
{
	lbl_17_bss_20.Cansel();
}

MOVIE_PLAYSUB::MOVIE_PLAYSUB()
{
	MoviePlay.Initialize = MovieSubInitialize;
	MoviePlay.Finalize   = MovieSubFinalize;
	MoviePlay.LoopExec   = MovieSubLoopExec;
	MoviePlay.Stop       = MovieSubStop;
	MoviePlay.Cansel     = MovieSubCansel;
}

MOVIE_PLAYSUB::~MOVIE_PLAYSUB()
{
	MoviePlay.Initialize = NULL;
	MoviePlay.Finalize   = NULL;
	MoviePlay.LoopExec   = NULL;
	MoviePlay.Stop       = NULL;
	MoviePlay.Cansel     = NULL;
}

void MOVIE_PLAYSUB::Init()
{
	lbl_8029BBD0[0].unk18[0] = 1;
	lbl_8029BBD0[0].unk18[1] = 1;
	lbl_8029BBD0[0].unk18[2] = 1;
	lbl_8029BBD0[0].unk18[3] = 1;
	lbl_8029BBD0[0].unk18[4] = 1;
	lbl_8029BBD0[0].unk18[5] = 1;
	MoviePlaySub.DefaultSetUp();
	GetCurrentCameraPointer();
	fn_8016EF70();
	OnLangChange();
	fn_800CD138();
	mMovie = NULL;

	if (MODESWITCH_GET(0x28) == 2) {
		MoviePlaySub.movieNo = 24;
		fn_800CCC6C("SNG_E0404.adx");
		mTimer            = 1;
		lbl_17_data_48[3] = 12120.0f;
	} else {
		lbl_17_data_48[3] = lbl_17_data_58[fn_801383F0(StoryManage)];
		mTimer            = -1;
	}

	if (MoviePlaySub.movieNo >= 0) {
		mMovieNo         = MoviePlaySub.movieNo;
		MOVIE_LIST* list = &MOVIE_PLAY::MovieLists[MoviePlaySub.movieNo];
		mMovie           = new MovieManager;
		InitializeMoviePlaySub(this, list->eventNumber, lbl_17_data_2C);
		mMovie->EntryMovie((char*)list->filename, 0);
		unk0C = 0;
		startMovieType(list->type);
		mState = 0;
		fn_80205624();
		if (list->staffroll != 0) {
			mTask = new TObject(lbl_8042C110);
			fn_17_4FC8();
		} else {
			mTask = NULL;
		}
		mMovie->mInfo.hn->vtbl->SetOutVol(mMovie->mInfo.hn, lbl_17_bss_10);
	} else {
		mState  = 1;
		mSelect = 0;
		mTask   = NULL;
	}
	mStaffRoll = 0;
	mLastFrame = 0;
}

void MOVIE_PLAYSUB::End()
{
	FinalizeMoviePlaySub(this);
	if (mTask != NULL) {
		mTask->Kill();
		fn_80016BBC(lbl_8029C2E4);
		fn_17_4EB8();
		mTask = NULL;
	}
	fn_8020577C();
	fn_800CD05C();
	RemoveLangMessage();
	fn_8016F084();
	MoviePlaySub.DefaultCloseDown();
	MoviePlaySub.movieNo = -1;
	njPrintColor(-1);
}

int MOVIE_PLAYSUB::Loop()
{
	int playing;
	int ret = 0;

	if (MoviePlaySub.retry != 0) {
		retryCover();
	}
	fn_80016BBC(lbl_8029C2E4);
	MakeGameKeyData();

	switch (mState) {
		case 0:
		case 2:
			playing = mMovie->ExecMovie();
			break;
		case 4:
			if (mTask != NULL) {
				mTask->Kill();
				fn_80016BBC(lbl_8029C2E4);
				fn_17_4EB8();
				mTask = NULL;
			}
			fn_801306BC();
			mState = 5;
			break;
		case 6:
			fn_8013057C();
			if (MODESWITCH_GET(0x28) == 2) {
				lbl_8042C180->SetModeSwitch((MODESWITCH_ENUM)0x31, 1);
			}
			return 1;
		default:
			playing = 0;
			break;
	}

	switch (mState) {
		case 5:
			if (fn_80130484() == 0) {
				mState = 6;
			}
			Wait30FPS();
			break;
		default:
			ret = DefaultPlay(playing);
			break;
	}

	if (CheckSoftReset(3)) {
		fn_800A74BC(0);
	}
	return ret;
}

int MOVIE_PLAYSUB::DefaultPlay(int playing)
{
	int ret          = 0;
	RwCamera* camera = GetCurrentCameraPointer();

	fn_8019CF28(camera, &lbl_8042AEB0, 3);
	fn_8019CFB8(camera, 2);
	fn_8019CC28(camera);
	fn_80194234(6, 0);
	fn_80194234(8, 0);
	fn_80194234(3, 3);
	fn_80194234(4, 3);

	switch (mState) {
		case 0:
		case 2: {
			int skip;
			if (MOVIE_PLAY::MovieLists[MoviePlaySub.movieNo].staffroll != 0 || mStaffRoll != 0) {
				skip = 0;
			} else {
				skip = 1;
			}
			if (lbl_8042C180->unk38 != 5) {
				skip = 1;
			}
			u32 key = lbl_8042C180->unk38 == 5 ? 0x1000 : 0x1200;

			if (playing != 0 && !(skip && repCheck_D(GAME_PAD, key, 12, 1)) && mTimer != 0) {
				if (mTimer > 0) {
					mTimer--;
				}
				s32 rw, rh;
				s32 w, h;
				MovieManager* movie = mMovie;
				RwRaster* raster    = movie->mRaster;
				if (raster == NULL) {
					break;
				}

				if (mStaffRoll != 0) {
					w = lbl_17_data_20;
					h = lbl_17_data_24[0];
				} else {
					w = MOVIE_PLAY::MovieLists[MoviePlaySub.movieNo].width;
					h = MOVIE_PLAY::MovieLists[MoviePlaySub.movieNo].height;
				}
				if (w == 0) {
					w = movie->mInfo.frm.width;
				}
				if (h == 0) {
					h = movie->mInfo.frm.height;
				}
				f32 sx = (f32)w / (f32)movie->mInfo.frm.width;
				f32 sy = (f32)h / (f32)movie->mInfo.frm.height;
				rw     = raster->width;
				rh     = raster->height;

				if (mStaffRoll != 0) {
					u8 alpha;
					if (mTimer < 0 || mTimer > 60) {
						alpha = 255;
					} else {
						alpha = (s32)(255.0f * mTimer / 60.0f);
					}
					lbl_17_bss_48.colour.red        = lbl_17_bss_48.colour.green
					    = lbl_17_bss_48.colour.blue = lbl_17_bss_48.colour.alpha = alpha;
					_Draw2DSquare(lbl_17_data_18 + (RsGlobal.maximumWidth - w) / 2,
					    lbl_17_data_1C + (RsGlobal.maximumHeight - h) / 2, sx * rw, sy * rh,
					    mMovie->mRaster, &lbl_17_bss_48.colour);
				} else {
					_Draw2DSquare((RsGlobal.maximumWidth - w) / 2, (RsGlobal.maximumHeight - h) / 2,
					    sx * rw, sy * rh, raster, NULL);
				}

				fn_800A7594();
				if (mStaffRoll == 0) {
					RenderMovieSubtitles(this, mMovie->mInfo.frm.frameNo);
					fn_800A7594();
					if (lbl_8042C180->unk38 == 5) {
						checkStartAdx();
					}
				}
			} else {
				delete mMovie;
				mMovie = NULL;
				if (lbl_8042C180->unk38 != 5 && repCheck_D(GAME_PAD, 0x200, 12, 1)) {
					ret = 2;
					break;
				}

				if (mStaffRoll != 0) {
					MoviePlaySub.movieNo = getNextStaffrollMovie(MoviePlaySub.movieNo, 0);
					if (MoviePlaySub.movieNo >= 0) {
						restartSmallMovie();
					} else {
						mState = 3;
					}
				} else if (mState == 0) {
					FinalizeMoviePlaySub(this);
					if (MODESWITCH_GET(0x27)) {
						StepMovieSeq__11STORYMANAGEFv(StoryManage, MoviePlaySub.movieNo);
					}
					if (mStaffRoll == 0 && lbl_8042C180->unk38 == 5
					    && MOVIE_PLAY::MovieLists[MoviePlaySub.movieNo].staffroll != 0) {
						mStaffRoll = 1;
						fn_17_4DB0(mTask, lbl_17_data_48);
						MoviePlaySub.movieNo = getNextStaffrollMovie(MoviePlaySub.movieNo, 1);
						restartSmallMovie();
					} else {
						ret = 1;
						if (MODESWITCH_GET(0x18)) {
							lbl_8042C180->SetModeSwitch((MODESWITCH_ENUM)0x31, 1);
							fn_800A92CC(lbl_80303EC8, 1, 0);
						}
					}
				} else {
					mState = 1;
				}
			}
			break;
		}
		case 1:
			selectLoop();
			if (repCheck_D(GAME_PAD, 0x200, 12, 1)) {
				lbl_8042C180->SetModeSwitch((MODESWITCH_ENUM)0x31, 3);
				ret = 2;
			}
			break;
		case 3:
			if (lbl_17_bss_68 == 0) {
				switch (fn_800CB5BC()) {
					case -1:
					case 0:
					case 5:
						if (MODESWITCH_GET(0x27)) {
							fn_80138704(StoryManage);
						}
						mState = 4;
						break;
				}
			}
			break;
		case 6:
			break;
	}

	switch (mState) {
		case 3:
		case 5:
		case 6:
			break;
		default:
			fn_80159754(GetCurrentWorldPointer());
			break;
	}

	fn_80016AD8(lbl_8029C2E4);
	fn_80177C50();
	fn_8019CC00(camera);
	RsCameraShowRaster(camera);
	Wait30FPS();
	return ret;
}

void MOVIE_PLAYSUB::Wait30FPS()
{
	fn_8001D718();
}

void MOVIE_PLAYSUB::_Draw2DSquare(f32 x, f32 y, f32 w, f32 h, RwRaster* raster, RwRGBA* colour)
{
	fn_800D5488(x, y, w, h, raster, colour);
}

void MOVIE_PLAYSUB::selectLoop()
{
	for (int i = 0; i < 29; i++) {
		njPrint2(0x50000 | (i + 1), MOVIE_PLAY::MovieLists[i].filename);
		if (i == mSelect) {
			njPrint2(0x20000 | (i + 1), "*");
		}
	}
	njPrint2(0x190001, "PLAY   -> A");
	njPrint2(0x190002, "CANSEL -> B");

	if (repCheck_D(GAME_PAD, 8, 12, 1)) {
		mSelect--;
		if (mSelect < 0) {
			mSelect = 0;
		}
	} else if (repCheck_D(GAME_PAD, 4, 12, 1)) {
		mSelect++;
		if (mSelect >= 29) {
			mSelect = 28;
		}
	}

	if (repCheck_D(GAME_PAD, 0x100, 12, 1)) {
		MOVIE_LIST* entry    = &MOVIE_PLAY::MovieLists[mSelect];
		MoviePlaySub.movieNo = mSelect;
		InitializeMoviePlaySub(this, entry->eventNumber, lbl_17_data_2C);
		unk0C  = 0;
		mMovie = new MovieManager;
		mMovie->EntryMovie((char*)entry->filename, 1);
		mTimer = -1;
		startMovieType(entry->type);
		mState = 2;
		mMovie->mInfo.hn->vtbl->SetOutVol(mMovie->mInfo.hn, lbl_17_bss_10);
	}
}

void MOVIE_PLAYSUB::startMovieType(MVBUF_TYPE type)
{
	switch (type) {
		case MVBUF_TYPE_SMALL: {
			MovieCPRMInfo info = { 0, 1, 6000000, 0x400, 0x200, 3 };
			mMovie->StartMovie(&info, 1);
			break;
		}
		default:
			mMovie->StartMovie(NULL, 1);
			break;
	}
}

int MOVIE_PLAYSUB::getNextStaffrollMovie(int movieNo, int start)
{
	if (start != 0) {
		if (movieNo == 24) {
			mLastRoll = 1;
			return 0;
		}
		mLastRoll = 0;
	}

	if (mLastRoll != 0) {
		if (movieNo == 24) {
			return -1;
		}
		return movieNo + 1;
	}

	if (MOVIE_PLAY::MovieLists[movieNo].staffroll != 0) {
		if (start != 0) {
			while (TRUE) {
				movieNo--;
				if (movieNo < 0) {
					break;
				}
				if (MOVIE_PLAY::MovieLists[movieNo].staffroll != 0) {
					break;
				}
			}
		} else {
			return -1;
		}
	}
	return movieNo + 1;
}

void MOVIE_PLAYSUB::restartSmallMovie()
{
	MOVIE_LIST* list = &MOVIE_PLAY::MovieLists[MoviePlaySub.movieNo];

	unk0C  = 0;
	mMovie = new MovieManager;
	mMovie->EntryMovie((char*)list->filename, 0);
	startMovieType(list->type);
	mMovie->mInfo.hn->vtbl->SetOutVol(mMovie->mInfo.hn, -960);

	if (mLastRoll != 0) {
		if (MODESWITCH_GET(0x28) == 2) {
			mTimer = 455;
		} else {
			mTimer = (lbl_17_data_58[4] - 1200.0f) / 24.0f;
		}
		if (MODESWITCH_GET(0x11) == 2) {
			mTimer = mTimer * 50 / 60;
		}
	} else {
		mTimer = lbl_17_data_6C[fn_801383F0(StoryManage)];
		if (MODESWITCH_GET(0x11) == 2) {
			mTimer = mTimer * 50 / 60;
		}
	}
}

void MOVIE_PLAYSUB::checkStartAdx()
{
	MovieAdxStart table[5] = {
		{ 4, 720, "SNG_E0017.adx" },
		{ 9, 1130, "SNG_E0117.adx" },
		{ 14, 790, "SNG_V04_TR.adx" },
		{ 19, 1250, "SNG_V05_TC.adx" },
		{ 24, 1700, "SNG_E0404.adx" },
	};

	for (u32 i = 0; i < 5; i++) {
		if (MoviePlaySub.movieNo == table[i].movieNo && mLastFrame < table[i].frame
		    && mMovie->mInfo.frm.frameNo >= table[i].frame) {
			fn_800CCC6C(table[i].music);
		}
	}
	mLastFrame = mMovie->mInfo.frm.frameNo;
}

void MOVIE_PLAYSUB::Cansel()
{
	if (mMovie != NULL) {
		delete mMovie;
		mMovie = NULL;
	}
}

void MOVIE_PLAYSUB::Stop()
{
	if (mMovie != NULL) {
		mMovie->PauseMovie(1);
	}
}

void MOVIE_PLAYSUB::retryCover()
{
	if (mMovie != NULL) {
		delete mMovie;
	}
	mMovie = new MovieManager;
	if (mTask != NULL) {
		fn_800184C8(mTask);
	}
	mStaffRoll           = 0;
	mLastFrame           = 0;
	MoviePlaySub.movieNo = mMovieNo;

	MOVIE_LIST* list = &MOVIE_PLAY::MovieLists[MoviePlaySub.movieNo];
	InitializeMoviePlaySub(this, list->eventNumber, lbl_17_data_2C);
	mMovie->EntryMovie((char*)list->filename, 1);
	unk0C = 0;
	startMovieType(list->type);
	mState = 0;
	fn_800CB95C();
	mMovie->mInfo.hn->vtbl->SetOutVol(mMovie->mInfo.hn, lbl_17_bss_10);
	mTimer = -1;
}

int MOVIE_PLAYSUB::IsDolby() const
{
	return 0;
}

// The PS2 build's global MoviePlaySub.
extern "C" {
MOVIE_PLAYSUB lbl_17_bss_20;

MovieFadeColour lbl_17_bss_48;
}
