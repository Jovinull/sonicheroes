extern "C" {
int fn_16_F20(void*, int);
int fn_16_1CF24(void*);
int fn_16_1CF50(void*);
extern void* lbl_8042C180;

unsigned char fn_16_1D028(char* arg0)
{
	if (fn_16_F20(lbl_8042C180, 0x1F)) {
		return 0;
	}
	switch (arg0[0xB8]) {
		case 0:
		case 3:
			return 1;
		case 1:
		case 4:
			return fn_16_1CF24(arg0) == 0;
		case 2:
		case 5:
			return fn_16_1CF50(arg0) == 0;
		default:
			return 1;
	}
}
}
