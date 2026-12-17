#include "movieD/movie_manager.h"
#include "movieD/adv_staffroll.h"

// ADV_STAFFROLL, movieD's copy: the credits scroll that follows the last story
// movie. .text 0x33F4-0x54C8, .rodata 0x80-0xD8, .data 0x108-0x3A8 and .bss
// 0x60-0xA8. The PS2 MOVIE.BIN overlay has these 24 methods in the same order
// (CORROBORATED); the bodies follow advertiseD's adv_staffroll.cpp (an older
// revision without GetMsg and the ending pictures). This revision inlines
// every helper the compiler can (default -inline auto, natural order).
//
// The base class is main.dol's ADV_* screen base (PS2 ADVERTISE_CONTROL);
// main.dol still names its constructor EasySelect and its other members
// fn_800A8xxx, so the base is declared under those names, its virtual table
// is written out as data (slot targets named with their link names, as the
// stage modules' obj_base_stubs.cpp does), and the class has no C++ virtual
// functions. The five empty TObject hooks at the end are shared with
// ADV_WINDOW's table.

// ---------------------------------------------------------------------------
// main.dol

// RenderWare's memory functions (RwEngineInstance->memoryFuncs).
struct RwEngineMemoryFuncs {
	u8 pad000[0x134];
	void* (*rwmalloc)(size_t size);           // 0x134
	void (*rwfree)(void* p);                  // 0x138
	void* (*rwrealloc)(void* p, size_t size); // 0x13C
	void* (*rwcalloc)(size_t n, size_t size); // 0x140
};

struct RsGlobalType {
	const char* appName;
	s32 maximumWidth;
	s32 maximumHeight;
};

#define RwCalloc(n, size) (lbl_8042C9A4->rwcalloc((n), (size)))
#define RwFree(p)         (lbl_8042C9A4->rwfree(p))

extern "C" {
void fn_800A8264(EasySelect* self);           // ADVERTISE_CONTROL::Disp
void fn_800A8620(EasySelect* self, s32 flag); // ADVERTISE_CONTROL::~ADVERTISE_CONTROL
void fn_800A8290(void);                       // ADVERTISE_CONTROL::Exec
void Error__7TObjectFPc(void);

extern RsGlobalType RsGlobal;
extern RwEngineMemoryFuncs* lbl_8042C9A4; // RenderWare memory functions
extern u8 lbl_803E8150;                   // the staff-roll font
extern u8 lbl_803E774C;                   // the save data

void fn_80194294(s32 state, void* value);          // RwRenderStateGet
void fn_80194234(s32 state, u32 value);            // RwRenderStateSet
s32 fn_801942C0(s32 type, void* verts, s32 count); // RwIm2DRenderPrimitive
void fn_800D5488(f32 x, f32 y, f32 w, f32 h, void* texture, RwRGBA* colour);
void fn_8012F3D0(void* font, u16* string);
void fn_8012F1F8(void* font, u16* string, f32 x, f32 y, f32 sx, f32 sy, void* line);
void fn_8012F728(void* font);
void fn_8012F14C(void* font);
void fn_801301C8(void* font);
void fn_8012ED38(void);
void fn_8012ECE0(void);
void fn_8012FF6C(void* font);
void fn_800426B4(void* p);
void* fn_800426E0(const char* name, s32* size);
void fn_801A46D0(void* dict);                     // RwTexDictionaryDestroy
void** fn_801A4BBC(void* dict, const char* name); // RwTexDictionaryFindNamedTexture
void* fn_80012994(u32 size);
void fn_800126C8(void* p);
s32 fn_80116D2C(void* save);
s32 fn_80116AE4(s32 a);
s32 fn_80117274(s32 a, s32 b);
s32 fn_801383F0(void* story);
void* memset(void* dst, int c, size_t n);
int sprintf(char* buf, const char* fmt, ...);
int strcmp(const char* a, const char* b);
size_t strlen(const char* s);
}

enum STORY_TYPE { };

struct STORYMANAGE {
	int CheckStoryProgress(STORY_TYPE type, int rank);
};

extern STORYMANAGE StoryManage;

struct ONEFILE {
	ONEFILE(char* name, int mode);
	~ONEFILE();
	void* OneFileLoadTextureDictionay(unsigned int mode, void* buffer);

