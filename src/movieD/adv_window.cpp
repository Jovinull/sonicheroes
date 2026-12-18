#pragma inline_max_size(600)
#include "movieD/adv_window.h"

// ADV_WINDOW, movieD's copy: the message/selection box of the ADV screens.
// .text 0x54C8-0x87CC, .rodata 0xD8-0x390, .data 0x3A8-0x440 and .bss
// 0xA8-0xC8. The PS2 executable has the file-local _GetButton and these
// methods in the same order (CORROBORATED). This is a later revision of
// autosaveD's adv_draw.cpp + adv_window.cpp pair, built as one unit; the
// helper bodies follow that matched reconstruction.
//
// Build recipe (measured): -inline auto,deferred with the definitions in
// reverse address order (the compiler emits them reversed, and the aggregate
// templates land in .rodata in source order), plus inline_max_size(600).
// Under that limit Begin, End, DispPoly, RenderQuad2Herf, RenderQuad4SKY,
// DispSelect, _GetButton and the parameter block's constructor and
// assignment are inlined exactly where retail inlines them, and DispWindow
// is not; with the default limit DispPoly stays out of line. RenderQuad is
// never inlined (auto_inline off), as in ADV_STAFFROLL.
//
// RenderQuad2HerfB, RenderQuad9 and DispBack have no PS2 counterpart; their
// names are inferred (HYPOTHESIS). DispBack is NonMatching: one constant
// load is placed two instructions later than retail.

// ---------------------------------------------------------------------------
// main.dol

struct RwCameraView {
	u8 pad00[0x80];
	/* 0x80 */ f32 nearPlane;
};

// RwEngineInstance: the current camera is its first member.
struct RwGlobals {
	RwCameraView* curCamera;
};

// One RwIm2DVertex.
struct RwIm2DVertex {
	/* 0x00 */ f32 x;
	/* 0x04 */ f32 y;
	/* 0x08 */ f32 z;
	/* 0x0C */ RwRGBA colour;
	/* 0x10 */ f32 u;
	/* 0x14 */ f32 v;
};

extern "C" {
extern RwGlobals* lbl_8042C9A4; // RwEngineInstance
extern u8 lbl_803E8150;         // the ADV font
extern u8 lbl_80303EC8;         // the pad state
extern void* lbl_8042C388;      // the sound player

s32 fn_800A9398(void* pad, s32 port);              // the pad trigger state
void fn_80194294(s32 state, void* value);          // RwRenderStateGet
void fn_80194234(s32 state, u32 value);            // RwRenderStateSet
f32 fn_8019421C(void);                             // RwIm2DGetNearScreenZ
s32 fn_801942C0(s32 type, void* verts, s32 count); // RwIm2DRenderPrimitive
void fn_8012F858(void* font, void* line, f32 x, f32 y, s32 mode);
void fn_8012EBD4(void* line, void* text);
u32 fn_8012EF3C(void* font, void* text);
void* fn_8012ECA8(s32 group, s32 id);
void fn_800B52E8(void* sound, s32 id, s32 a, s32 b);
void fn_80014154(void);
void fn_8012FF6C(void* font);
void fn_801301C8(void* font);
void fn_801A46D0(void* dict);                     // RwTexDictionaryDestroy
void** fn_801A4BBC(void* dict, const char* name); // RwTexDictionaryFindNamedTexture
void* fn_80012994(u32 size);
void fn_800126C8(void* p);
}

struct ONEFILE {
	ONEFILE(char* name, int mode);
	~ONEFILE();
	void* OneFileLoadTextureDictionay(unsigned int mode, void* buffer);

	u8 unk00[0x58];
};

// ---------------------------------------------------------------------------
// ADV_WINDOW

extern "C" {
void* lbl_17_bss_A8;    // the window texture dictionary
void* lbl_17_bss_AC[5]; // the window textures, by lbl_17_data_3D0 name
u32 lbl_17_bss_C0[2];   // UNKNOWN: reserved by the unit, never referenced

char* lbl_17_data_3D0[5] = { "sel_on", "sel_of", "sel_ok", "win_in", "corner" };

char* lbl_17_data_3F0 = "ADV_WINDOW";
}

