#ifndef MOVIED_TOBJECT_H
#define MOVIED_TOBJECT_H

#include "types.h"

#ifndef MOVIED_SIZE_T
#define MOVIED_SIZE_T
typedef unsigned long size_t;
#endif

// main.dol's task heap and task base class, as movieD uses them. Only the
// header fields this module touches are named (PS2 names where known).

struct THeapCtrl {
	void* Malloc(u32 size);
	void Free(void* p);
};

extern "C" THeapCtrl* lbl_8042C148; // the task heap

class TObject
{
public:
	TObject(TObject* parent);

	static void* operator new(size_t size) { return lbl_8042C148->Malloc(size); }
	static void operator delete(void* p) { lbl_8042C148->Free(p); }
	void Kill() { Signal |= 1; }

	/* 0x00 */ const char* ClassName;
	/* 0x04 */ u16 Signal;
	/* 0x06 */ u8 unk06[0x18 - 0x06];
	/* 0x18 */ void* vtable; // written out as data: see adv_staffroll.cpp
	/* 0x1C */ u16 unk1C;
	/* 0x1E */ u16 unk1E; // the ADV screens store their object size here
	/* 0x20 */ u8 unk20[0x28 - 0x20];
}; // 0x28

#endif