	u8 unk00[0x58];
};

// ---------------------------------------------------------------------------
// ADV_STAFFROLL

// One RwIm2DVertex.
struct STAFFROLL_VERTEX {
	/* 0x00 */ f32 x;
	/* 0x04 */ f32 y;
	/* 0x08 */ f32 z;
	/* 0x0C */ RwRGBA colour;
	/* 0x10 */ f32 u;
	/* 0x14 */ f32 v;
};

char* ADV_STAFFROLL::STAFF_ROLL;
s32 ADV_STAFFROLL::STAFF_SIZE;
s32 ADV_STAFFROLL::OnPerf;

extern "C" {
void* lbl_17_bss_6C;    // the logo texture dictionary
void* lbl_17_bss_70[9]; // the logo textures
void* lbl_17_bss_94;    // the ending picture dictionary
void* lbl_17_bss_98[4]; // the ending picture ([0] only)

// Texture index of each logo line type.
const s32 lbl_17_rodata_80[9] = { 0, 0, 3, 4, 6, 2, 5, 7, 8 };

char* lbl_17_data_150[9]
    = { "dd_d", "dd_dpl2", "dd_spl2", "sega", "teamlogo", "vsilogo", "rwlogo", "adx", "sofdec" };

// The ending picture archive and texture for each GetMsg result.
char* lbl_17_data_234[6] = {
	"./advertise/%s/adv_ending_a.one",
	"./advertise/%s/adv_ending_b.one",
	"./advertise/%s/adv_ending_c.one",
	"./advertise/%s/adv_ending_d.one",
	"./advertise/%s/adv_ending_e.one",
	"./advertise/%s/adv_ending_f.one",
};
char* lbl_17_data_294[6]
    = { "ending_picA", "ending_picB", "ending_picC", "ending_picD", "ending_picE", "ending_picF" };

// Language directory letters.
char* lbl_17_data_2C8[7] = { "J", "E", "F", "S", "G", "I", "K" };

char* lbl_17_data_2F4 = "ADV_STAFFROLL";

sSTAFFROLLPARAM lbl_17_data_2F8 = { 320.0f, 160.0f, 0.0f, 600.0f };

void __dt__13ADV_STAFFROLLFv(void);
void Disp__13ADV_STAFFROLLFv(void);
void TDisp__7TObjectFv(void);
void PDisp__7TObjectFv(void);
void ImmAftSetRaster__7TObjectFv(void);
void Debug__7TObjectFv(void);
void Render__7TObjectFv(void);
void SetMode__13ADV_STAFFROLLFi(void);
void OnExec__13ADV_STAFFROLLFv(void);

// The virtual table (PS2 __vt__13ADV_STAFFROLL, 0x34 bytes).
void* lbl_17_data_308[13] = {
	0,
	0,
	(void*)__dt__13ADV_STAFFROLLFv,
	(void*)fn_800A8290,
	(void*)Disp__13ADV_STAFFROLLFv,
	(void*)TDisp__7TObjectFv,
	(void*)PDisp__7TObjectFv,
	(void*)ImmAftSetRaster__7TObjectFv,
	(void*)Debug__7TObjectFv,
	(void*)Error__7TObjectFPc,
	(void*)Render__7TObjectFv,
	(void*)SetMode__13ADV_STAFFROLLFi,
	(void*)OnExec__13ADV_STAFFROLLFv,
};
}

int ADV_STAFFROLL::GetMsg()
{
	s32 a = fn_80116D2C(&lbl_803E774C) + 0x624;
	s32 b = fn_80116D2C(&lbl_803E774C) + 0x3C;
	int rank[5];

	memset(rank, 0, sizeof(rank));
	if (MODESWITCH_GET(0x27) != 0) {
		rank[fn_801383F0(&StoryManage)] = 2;
	}
	if (StoryManage.CheckStoryProgress((STORY_TYPE)0, rank[0]) != 100
	    || StoryManage.CheckStoryProgress((STORY_TYPE)1, rank[1]) != 100
	    || StoryManage.CheckStoryProgress((STORY_TYPE)2, rank[2]) != 100
	    || StoryManage.CheckStoryProgress((STORY_TYPE)3, rank[3]) != 100) {
		return 0;
	}
	if (fn_80116AE4(a) != 7) {
		return 1;
	}
	if (StoryManage.CheckStoryProgress((STORY_TYPE)4, rank[4]) != 100) {
		return 2;
	}
	if (fn_80117274(b, 5) != 0x8D) {
		return 3;
	}
	if (MODESWITCH_GET(0x28) != 2) {
		return 4;
	}
	return 5;
}

