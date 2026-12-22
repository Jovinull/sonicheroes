typedef unsigned char u8;
typedef signed char s8;
extern "C" {
int fn_16_1F5DC(void*);
int fn_16_1F608(void*);
int fn_16_F20(void*, int);
extern void* lbl_8042C180;
u8 fn_16_1F6E0(void* arg0)
{
	if (fn_16_F20(lbl_8042C180, 0x1F)) {
		return 0;
	}
	switch (*(s8*)((char*)arg0 + 0xB8)) {
		case 0:
		case 3:
			return 1;
		case 1:
		case 4:
			return fn_16_1F5DC(arg0) == 0;
		case 2:
		case 5:
			return fn_16_1F608(arg0) == 0;
		default:
			return 1;
	}
}
}
