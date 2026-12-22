#include "types.h"

struct Unk4CB5C {
	u8 unk000[0x25E];
	s8 unk25E;
};

extern "C" {
s32 fn_16_57BAC(s32 arg0);
extern Unk4CB5C* lbl_802AD0D0[];
}

extern "C" s32 fn_16_4CB5C(s32 arg0)
{
	s32 i = fn_16_57BAC(arg0);
	Unk4CB5C* p;

	if (i < 0) {
		for (;;) {
		}
	}
	p = lbl_802AD0D0[i];
	if (p == NULL) {
		for (;;) {
		}
	}
	return p->unk25E;
}