// Retail keeps RenderQuad out of line in both callers while inlining every
// other helper of the class.
#pragma dont_inline on
void ADV_STAFFROLL::RenderQuad(sSTAFFROLLLINES* line, f32 w, f32 h)
{
	u32 saved;
	STAFFROLL_VERTEX q[4];
	RwRGBA col;

	fn_80194294(1, &saved);
	fn_80194234(1, (u32)lbl_17_bss_70[lbl_17_rodata_80[line->Type]]);
	col = line->Color;

	q[0].x      = line->X;
	q[0].y      = line->Y;
	q[0].z      = 0.5f;
	q[0].colour = col;
	q[0].u      = 0.0f;
	q[0].v      = 0.0f;
	q[1].x      = line->X;
	q[1].y      = line->Y + h;
	q[1].z      = 0.5f;
	q[1].colour = col;
	q[1].u      = 0.0f;
	q[1].v      = 1.0f;
	q[2].x      = line->X + w;
	q[2].y      = line->Y;
	q[2].z      = 0.5f;
	q[2].colour = col;
	q[2].u      = 1.0f;
	q[2].v      = 0.0f;
	q[3].x      = line->X + w;
	q[3].y      = line->Y + h;
	q[3].z      = 0.5f;
	q[3].colour = col;
	q[3].u      = 1.0f;
	q[3].v      = 1.0f;

	fn_801942C0(4, q, 4);
	fn_80194234(1, saved);
}
#pragma dont_inline reset

// Copy one CSV field (honouring double quotes, dropping carriage returns);
// returns the number of source characters consumed.
int ADV_STAFFROLL::GetLine(char* dst, const char* src, char delim) const
{
	int count   = 0;
	int inQuote = 0;

	if (dst == NULL) {
		goto done;
	}
	if (src == NULL) {
		goto done;
	}
	while (TRUE) {
		count++;
		if (*src == 0) {
			break;
		}
		if (*src == '\n') {
			break;
		}
		if (inQuote == 0 && *src == delim) {
			break;
		}
		if (*src == '\r') {
			src++;
			continue;
		}
		if (*src == '"') {
			inQuote = inQuote ? 0 : 1;
			src++;
			continue;
		}
		*dst++ = *src++;
	}
	*dst = 0;
done:
	return count;
}

void ADV_STAFFROLL::Cache() const
{
	for (int i = 0; i != mLineNum; i++) {
		if (mLines[i].Type == 0) {
			fn_8012F3D0(&lbl_803E8150, mLines[i].String);
		}
	}
}

void ADV_STAFFROLL::SpeedAdjust(f32 time)
{
	f32 sum            = 0.0f;
	sSTAFFROLLLINES* p = mLines;
	for (int i = 0; i != mLineNum; i++, p++) {
		sum += p->Height;
	}
	mSpeed = sum / time;
}

// Widen an ASCII string into glyphs; '?' is the copyright sign.
void ADV_STAFFROLL::StrCpy(u16* dst, const char* src) const
{
	while (TRUE) {
		s8 c = *src;
		if (c == 0 || c == '\n') {
			break;
		}
		if (c == '?') {
			*dst++ = 0xA9;
			src++;
		} else {
			src++;
			*dst++ = (u8)c;
		}
	}
	*dst = 0;
}

