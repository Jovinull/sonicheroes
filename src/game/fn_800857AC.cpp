// Player translation unit at 0x800857AC-0x80089114 (HYPOTHESIS: its large functions create and
// update TObjOldPlayer characters; the original file name is UNKNOWN). It has to be one split:
// the exception-table entries of the four collision-hit getters at its end (fn_8008902C,
// fn_80089068, fn_8008909C, fn_800890E0) come before the entry of its first function,
// fn_800857AC, so the linker placed them as one object.
//
// NonMatching: only the small accessors at the end of the unit are written so far. fn_800857AC,
// fn_80086818, fn_80086D60, fn_80087030, dtor_80087F84, fn_80087FE4, fn_80088398, fn_8008873C and
// fn_80088ADC are still missing, so the linked object is the retail one.
//
// The accessors read members of objects whose types are UNKNOWN; their structs below are local
// views, named after the function that uses them.
#include "types.h"

extern "C" double __fabs(double x);

// Returns the address of the member at +0x4C of an object whose type is UNKNOWN.
struct Obj80088F64 {
	unsigned char pad0[0x4C];
	unsigned char f4C[1]; // 0x4C (type and size UNKNOWN)
};

extern "C" unsigned char* fn_80088F64(Obj80088F64* o)
{
	return o->f4C;
}

// Returns the word at +0x628 of the object (the same field fn_80089134 and fn_8008915C test).
struct Obj80088F6C {
	unsigned char pad0[0x628];
	int f628; // 0x628
};

extern "C" int fn_80088F6C(Obj80088F6C* o)
{
	return o->f628;
}

// Returns the word at +0x140 of an object whose type is UNKNOWN.
struct Obj80088F74 {
	unsigned char pad0[0x140];
	int f140; // 0x140
};

extern "C" int fn_80088F74(Obj80088F74* o)
{
	return o->f140;
}

// Returns the signed half-word at +0x1FE of an object whose type is UNKNOWN.
struct Obj80088F7C {
	u8 pad0[0x1FE];
	s16 f1FE; // 0x1FE
};

extern "C" s16 fn_80088F7C(Obj80088F7C* o)
{
	return o->f1FE;
}

// Returns the entry of the word table at +0x114 picked by the signed byte at +0x3B. In the team
// record read by rel/key_check_player.cpp that byte is the leader slot (+0x3A is the partner, see
// fn_80088FA8), so this is likely the team's leader (HYPOTHESIS; the table's element type is
// UNKNOWN).
struct Team80088F84 {
	u8 pad0[0x3B];
	s8 leader; // 0x3B
	u8 pad3C[0xD8];
	void* members[1]; // 0x114
};

extern "C" void* fn_80088F84(Team80088F84* team)
{
	return team->members[team->leader];
}

// Returns the signed byte at +0x265 of an object whose type is UNKNOWN.
struct Obj80088F9C {
	u8 pad0[0x265];
	s8 f265; // 0x265
};

extern "C" int fn_80088F9C(Obj80088F9C* o)
{
	return o->f265;
}

// Returns the entry of the word table at +0x114 picked by the signed byte at +0x3A, the partner
// slot of the team record read by rel/key_check_player.cpp (HYPOTHESIS; see fn_80088F84).
struct Team80088FA8 {
	u8 pad0[0x3A];
	s8 partner; // 0x3A
	u8 pad3B[0xD9];
	void* members[1]; // 0x114
};

extern "C" void* fn_80088FA8(Team80088FA8* team)
{
	return team->members[team->partner];
}

// Returns one signed byte of the byte table at +0x208 of an object whose type is UNKNOWN.
struct Obj80088FC0 {
	u8 pad0[0x208];
	s8 f208[1]; // 0x208 (length UNKNOWN)
};

extern "C" int fn_80088FC0(Obj80088FC0* o, int i)
{
	return o->f208[i];
}

// Returns the absolute value of a float. The retail register use (fabs into f0, then frsp back to
// f1) is reproduced only when the call goes through two inline wrappers, float -> double -> the
// __fabs intrinsic, the shape of MSL's fabsf/fabs (HYPOTHESIS: the original called fabsf; the
// project's MSL math.h has no fabs or fabsf yet, so both wrappers are local here).
inline double fabs(double x)
{
	return __fabs(x);
}

inline float fabsf(float x)
{
	return (float)fabs((double)x);
}

extern "C" float fn_80088FD0(float x)
{
	return fabsf(x);
}

// Returns the signed byte at +0x121 of an object whose type is UNKNOWN.
struct Obj80088FDC {
	u8 pad0[0x121];
	s8 f121; // 0x121
};

extern "C" int fn_80088FDC(Obj80088FDC* o)
{
	return o->f121;
}

