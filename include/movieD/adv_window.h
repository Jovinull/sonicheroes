#ifndef MOVIED_ADV_WINDOW_H
#define MOVIED_ADV_WINDOW_H

#include "movieD/movie_manager.h"
#include "movieD/adv_menu.h"

// ADV_WINDOW: the message/selection box of the ADV screens. Class, method and
// parameter-block names come from the PS2 symbols (CORROBORATED); field names
// are inferred (HYPOTHESIS) unless noted. Offsets are VERIFIED by the GameCube
// code.

#ifdef MOVIED_TOBJECT_H
#error "adv_window.h declares its own TObject; do not combine it with movieD/tobject.h"
#endif

class TObject;

// main.dol's task header (the part before the virtual table pointer).
struct TObjectBase {
	/* 0x00 */ const char* ClassName;
	/* 0x04 */ u16 Signal;
	/* 0x06 */ u16 Tag;
	/* 0x08 */ TObject* Prev;
	/* 0x0C */ TObject* Next;
	/* 0x10 */ TObject* Parent;
	/* 0x14 */ TObject* Child;
};

struct THeapCtrl {
	void* Malloc(u32 size);
	void Free(void* p);
};

extern "C" THeapCtrl* lbl_8042C148; // the task heap

// main.dol's task base class with its real virtual table. ADV_WINDOW's base
// is named in main.dol, unlike ADV_STAFFROLL's (see movieD/tobject.h).
class TObject : public TObjectBase
{
public:
	TObject(TObject* parent);
	virtual ~TObject();
	virtual void Exec();
	virtual void Disp();
	virtual void TDisp();
	virtual void PDisp();
	virtual void ImmAftSetRaster();
	virtual void Debug();
	virtual void Error(char* message);
	virtual void Render();

	static void* operator new(size_t size) { return lbl_8042C148->Malloc(size); }
	static void operator delete(void* p) { lbl_8042C148->Free(p); }

	/* 0x1C */ u16 unk1C;
	/* 0x1E */ u16 unk1E; // the ADV screens store their object size here
	/* 0x20 */ u8 unk20[0x28 - 0x20];
}; // 0x28

struct RwV2d {
	f32 x;
	f32 y;
};

struct RwV3d {
	f32 x;
	f32 y;
	f32 z;
};

struct RwRect {
	s32 x;
	s32 y;
	s32 w;
	s32 h;
};

struct RsGlobalType {
	const char* appName;
	s32 maximumWidth;
	s32 maximumHeight;
};

extern "C" RsGlobalType RsGlobal;

struct sADV_WINDOW_PARAM {
	sADV_WINDOW_PARAM()
	{
		title    = NULL;
		item1    = NULL;
		item2    = NULL;
		item3    = NULL;
		type     = 0;
		pos.x    = 0.0f;
		pos.y    = 0.0f;
		pos.z    = 0.0f;
		size.x   = 0.0f;
		size.y   = 0.0f;
		back.x   = 0;
		back.y   = 0;
		back.w   = RsGlobal.maximumWidth;
		back.h   = RsGlobal.maximumHeight;
		exitOnOk = 0;
		okSound  = 1;
		port     = 1;
	}

	/* 0x00 */ void* title; // the title and the three option texts
	/* 0x04 */ void* item1;
	/* 0x08 */ void* item2;
	/* 0x0C */ void* item3;
	/* 0x10 */ s32 type; // 1: no selection
	/* 0x14 */ RwV3d pos;
	/* 0x20 */ RwV2d size;
	/* 0x28 */ RwRect back; // the dimmed background rectangle
	/* 0x38 */ s32 exitOnOk;
	/* 0x3C */ s32 port;
	/* 0x40 */ s32 okSound;
}; // 0x44

class ADV_WINDOW : public TObject
{
public:
	ADV_WINDOW(TObject* parent, const sADV_WINDOW_PARAM& param);
	virtual ~ADV_WINDOW();
	virtual void Exec();
	virtual void Disp();

	void End();
	void Begin();
	void DispPoly(const RwRect& rect, const RwRGBA& colour);
	void RenderQuad2Herf(const RwV3d& pos, const RwV2d& size);
	void RenderQuad2HerfB(const RwV3d& pos, const RwV2d& size);
	void RenderQuad9(const RwV3d& pos, const RwV2d& size);
	void RenderQuad4SKY(const RwV3d& pos, const RwV2d& size);
	void RenderQuad(const RwV3d& pos, const RwV2d& size, const RwV2d* uv, f32 recipZ);
	void DispWindow(const RwV3d& pos, const RwV2d& size);
	void DispSelect(const RwV3d& pos, const RwV2d& size, int on);
	int Check() const;
	void DispBack();

	static ADV_WINDOW* Create(TObject* parent, const sADV_WINDOW_PARAM& param);
	static void FinalizeCore();
	static void InitializeCore();
	static void Finalize();
	static void Initialize();

	/* 0x028 */ sADV_WINDOW_PARAM mParam;
	/* 0x06C */ s32 mResult;
	/* 0x070 */ s32 mWait;
	/* 0x074 */ ADV_MENU mMenu;
	/* 0x100 */ s32 mSelect;
	/* 0x104 */ f32 mItemWidth[3];
	/* 0x110 */ u8 mTitleText[0x400]; // font line objects
	/* 0x510 */ u8 mItemText[3][0x100];
	/* 0x810 */ u32 mSavedState[10]; // render states saved by Begin
}; // 0x838

#endif