// Decode one CSV record: a credit name, an indented name or a logo keyword.
void ADV_STAFFROLL::DecodeString(sSTAFFROLLLINES* line, const char* src) const
{
	char buf[0x100];
	int count;

	if (*src == 0 || *src == '\n') {
		count = 0;
	} else {
		count = GetLine(buf, src, ',');
	}
	if (count > 1) {
		int len           = strlen(buf);
		line->X           = mX;
		line->Type        = 0;
		line->String      = (u16*)RwCalloc(len + 1, 2);
		line->Height      = 24.0f;
		line->Color.red   = 0xFF;
		line->Color.green = 0x80;
		line->Color.blue  = 0;
		line->Color.alpha = 0xFF;
		StrCpy(line->String, buf);
		return;
	}

	src += count;
	if (*src == 0 || *src == '\n') {
		count = 0;
	} else {
		count = GetLine(buf, src, ',');
	}
	if (count > 1) {
		int len           = strlen(buf);
		line->X           = mX + mIndent;
		line->Type        = 0;
		line->String      = (u16*)RwCalloc(len + 1, 2);
		line->Height      = 24.0f;
		line->Color.red   = 0xFF;
		line->Color.green = 0xFF;
		line->Color.blue  = 0xFF;
		line->Color.alpha = 0xFF;
		StrCpy(line->String, buf);
		return;
	}

	src += count;
	if (*src == 0 || *src == '\n') {
		count = 0;
	} else {
		count = GetLine(buf, src, ',');
	}
	if (count > 1) {
		line->Height = 128.0f;
		if (strcmp(buf, "SEGA") == 0) {
			line->Type = 2;
		} else if (strcmp(buf, "SONICTEAM") == 0) {
			line->Type = 3;
		} else if (strcmp(buf, "DOLBY") == 0) {
			line->Type = 5;
		} else if (strcmp(buf, "RW") == 0) {
			line->Type = 4;
		} else if (strcmp(buf, "VSI") == 0) {
			line->Type = 6;
		} else if (strcmp(buf, "ADX") == 0) {
			line->Type   = 7;
			line->Height = 256.0f;
		} else if (strcmp(buf, "SOFDEC") == 0) {
			line->Type   = 8;
			line->Height = 256.0f;
		} else {
			line->Type = 2;
		}
		line->X           = (mLogoX - 128.0f) + mX;
		line->String      = NULL;
		line->Color.red   = 0xFF;
		line->Color.green = 0xFF;
		line->Color.blue  = 0xFF;
		line->Color.alpha = 0xFF;
	} else {
		line->Type   = 1;
		line->String = NULL;
		line->Height = 24.0f;
	}
}

int ADV_STAFFROLL::GetLineNum(const char* str, int size) const
{
	int count = 0;
	for (int i = 0; i != size; i++, str++) {
		if (*str == '\n') {
			count++;
		}
	}
	return count;
}

void ADV_STAFFROLL::Decode(const char* csv, int size)
{
	char buf[0x100];
	int i;
	f32 y;
	int lineNum = GetLineNum(csv, size);

	mLines = (sSTAFFROLLLINES*)RwCalloc(sizeof(sSTAFFROLLLINES), lineNum);
	y      = 0.0f;
	for (i = 0; i != lineNum; i++) {
		int consumed = GetLine(buf, csv, 0);
		mLines[i].X  = 0.0f;
		mLines[i].Y  = y;
		DecodeString(&mLines[i], csv);
		y += mLines[i].Height;
		csv += consumed;
		mLineNum++;
	}
}

void ADV_STAFFROLL::ExecInfoWinOut()
{
	s32 c = mFade.red - 0x10;
	if (c <= 0) {
		mFade.red   = 0;
		mFade.green = 0;
		mFade.blue  = 0;
		mNextMode   = 2;
	} else {
		mFade.red   = c;
		mFade.green = c;
		mFade.blue  = c;
	}
}

void ADV_STAFFROLL::ExecInfoWinIn()
{
	u32 c = (u8)mFade.red + 0x10;
	if (c >= 0xFF) {
		mFade.red   = 0xFF;
		mFade.green = 0xFF;
		mFade.blue  = 0xFF;
		mNextMode   = 7;
	} else {
		mFade.red   = c;
		mFade.green = c;
		mFade.blue  = c;
	}
}

void ADV_STAFFROLL::ExecInfoWin()
{
	if (mTimer++ > 600) {
		mNextMode = 8;
	}
}