// Returns the word at +0x154 of an object whose type is UNKNOWN.
struct Obj80088FE8 {
	unsigned char pad0[0x154];
	int f154; // 0x154
};

extern "C" int fn_80088FE8(Obj80088FE8* o)
{
	return o->f154;
}

// Returns the word at +0x10 of an object whose type is UNKNOWN (fn_80088FF8 reads it as a pointer
// to an array of 0x30-byte records).
struct Obj80088FF0 {
	unsigned char pad0[0x10];
	int f10; // 0x10
};

extern "C" int fn_80088FF0(Obj80088FF0* o)
{
	return o->f10;
}

// Returns the byte at +0x1 of record i of the 0x30-byte record array that +0x10 points to, or -1
// when i is outside 0..7 (the array length 8 is inferred from the bound). The types are UNKNOWN.
struct Rec80088FF8 {
	u8 f0; // 0x00
	u8 f1; // 0x01
	u8 pad2[0x2E];
};

struct Obj80088FF8 {
	u8 pad0[0x10];
	Rec80088FF8* recs; // 0x10
};

extern "C" int fn_80088FF8(Obj80088FF8* o, int i)
{
	if (i < 0) {
		return -1;
	}
	if (i >= 8) {
		return -1;
	}
	return o->recs[i].f1;
}

// Returns the object behind the hit that fn_80020EEC finds, or NULL (what that query looks for is
// UNKNOWN).
// The hit record's +0x4 word is the hitting object, as in rel/key_check_player.cpp; the shape
// matches the PS2 build's small C_COLLI hit getters (CORROBORATED only by shape, so the name stays
// unassigned).
struct Hit8008902C {
	u8 pad0[0x4];
	void* hitter; // 0x4
};

extern "C" Hit8008902C* fn_80020EEC(void* colli);

extern "C" void* fn_8008902C(void* colli)
{
	Hit8008902C* hit = fn_80020EEC(colli);
	if (hit != NULL) {
		return hit->hitter;
	}
	return NULL;
}

// Returns the unsigned half-word at the start of an object whose type is UNKNOWN.
extern "C" u16 fn_80089060(u16* o)
{
	return *o;
}

// Returns the object behind the first hit of the given kind that fn_80020BD8 finds, or NULL.
// The hit record's +0x4 word is the hitting object, as in rel/key_check_player.cpp; the shape
// matches the PS2 build's small C_COLLI hit getters (CORROBORATED only by shape, so the name stays
// unassigned).
struct Hit80089068 {
	u8 pad0[0x4];
	void* hitter; // 0x4
};

extern "C" Hit80089068* fn_80020BD8(void* colli, s32 kind);

extern "C" void* fn_80089068(void* colli, s32 kind)
{
	Hit80089068* hit = fn_80020BD8(colli, kind);
	if (hit != NULL) {
		return hit->hitter;
	}
	return NULL;
}

// Returns the object behind the hit that fn_80020FD8 finds, or NULL (what that query looks for is
// UNKNOWN).
// The hit record's +0x4 word is the hitting object, as in rel/key_check_player.cpp; the shape
// matches the PS2 build's small C_COLLI hit getters (CORROBORATED only by shape, so the name stays
// unassigned).
struct Hit8008909C {
	u8 pad0[0x4];
	void* hitter; // 0x4
};

extern "C" Hit8008909C* fn_80020FD8(void* colli);

extern "C" void* fn_8008909C(void* colli)
{
	Hit8008909C* hit = fn_80020FD8(colli);
	if (hit != NULL) {
		return hit->hitter;
	}
	return NULL;
}

// Returns the address of the member at +0x60 of an object whose type is UNKNOWN.
struct Obj800890D0 {
	unsigned char pad0[0x60];
	unsigned char f60[1]; // 0x60 (type and size UNKNOWN)
};

extern "C" unsigned char* fn_800890D0(Obj800890D0* o)
{
	return o->f60;
}

// Returns the word at +0x78 of an object whose type is UNKNOWN.
struct Obj800890D8 {
	unsigned char pad0[0x78];
	int f78; // 0x78
};

extern "C" int fn_800890D8(Obj800890D8* o)
{
	return o->f78;
}

// Returns the object behind the hit that fn_80020E00 finds, or NULL (what that query looks for is
// UNKNOWN).
// The hit record's +0x4 word is the hitting object, as in rel/key_check_player.cpp; the shape
// matches the PS2 build's small C_COLLI hit getters (CORROBORATED only by shape, so the name stays
// unassigned).
struct Hit800890E0 {
	u8 pad0[0x4];
	void* hitter; // 0x4
};

extern "C" Hit800890E0* fn_80020E00(void* colli);

extern "C" void* fn_800890E0(void* colli)
{
	Hit800890E0* hit = fn_80020E00(colli);
	if (hit != NULL) {
		return hit->hitter;
	}
	return NULL;
}