// Word images of the aggregate templates, copied as a whole like the original.
struct Blob8 {
	u32 w[2];
};
struct Blob32 {
	u32 w[8];
};
struct Blob48 {
	u32 w[12];
};
struct Blob144 {
	u32 w[36];
};

static int _GetButton(int port);

static inline f32 RecipNearZ()
{
	return 1.0f / lbl_8042C9A4->curCamera->nearPlane;
}

void ADV_WINDOW::Initialize()
{
	InitializeCore();
	fn_801301C8(&lbl_803E8150);
}

void ADV_WINDOW::Finalize()
{
	fn_8012FF6C(&lbl_803E8150);
	FinalizeCore();
}

void ADV_WINDOW::InitializeCore()
{
	ONEFILE* file = new ONEFILE("./advertise/adv_window.one", 0);
	if (file != NULL) {
		void* buffer = fn_80012994(0x300000);
		if (buffer != NULL) {
			lbl_17_bss_A8 = file->OneFileLoadTextureDictionay(2, buffer);
			if (lbl_17_bss_A8 != NULL) {
				for (int i = 0; i != 5; i++) {
					void** tex = fn_801A4BBC(lbl_17_bss_A8, lbl_17_data_3D0[i]);
					if (tex != NULL) {
						lbl_17_bss_AC[i] = *tex;
					}
				}
			}
			fn_800126C8(buffer);
		}
		delete file;
	}
}

void ADV_WINDOW::FinalizeCore()
{
	int i;
	void** p;
	for (i = 0, p = lbl_17_bss_AC; i != 5; i++, p++) {
		*p = NULL;
	}
	if (lbl_17_bss_A8 != NULL) {
		fn_801A46D0(lbl_17_bss_A8);
		lbl_17_bss_A8 = NULL;
	}
}

ADV_WINDOW* ADV_WINDOW::Create(TObject* parent, const sADV_WINDOW_PARAM& param)
{
	return new ADV_WINDOW(parent, param);
}

ADV_WINDOW::ADV_WINDOW(TObject* parent, const sADV_WINDOW_PARAM& param)
    : TObject(parent)
{
	ClassName = lbl_17_data_3F0;
	unk1E     = sizeof(ADV_WINDOW);
	mParam    = param;
	mResult   = 0;
	mSelect   = 1;

	fn_8012EBD4(mTitleText, param.title);

	fn_8012EBD4(mItemText[0], param.item1);
	if (param.item1) {
		mMenu.Add(1);
		mItemWidth[0] = fn_8012EF3C(&lbl_803E8150, param.item1);
	} else {
		mItemWidth[0] = 0.0f;
	}

	fn_8012EBD4(mItemText[1], param.item2);
	if (param.item2) {
		mMenu.Add(2);
		mItemWidth[1] = fn_8012EF3C(&lbl_803E8150, param.item2);
	} else {
		mItemWidth[1] = 0.0f;
	}

	fn_8012EBD4(mItemText[2], param.item3);
	if (param.item3) {
		mMenu.Add(3);
		mItemWidth[2] = fn_8012EF3C(&lbl_803E8150, param.item3);
	} else {
		mItemWidth[2] = 0.0f;
	}

	switch (param.type) {
		case 0:
		case 2:
			mWait = 0;
			break;
		case 1:
			mWait = 0;
			break;
	}

	if (mParam.item1 == fn_8012ECA8(0, 0x54) || mParam.item1 == fn_8012ECA8(0, 0x56)) {
		if (mParam.item3) {
			mSelect = 3;
			mMenu.SetSelect(2);
		} else {
			mSelect = 2;
			mMenu.SetSelect(1);
		}
	}
}

ADV_WINDOW::~ADV_WINDOW() { }