// The ending picture shown after the scroll.
void ADV_STAFFROLL::DispInfoWin()
{
	u32 s8, s6, s7, s9, sc, s14, s3, s4, se, sa, sb;

	if (lbl_17_bss_98[0] == NULL) {
		return;
	}

	fn_80194294(8, &s8);
	fn_80194294(6, &s6);
	fn_80194294(7, &s7);
	fn_80194294(9, &s9);
	fn_80194294(0xC, &sc);
	fn_80194294(0x14, &s14);
	fn_80194294(3, &s3);
	fn_80194294(4, &s4);
	fn_80194294(0xE, &se);
	fn_80194294(0xA, &sa);
	fn_80194294(0xB, &sb);

	fn_80194234(8, 0);
	fn_80194234(6, 0);
	fn_80194234(7, 2);
	fn_80194234(9, 2);
	fn_80194234(0xC, 1);
	fn_80194234(0x14, 1);
	fn_80194234(3, 3);
	fn_80194234(4, 3);
	fn_80194234(0xE, 0);
	fn_80194234(0xA, 5);
	fn_80194234(0xB, 6);

	fn_800D5488(0.0f, 0.0f, 1024.0f, 512.0f, lbl_17_bss_98[0], &mFade);

	fn_80194234(8, s8);
	fn_80194234(6, s6);
	fn_80194234(7, s7);
	fn_80194234(9, s9);
	fn_80194234(0xC, sc);
	fn_80194234(0x14, s14);
	fn_80194234(3, s3);
	fn_80194234(4, s4);
	fn_80194234(0xE, se);
	fn_80194234(0xA, sa);
	fn_80194234(0xB, sb);
}

void ADV_STAFFROLL::DispStaffRoll()
{
	sSTAFFROLLLINES* p;

	fn_8012F728(&lbl_803E8150);
	p = mLines;
	for (int i = 0; i != mLineNum; i++, p++) {
		if (p->Y + p->Height < 0.0f) {
			continue;
		}
		if ((f32)RsGlobal.maximumHeight < p->Y) {
			continue;
		}
		switch (p->Type) {
			case 0:
				fn_8012F3D0(&lbl_803E8150, p->String);
				fn_8012F1F8(&lbl_803E8150, p->String, p->X, p->Y, 1.0f, 1.0f, p);
				break;
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
				RenderQuad(p, 256.0f, 128.0f);
				break;
			case 7:
			case 8:
				RenderQuad(p, 256.0f, 256.0f);
				break;
		}
	}
	fn_8012F14C(&lbl_803E8150);
}

void ADV_STAFFROLL::ExecStaffRoll()
{
	sSTAFFROLLLINES* last;

	for (int i = 0; i != mLineNum; i++) {
		mLines[i].Y -= mSpeed;
	}
	last = &mLines[mLineNum - 1];
	if (last->Y + last->Height < 0.0f) {
		mNextMode = 6;
	}
}

void ADV_STAFFROLL::Disp()
{
	fn_800A8264(this);
	switch (mMode) {
		case 5:
			DispStaffRoll();
			break;
		case 6:
		case 7:
		case 8:
			DispInfoWin();
			break;
	}
}

void ADV_STAFFROLL::SetMode(int mode) { }

void ADV_STAFFROLL::OnExec()
{
	switch (mMode) {
		case 5:
			ExecStaffRoll();
			break;
		case 6:
			ExecInfoWinIn();
			break;
		case 7:
			ExecInfoWin();
			break;
		case 8:
			ExecInfoWinOut();
			break;
	}
}

ADV_STAFFROLL::~ADV_STAFFROLL()
{
	vtable = lbl_17_data_308;
	if (mLines != NULL) {
		for (int i = 0; i != mLineNum; i++) {
			if (mLines[i].String != NULL) {
				RwFree(mLines[i].String);
			}
		}
		RwFree(mLines);
	}
	OnPerf = 0;
	fn_800A8620(this, 0);
}

