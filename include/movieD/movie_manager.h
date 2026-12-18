#ifndef MOVIED_MOVIE_MANAGER_H
#define MOVIED_MOVIE_MANAGER_H

#include "types.h"

// movieD's game-side view of one Sofdec movie (MovieManager) and the types it
// shares with MOVIE_PLAYSUB. Offsets are VERIFIED by the GameCube code of
// movieD/movie_manager.cpp and movieD/moviePlaySub.cpp; names come from the
// PS2 MOVIE.BIN symbols (MovieManager, MovieCPRMInfo, MwsfdFrmObj, MVBUF_TYPE,
// MODESWITCH_ENUM: CORROBORATED) or from the CRI SDK (Mwsfd* fields:
// HYPOTHESIS where the field is not used here).

#ifndef MOVIED_SIZE_T
#define MOVIED_SIZE_T
typedef unsigned long size_t;
#endif

struct RwRaster {
	RwRaster* parent;
	u8* cpPixels;
	u8* palette;
	s32 width;
	s32 height;
	s32 depth;
	s32 stride;
};
struct RwTexture;
struct RwCamera;
struct RwRGBA {
	u8 red;
	u8 green;
	u8 blue;
	u8 alpha;
};

// The Sofdec frame record copied out of mwPlyGetCurFrm.
typedef struct MwsfdFrmObj {
	u8* bufadr;    // 0x00
	s32 unk04;     // 0x04
	s32 width;     // 0x08
	s32 height;    // 0x0C
	s32 unk10;     // 0x10
	s32 unk14;     // 0x14
	s32 unk18;     // 0x18
	s32 unk1C;     // 0x1C
	s32 frameNo;   // 0x20
	s32 unk24;     // 0x24
	s32 unk28;     // 0x28
	s32 unk2C;     // 0x2C
	s32 unk30;     // 0x30
	s32 unk34;     // 0x34
	s32 unk38;     // 0x38
	s32 unk3C;     // 0x3C
	u8* usrdat;    // 0x40
	s32 usrdatlen; // 0x44
	s32 frmtype;   // 0x48
} MwsfdFrmObj;

typedef struct MwsfdInitPrm {
	f32 vhz;          // 0x00
	s32 disp_cycle;   // 0x04
	s32 disp_latency; // 0x08
	s32 dec_svr;      // 0x0C
	s32 rsv[4];       // 0x10
} MwsfdInitPrm;

typedef struct MwsfdCrePrm {
	s32 ftype;        // 0x00
	s32 max_bps;      // 0x04
	s32 max_width;    // 0x08
	s32 max_height;   // 0x0C
	s32 nfrm_pool_wk; // 0x10
	s32 max_stm;      // 0x14
	void* work;       // 0x18
	s32 wksize;       // 0x1C
	s32 compo_mode;   // 0x20
	s32 rsv[3];       // 0x24
} MwsfdCrePrm;

struct MwsfdObj;
typedef MwsfdObj* MwsfdHn;

// The handle's interface table: only the entries movieD's game code calls are
// named, after the mwPly* functions they reach.
struct MwsfdIf {
	void* unk00[5];
	void (*Destroy)(MwsfdHn hn);                       // 0x14
	void (*StartFname)(MwsfdHn hn, const char* fname); // 0x18
	void* unk1C;
	s32 (*GetStat)(MwsfdHn hn); // 0x20
	void* unk24;
	void (*Pause)(MwsfdHn hn, s32 sw);      // 0x28
	void (*SetOutVol)(MwsfdHn hn, s32 vol); // 0x2C
};

struct MwsfdObj {
	MwsfdIf* vtbl;
};

enum MODESWITCH_ENUM { MODESWITCH_DUMMY };

// main.dol's mode switches (lbl_8042C180).
struct MODESWITCH {
	s8 modeswitchflags[0x38];
	s32 unk38; // 5 on the path that plays the staff roll after a story (HYPOTHESIS)

	s8 GetModeSwitch(MODESWITCH_ENUM e) const { return modeswitchflags[e]; }
	void SetModeSwitch(MODESWITCH_ENUM e, s32 value);
};

extern "C" MODESWITCH* lbl_8042C180;

#define MODESWITCH_GET(n) (lbl_8042C180->GetModeSwitch((MODESWITCH_ENUM)(n)))

// Creation parameters the caller can override (the rest are fixed).
struct MovieCPRMInfo {
	s32 compo_mode;
	s32 ftype;
	s32 max_bps;
	s32 max_width;
	s32 max_height;
	s32 nfrm_pool_wk;
};

// The per-movie Sofdec state, cleared as a whole by EntryMovie (VERIFIED).
struct MovieSfdInfo {
	MwsfdHn hn;        // 0x00
	MwsfdInitPrm iprm; // 0x04
	MwsfdCrePrm cprm;  // 0x24
	s32 stat;          // 0x54
	MwsfdFrmObj frm;   // 0x58
	void* work;        // 0xA4
	char fname[0x40];  // 0xA8
	s32 unkE8;         // 0xE8
	s32 unkEC;         // 0xEC
	void* unkF0;       // 0xF0 (freed by StopMovie; never allocated here)
};

class MovieManager
{
public:
	MovieManager();
	~MovieManager();

	void StopDMA_for_PS2();
	void DispDebugInfo();
	void UsrLoadMvFrmFx(MwsfdFrmObj* frm);
	int bekiUp(int n);
	int ExecMovie();
	void PauseMovie(int sw);
	int StopMovie();
	int StartMovie(MovieCPRMInfo* info, int sound);
	int ReleaseMovie();
	int EntryMovie(char* fname, int sound);
	static void ap_mwply_err_func(void* obj, char* msg);

	s32 GetMovieFrame() { return mInfo.frm.frameNo; }
	RwRaster* GetMovieRasterPointer() { return mRaster; }

	RwTexture* mTexture; // 0x00
	RwRaster* mRaster;   // 0x04
	s32 unk08;           // 0x08
	s32 unk0C;           // 0x0C
	s32 unk10;           // 0x10
	s32 mSound;          // 0x14
	s32 mSound2;         // 0x18
	MovieSfdInfo mInfo;  // 0x1C
};

#endif