void ADV_WINDOW::Exec()
{
	int trg;
	int sel;

	if (mWait == 0) {
		switch (mParam.type) {
			case 0:
			case 2:
				trg = _GetButton(mParam.port);
				switch (trg) {
					case 0:
						switch (mParam.port) {
							case 1:
								sel = mMenu.UpdateUD(0);
								break;
							case 2:
								sel = mMenu.UpdateUD(1);
								break;
							case 0:
							default:
								sel = mMenu.UpdateUD(-1);
								break;
						}
						if (sel != -1 && sel != mSelect) {
							mSelect = sel;
							if (lbl_8042C388) {
								fn_800B52E8(lbl_8042C388, 0xE007, 0, 0);
							}
						}
						break;
					case 2:
						mResult = mSelect;
						if (mParam.okSound != 0 && lbl_8042C388) {
							fn_800B52E8(lbl_8042C388, 0xE008, 0, 0);
						}
						if (mParam.exitOnOk != 0) {
							fn_80014154();
						}
						break;
				}
				break;
			case 1:
				mResult = 1;
				break;
		}
	} else {
		mWait--;
	}
}

#pragma fp_contract off
void ADV_WINDOW::Disp()
{
	static const RwV3d ofs = { 16.0f, 16.0f, 0.0f };
	RwRGBA body;

	body.red   = 0;
	body.green = 0;
	body.blue  = 0;
	body.alpha = 0;
	DispPoly(mParam.back, body);

	if (mParam.title) {
		DispWindow(mParam.pos, mParam.size);
		fn_8012F858(&lbl_803E8150, mTitleText, mParam.pos.x + ofs.x, mParam.pos.y + ofs.y, 1);
	}

	RwV3d base = { mParam.pos.x, mParam.pos.y + mParam.size.y, mParam.pos.z };
	RwV2d item = { mParam.size.x, 32.0f };

	if (mParam.item1 && mParam.item2 && mParam.item3) {
		RwV2d sz = { item.x, 16.0f + 3.0f * item.y };
		DispWindow(base, sz);
	} else if (mParam.item1 && mParam.item2) {
		RwV2d sz = { item.x, 16.0f + 2.0f * item.y };
		DispWindow(base, sz);
	}

	if (mParam.item1) {
		RwV3d p;
		RwV2d s;
		p.x = 8.0f + base.x;
		p.y = 8.0f + base.y;
		p.z = 0.5f;
		s.x = item.x - 16.0f;
		s.y = item.y;
		DispSelect(p, s, mSelect == 1);
		fn_8012F858(&lbl_803E8150, mItemText[0], p.x + 0.5f * s.x - 0.5f * mItemWidth[0],
		    base.y + ofs.y, 1);
	}

	if (mParam.item2) {
		RwV3d p;
		RwV2d s;
		s.x = item.x - 16.0f;
		s.y = item.y;
		p.x = 8.0f + base.x;
		p.y = item.y + (8.0f + base.y);
		p.z = 0.5f;
		DispSelect(p, s, mSelect == 2);
		fn_8012F858(&lbl_803E8150, mItemText[1], p.x + 0.5f * s.x - 0.5f * mItemWidth[1],
		    p.y + ofs.y - 8.0f, 1);
	}

	if (mParam.item3) {
		RwV3d p;
		RwV2d s;
		s.x = item.x - 16.0f;
		s.y = item.y;
		p.x = 8.0f + base.x;
		p.y = item.y + (item.y + (8.0f + base.y));
		p.z = 0.5f;
		DispSelect(p, s, mSelect == 3);
		fn_8012F858(&lbl_803E8150, mItemText[2], p.x + 0.5f * s.x - 0.5f * mItemWidth[2],
		    p.y + ofs.y - 8.0f, 1);
	}
}
#pragma fp_contract reset