ADV_STAFFROLL::ADV_STAFFROLL(
    TObject* parent, const char* csv, int size, const sSTAFFROLLPARAM& param)
    : EasySelect(parent)
{
	vtable      = lbl_17_data_308;
	ClassName   = lbl_17_data_2F4;
	unk1E       = sizeof(ADV_STAFFROLL);
	unk40       = 1;
	unk44       = 1;
	mMode       = 0;
	mNextMode   = 5;
	mSpeed      = 1.0f;
	mX          = param.x;
	mLogoX      = param.logoX;
	mIndent     = param.indent;
	mLines      = NULL;
	mLineNum    = 0;
	mTimer      = 0;
	unk9C       = 0;
	mFade.red   = 0;
	mFade.green = 0;
	mFade.blue  = 0;
	mFade.alpha = 0xFF;

	Decode(csv, size);
	if (MODESWITCH_GET(0x11) == 2) {
		SpeedAdjust(50.0f * param.time / 60.0f);
	} else {
		SpeedAdjust(param.time);
	}
	Cache();
	OnPerf = 1;
}

void ADV_STAFFROLL::Create(TObject* parent, const sSTAFFROLLPARAM& param)
{
	if (STAFF_ROLL != NULL) {
		new ADV_STAFFROLL(parent, STAFF_ROLL, STAFF_SIZE, param);
	}
}

void ADV_STAFFROLL::Create(TObject* parent)
{
	if (STAFF_ROLL != NULL) {
		new ADV_STAFFROLL(parent, STAFF_ROLL, STAFF_SIZE, lbl_17_data_2F8);
	}
}

void ADV_STAFFROLL::Finalize()
{
	if (STAFF_ROLL != NULL) {
		fn_800426B4(STAFF_ROLL);
		STAFF_ROLL = NULL;
		STAFF_SIZE = 0;
	}
	void** p = lbl_17_bss_70;
	for (int i = 0; i < 9; i++) {
		*p++ = NULL;
	}
	if (lbl_17_bss_6C != NULL) {
		fn_801A46D0(lbl_17_bss_6C);
		lbl_17_bss_6C = NULL;
	}
	lbl_17_bss_98[0] = NULL;
	if (lbl_17_bss_94 != NULL) {
		fn_801A46D0(lbl_17_bss_94);
		lbl_17_bss_94 = NULL;
	}
	fn_8012ECE0();
	fn_8012FF6C(&lbl_803E8150);
}

void ADV_STAFFROLL::Initialize()
{
	char path[0x200];
	int region;
	ONEFILE* file;
	void* buffer;
	void** texture;

	fn_801301C8(&lbl_803E8150);
	fn_8012ED38();

	file = new ONEFILE("./advertise/adv_staffroll.one", 0);
	if (file != NULL) {
		buffer = fn_80012994(0x96000);
		if (buffer != NULL) {
			lbl_17_bss_6C = file->OneFileLoadTextureDictionay(2, buffer);
			if (lbl_17_bss_6C != NULL) {
				for (int i = 0; i != 9; i++) {
					texture = fn_801A4BBC(lbl_17_bss_6C, lbl_17_data_150[i]);
					if (texture != NULL) {
						lbl_17_bss_70[i] = *texture;
					}
				}
			}
			fn_800126C8(buffer);
		}
		delete file;
	}

	region = MODESWITCH_GET(0x13);
	if (region < 0 || region >= 7) {
		region = 1;
	}
	sprintf(path, lbl_17_data_234[GetMsg()], lbl_17_data_2C8[region]);

	ONEFILE* file2;
	void* buffer2;
	file2 = new ONEFILE(path, 0);
	if (file2 != NULL) {
		buffer2 = fn_80012994(0x96000);
		if (buffer2 != NULL) {
			lbl_17_bss_94 = file2->OneFileLoadTextureDictionay(2, buffer2);
			if (lbl_17_bss_94 != NULL) {
				texture = fn_801A4BBC(lbl_17_bss_94, lbl_17_data_294[GetMsg()]);
				if (texture != NULL) {
					lbl_17_bss_98[0] = *texture;
				}
			}
			fn_800126C8(buffer2);
		}
		delete file2;
	}

	STAFF_ROLL = (char*)fn_800426E0("./text/staffroll.csv", &STAFF_SIZE);
}

// TObject's empty display hooks, shared with ADV_WINDOW's table.
extern "C" void TDisp__7TObjectFv(void) { }

extern "C" void PDisp__7TObjectFv(void) { }

extern "C" void ImmAftSetRaster__7TObjectFv(void) { }

extern "C" void Debug__7TObjectFv(void) { }

extern "C" void Render__7TObjectFv(void) { }
