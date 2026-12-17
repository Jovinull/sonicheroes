#ifndef MOVIED_ADV_STAFFROLL_H
#define MOVIED_ADV_STAFFROLL_H

#include "movieD/movie_manager.h"
#include "movieD/tobject.h"

// The ADV_* screen base and the staff-roll class (movieD/adv_staffroll.cpp).

// PS2 ADVERTISE_CONTROL; main.dol names its constructor EasySelect.
class EasySelect : public TObject
{
public:
	EasySelect(TObject* parent);

	/* 0x28 */ s32 mMode;
	/* 0x2C */ s32 mNextMode;
	/* 0x30 */ u8 unk30[0x40 - 0x30];
	/* 0x40 */ s32 unk40;
	/* 0x44 */ s32 unk44;
	/* 0x48 */ u8 unk48[0x80 - 0x48];
};

// One decoded credits line (PS2 field names Color, Type, Height, String).
struct sSTAFFROLLLINES {
	/* 0x00 */ RwRGBA Color;
	/* 0x04 */ s32 Type; // 0 text, 1 blank, 2-8 a logo
	/* 0x08 */ f32 X;
	/* 0x0C */ f32 Y; // scrolls up
	/* 0x10 */ f32 Height;
	/* 0x14 */ u16* String;
}; // 0x18

// Field names are UNKNOWN; the default is { 320, 160, 0, 600 }.
struct sSTAFFROLLPARAM {
	/* 0x00 */ f32 x;
	/* 0x04 */ f32 logoX;
	/* 0x08 */ f32 indent;
	/* 0x0C */ f32 time; // scroll time in frames
};

class ADV_STAFFROLL : public EasySelect
{
public:
	ADV_STAFFROLL(TObject* parent, const char* csv, int size, const sSTAFFROLLPARAM& param);
	~ADV_STAFFROLL();

	static int GetMsg();
	void RenderQuad(sSTAFFROLLLINES* line, f32 w, f32 h);
	int GetLine(char* dst, const char* src, char delim) const;
	void Cache() const;
	void SpeedAdjust(f32 time);
	void StrCpy(u16* dst, const char* src) const;
	void DecodeString(sSTAFFROLLLINES* line, const char* src) const;
	int GetLineNum(const char* str, int size) const;
	void Decode(const char* csv, int size);
	void ExecInfoWinOut();
	void ExecInfoWinIn();
	void ExecInfoWin();
	void DispInfoWin();
	void DispStaffRoll();
	void ExecStaffRoll();
	void Disp();
	void SetMode(int mode);
	void OnExec();

	static void Create(TObject* parent, const sSTAFFROLLPARAM& param);
	static void Create(TObject* parent);
	static void Finalize();
	static void Initialize();

	static char* STAFF_ROLL;
	static s32 STAFF_SIZE;
	static s32 OnPerf;

	/* 0x80 */ f32 mSpeed;
	/* 0x84 */ sSTAFFROLLLINES* mLines;
	/* 0x88 */ s32 mLineNum;
	/* 0x8C */ f32 mX;
	/* 0x90 */ f32 mLogoX;
	/* 0x94 */ f32 mIndent;
	/* 0x98 */ s32 mTimer;
	/* 0x9C */ s32 unk9C;
	/* 0xA0 */ RwRGBA mFade;
}; // 0xA4

#endif