void ADV_WINDOW::DispBack()
{
	RwRGBA col;
	RwRect rect;

	rect.x    = 0;
	rect.y    = 0;
	rect.w    = RsGlobal.maximumWidth;
	rect.h    = RsGlobal.maximumHeight;
	col.red   = 0;
	col.green = 0;
	col.blue  = 0;
	col.alpha = 0xA0;
	DispPoly(rect, col);
}

int ADV_WINDOW::Check() const
{
	return mResult;
}

void ADV_WINDOW::DispSelect(const RwV3d& pos, const RwV2d& size, int on)
{
	Begin();
	if (on) {
		fn_80194234(1, (u32)lbl_17_bss_AC[0]);
	} else {
		fn_80194234(1, (u32)lbl_17_bss_AC[1]);
	}
	RenderQuad2Herf(pos, size);
	End();
}

void ADV_WINDOW::DispWindow(const RwV3d& pos, const RwV2d& size)
{
	Begin();
	fn_80194234(1, (u32)lbl_17_bss_AC[4]);
	RenderQuad4SKY(pos, size);
	End();
}

// The opaque white load and the v[1] pointer are autosaveD's matched shape.
#pragma auto_inline off
extern "C" volatile const u32 lbl_17_rodata_108 = 0xFFFFFFFF;
void ADV_WINDOW::RenderQuad(const RwV3d& pos, const RwV2d& size, const RwV2d* uv, f32 recipZ)
{
	RwIm2DVertex v[4];
	RwRGBA white;
	RwIm2DVertex* q;

	*(u32*)&white = *(volatile const u32*)&lbl_17_rodata_108;

	v[0].x      = pos.x;
	v[0].y      = pos.y;
	v[0].z      = pos.z;
	v[0].colour = white;
	v[0].u      = uv[0].x;
	v[0].v      = uv[0].y;
	v[1].x      = pos.x;
	v[1].y      = pos.y + size.y;
	v[1].z      = pos.z;
	q           = &v[1];
	q->colour   = white;
	q->u        = uv[0].x;
	v[1].v      = uv[1].y;
	v[2].x      = pos.x + size.x;
	v[2].y      = pos.y;
	v[2].z      = pos.z;
	v[2].colour = white;
	v[2].u      = uv[1].x;
	v[2].v      = uv[0].y;
	v[3].x      = pos.x + size.x;
	v[3].y      = pos.y + size.y;
	v[3].z      = pos.z;
	v[3].colour = white;
	v[3].u      = uv[1].x;
	v[3].v      = uv[1].y;
	fn_801942C0(4, v, 4);
}
#pragma auto_inline reset

extern "C" const Blob8 lbl_17_rodata_10C  = { { 0, 0 } };
extern "C" const Blob48 lbl_17_rodata_114 = { { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } };
void ADV_WINDOW::RenderQuad4SKY(const RwV3d& pos, const RwV2d& size)
{
	f32 recipZ = RecipNearZ();
	union {
		Blob48 b;
		RwV3d p[4];
	} ps;
	union {
		Blob8 b;
		RwV2d v;
	} sz;
	f32 uu;
	f32 vv;
	f32 texel;
	u8 sel;

	sz.b        = lbl_17_rodata_10C;
	sz.v.x      = 0.5f * size.x;
	sz.v.y      = 0.5f * size.y;
	texel       = 0.03125f;
	uu          = size.x * texel;
	vv          = size.y * texel;
	ps.b        = lbl_17_rodata_114;
	ps.p[0].x   = pos.x;
	ps.p[0].y   = pos.y;
	ps.p[0].z   = pos.z;
	ps.p[1].x   = pos.x + sz.v.x;
	ps.p[1].y   = pos.y;
	ps.p[1].z   = pos.z;
	ps.p[2].x   = pos.x;
	ps.p[2].y   = pos.y + sz.v.y;
	ps.p[2].z   = pos.z;
	ps.p[3].x   = pos.x + sz.v.x;
	ps.p[3].y   = pos.y + sz.v.y;
	ps.p[3].z   = pos.z;
	RwV2d uv[8] = { { 0.0f, 0.0f }, { uu, vv }, { uu, 0.0f }, { 0.0f, vv }, { 0.0f, vv },
		{ uu, 0.0f }, { uu, vv }, { 0.0f, 0.0f } };
	// UNKNOWN: retail keeps one more zeroed 8-byte template here, after uv's
	// and before RenderQuad9's; a dead local reproduces it.
	RwV2d unused = { 0.0f, 0.0f };
	RenderQuad(ps.p[0], sz.v, &uv[0], recipZ);
	sel = 1;
	RenderQuad(ps.p[sel], sz.v, &uv[sel * 2], recipZ);
	sel = 2;
	RenderQuad(ps.p[sel], sz.v, &uv[sel * 2], recipZ);
	sel = 3;
	RenderQuad(ps.p[sel], sz.v, &uv[sel * 2], recipZ);
}

