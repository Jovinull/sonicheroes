#include "types.h"

extern "C" {
void* __nw__10TObjSampleFUl(u32);
void* fn_16_3E740(void*, int, void*, int, void*, void*, void*, int);
extern void* lbl_8042C104;
extern void* lbl_80288E0C[];

void fn_16_3EE40(int arg0, void* arg1)
{
	int i;
	void* p;

	for (i = 0; i < 4; i++) {
		if (lbl_80288E0C[i] == NULL) {
			break;
		}
	}
	p = __nw__10TObjSampleFUl(0x394);
	if (p != NULL) {
		p = fn_16_3E740(p, 1, lbl_8042C104, arg0, arg1, NULL, NULL, i);
	}
}
}
