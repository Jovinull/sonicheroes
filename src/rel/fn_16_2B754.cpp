typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef int s32;
struct Unk2B754Sub {
	s32 unk00;
	s8* unk04;
};
struct Unk2B754 {
	u8 unk00[0x28];
	u16 unk28;
	u8 unk2A[6];
	Unk2B754Sub* unk30;
	s32 unk34;
	Unk2B754* unk38;
};
extern "C" {
Unk2B754* fn_16_33DC(s32, u8);
extern s32 lbl_8042C298;
s32 fn_16_2B754(s32 arg0)
{
	Unk2B754* p;
	for (p = fn_16_33DC(lbl_8042C298, 0x78); p != 0; p = p->unk38) {
		if (p->unk28 == 0x28) {
			Unk2B754Sub* q = p->unk30;
			if (q != 0 && q->unk04 != 0 && *q->unk04 == arg0) {
				*q->unk04 = -1;
				return 1;
			}
		}
	}
	return 0;
}
}