extern "C" const Blob8 lbl_17_rodata_18C = { { 0x41800000, 0x41800000 } };
extern "C" const Blob8 lbl_17_rodata_194 = { { 0x41800000, 0x41800000 } };
extern "C" const Blob8 lbl_17_rodata_19C = { { 0, 0x41800000 } };
extern "C" const Blob8 lbl_17_rodata_1A4 = { { 0, 0 } };
extern "C" const Blob144 lbl_17_rodata_218;
void ADV_WINDOW::RenderQuad9(const RwV3d& pos, const RwV2d& size)
{
	f32 recipZ = RecipNearZ();
	RwV2d szCorner;
	RwV2d szEdge;
	RwV2d szHBar;
	RwV2d szCenter;
	union {
		Blob144 b;
		RwV2d uv[9][2];
	} uvs;
	f32 uu;
	f32 vv;
	f32 texel;
	u8 sel;
	RwV2d* uv4;
	RwV3d* p4;
	RwV2d* uv5;
	RwV3d* p5;

	*(Blob8*)&szCorner = lbl_17_rodata_18C;
	*(Blob8*)&szEdge   = lbl_17_rodata_194;
	*(Blob8*)&szHBar   = lbl_17_rodata_19C;
	szHBar.x           = size.x - 32.0f;
	*(Blob8*)&szCenter = lbl_17_rodata_1A4;
	szCenter.x         = size.x - 32.0f;
	szCenter.y         = size.y - 32.0f;
	texel              = 0.03125f;
	uu                 = size.x * texel;
	vv                 = size.y * texel;

	RwV3d pc[9] = {
		{ pos.x, pos.y, pos.z },
		{ pos.x + size.x - szCorner.x, pos.y, pos.z },
		{ pos.x, pos.y + size.y - szCorner.y, pos.z },
		{ pos.x + size.x - szCorner.x, pos.y + size.y - szCorner.y, pos.z },
		{ pos.x, pos.y + szCorner.y, pos.z },
		{ pos.x + size.x - szCorner.x, pos.y + szCorner.y, pos.z },
		{ pos.x + szCorner.x, pos.y, pos.z },
		{ pos.x + szCorner.x, pos.y + size.y - szHBar.y, pos.z },
		{ pos.x + szCorner.x, pos.y + szCorner.y, pos.z },
	};

	uvs.b          = lbl_17_rodata_218;
	uvs.uv[4][0].y = vv;
	uvs.uv[4][1].y = vv;
	uvs.uv[5][0].y = vv;
	uvs.uv[5][1].y = vv;
	uvs.uv[8][0].x = uu;
	uvs.uv[8][0].y = vv;
	uvs.uv[8][1].x = uu;
	uvs.uv[8][1].y = vv;

	RenderQuad(*(RwV3d*)((u8*)pc + 0 * 12), szCorner, uvs.uv[0], recipZ);
	sel = 1;
	RenderQuad(*(RwV3d*)((u8*)pc + sel * 12), szCorner, uvs.uv[sel], recipZ);
	sel = 2;
	RenderQuad(*(RwV3d*)((u8*)pc + sel * 12), szCorner, uvs.uv[sel], recipZ);
	sel = 3;
	RenderQuad(*(RwV3d*)((u8*)pc + sel * 12), szCorner, uvs.uv[sel], recipZ);

	uv4 = uvs.uv[4];
	p4  = &pc[4];
	uv5 = uvs.uv[5];
	p5  = &pc[5];
	while (p4->y <= pc[2].y - szEdge.y) {
		RenderQuad(*p4, szEdge, uv4, recipZ);
		RenderQuad(*p5, szEdge, uv5, recipZ);
		p4->y += szEdge.y;
		p5->y += szEdge.y;
	}
	{
		f32 fine = 2.0f;
		szEdge.y = fine;
		while (p4->y <= pc[2].y) {
			RenderQuad(*p4, szEdge, uv4, recipZ);
			RenderQuad(*p5, szEdge, uv5, recipZ);
			p4->y += fine;
			p5->y += fine;
		}
	}

	sel = 6;
	RenderQuad(*(RwV3d*)((u8*)pc + sel * 12), szHBar, uvs.uv[sel], recipZ);
	sel = 7;
	RenderQuad(*(RwV3d*)((u8*)pc + sel * 12), szHBar, uvs.uv[sel], recipZ);
	sel = 8;
	RenderQuad(*(RwV3d*)((u8*)pc + sel * 12), szCenter, uvs.uv[sel], recipZ);
}

