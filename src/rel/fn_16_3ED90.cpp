extern "C" {
void* __nw__10TObjSampleFUl(unsigned long);
void* fn_16_3E740(void*, int, void*, int, int, int, int, int);
extern void* lbl_80288E0C[];
extern void* lbl_8042C104;

void fn_16_3ED90(int arg0, int arg1, int arg2, int arg3)
{
	void* p;
	int i;

	for (i = 0; i < 4; i++) {
		if (lbl_80288E0C[i] == 0) {
			break;
		}
	}
	p = __nw__10TObjSampleFUl(0x394);
	if (p) {
		p = fn_16_3E740(p, 1, lbl_8042C104, arg0, arg1, arg2, arg3, i);
	}
}
}
