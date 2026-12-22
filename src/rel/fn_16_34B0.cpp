struct Unk34B0 {
	char unk00[0x28];
	unsigned short unk28;
	char unk2A[6];
	struct Unk34B0Sub* unk30;
	int unk34;
	Unk34B0* unk38;
};
struct Unk34B0Sub {
	char unk00[0x10];
	int unk10;
};
extern "C" {
extern int lbl_8042C298;
Unk34B0* fn_16_33DC(int, unsigned char);
int fn_16_34B0(unsigned char arg0)
{
	Unk34B0* p = fn_16_33DC(lbl_8042C298, arg0);
	while (p != 0) {
		if (p->unk28 == 5 || p->unk28 == 7 || p->unk28 == 6 || p->unk28 == 0x1104) {
			Unk34B0Sub* q = p->unk30;
			if (q != 0 && q->unk10 != 0)
				return 0;
		}
		p = p->unk38;
	}
	return 1;
}
}