// Follows RenderQuad9's generated RwV3d[9] template in .rodata.
extern "C" const Blob144 lbl_17_rodata_218 = { {
	0,
	0,
	0x3f800000,
	0x3f800000,
	0x3f800000,
	0,
	0,
	0x3f800000,
	0,
	0x3f800000,
	0x3f800000,
	0,
	0x3f800000,
	0x3f800000,
	0,
	0,
	0,
	0,
	0x3f800000,
	0,
	0x3f800000,
	0,
	0,
	0,
	0x3f800000,
	0,
	0x3f800000,
	0x3f840000,
	0x3f800000,
	0x3f840000,
	0x3f800000,
	0,
	0,
	0,
	0,
	0,
} };

extern "C" const Blob8 lbl_17_rodata_2A8  = { { 0, 0 } };
extern "C" const Blob48 lbl_17_rodata_2B0 = { { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } };
extern "C" const Blob32 lbl_17_rodata_2E0 = { { 0, 0, 0, 0x3f800000, 0, 0, 0, 0x3f800000 } };
void ADV_WINDOW::RenderQuad2HerfB(const RwV3d& pos, const RwV2d& size)
{
	f32 recipZ = RecipNearZ();
	u8 sel;
	RwV2d sz;
	RwV2d uv[2][2];
	RwV3d p[4];
	f32 u;
	f32 texel = 0.03125f;

	*(Blob8*)&sz = lbl_17_rodata_2A8;
	sz.x         = 0.5f * size.x;
	sz.y         = size.y;
	u            = size.x * texel;
	*(Blob48*)p  = lbl_17_rodata_2B0;
	p[0].x       = pos.x;
	p[0].y       = pos.y;
	p[0].z       = pos.z;
	p[1].x       = pos.x + sz.x;
	p[1].y       = pos.y;
	p[1].z       = pos.z;
	*(Blob32*)uv = lbl_17_rodata_2E0;
	uv[0][1].x   = u;
	uv[1][0].x   = u;
	RenderQuad(p[0], sz, uv[0], recipZ);
	sel = 1;
	RenderQuad(p[sel], sz, uv[sel], recipZ);
}

extern "C" const Blob8 lbl_17_rodata_300  = { { 0, 0 } };
extern "C" const Blob48 lbl_17_rodata_308 = { { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } };
extern "C" const Blob32 lbl_17_rodata_338 = { { 0, 0, 0, 0x3f800000, 0, 0, 0, 0x3f800000 } };
void ADV_WINDOW::RenderQuad2Herf(const RwV3d& pos, const RwV2d& size)
{
	f32 recipZ = RecipNearZ();
	union {
		Blob8 b;
		RwV2d v;
	} sz;
	union {
		Blob32 b;
		RwV2d uv[2][2];
	} uvs;
	union {
		Blob48 b;
		RwV3d p[4];
	} ps;
	f32 u;
	f32 texel = 0.03125f;
	u8 sel;

	sz.b           = lbl_17_rodata_300;
	sz.v.x         = 0.5f * size.x;
	sz.v.y         = size.y;
	u              = size.x * texel;
	ps.b           = lbl_17_rodata_308;
	ps.p[0].x      = pos.x;
	ps.p[0].y      = pos.y;
	ps.p[0].z      = pos.z;
	ps.p[1].x      = pos.x + sz.v.x;
	ps.p[1].y      = pos.y;
	ps.p[1].z      = pos.z;
	uvs.b          = lbl_17_rodata_338;
	uvs.uv[0][1].x = u;
	uvs.uv[1][0].x = u;
	RenderQuad(ps.p[0], sz.v, uvs.uv[0], recipZ);
	sel = 1;
	RenderQuad(ps.p[sel], sz.v, uvs.uv[sel], recipZ);
}

void ADV_WINDOW::DispPoly(const RwRect& rect, const RwRGBA& colour)
{
	RwIm2DVertex v[4];
	f32 z;

	fn_80194234(1, 0);
	Begin();
	z           = fn_8019421C();
	v[0].x      = rect.x;
	v[0].y      = rect.y;
	v[0].z      = z;
	v[1].x      = rect.x;
	v[1].y      = rect.y + rect.h;
	v[1].z      = z;
	v[2].x      = rect.x + rect.w;
	v[2].y      = rect.y;
	v[2].z      = z;
	v[3].x      = rect.x + rect.w;
	v[3].y      = rect.y + rect.h;
	v[3].z      = z;
	v[0].colour = colour;
	v[1].colour = colour;
	v[2].colour = colour;
	v[3].colour = colour;
	fn_801942C0(4, v, 4);
	End();
}

void ADV_WINDOW::Begin()
{
	fn_80194294(6, &mSavedState[0]);
	fn_80194294(8, &mSavedState[1]);
	fn_80194294(0xC, &mSavedState[2]);
	fn_80194294(0xA, &mSavedState[3]);
	fn_80194294(0xB, &mSavedState[4]);
	fn_80194294(9, &mSavedState[5]);
	fn_80194294(0x14, &mSavedState[6]);
	fn_80194294(3, &mSavedState[7]);
	fn_80194294(4, &mSavedState[8]);
	fn_80194294(0xE, &mSavedState[9]);
	fn_80194234(6, 0);
	fn_80194234(8, 0);
	fn_80194234(0xC, 1);
	fn_80194234(0xA, 5);
	fn_80194234(0xB, 6);
	fn_80194234(9, 1);
	fn_80194234(0x14, 1);
	fn_80194234(3, 3);
	fn_80194234(4, 3);
	fn_80194234(0xE, 0);
}

void ADV_WINDOW::End()
{
	fn_80194234(6, mSavedState[0]);
	fn_80194234(8, mSavedState[1]);
	fn_80194234(0xC, mSavedState[2]);
	fn_80194234(0xA, mSavedState[3]);
	fn_80194234(0xB, mSavedState[4]);
	fn_80194234(9, mSavedState[5]);
	fn_80194234(0x14, mSavedState[6]);
	fn_80194234(3, mSavedState[7]);
	fn_80194234(4, mSavedState[8]);
	fn_80194234(0xE, mSavedState[9]);
	fn_80194234(1, 0);
}

static int _GetButton(int port)
{
	switch (port) {
		case 1:
			return fn_800A9398(&lbl_80303EC8, 0);
		case 2:
			return fn_800A9398(&lbl_80303EC8, 1);
		case 0:
		default:
			return fn_800A9398(&lbl_80303EC8, -1);
	}
}
