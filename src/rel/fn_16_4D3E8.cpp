extern "C" {
void copyVec3(void*, void*);
extern void* lbl_8042C1F8;
extern void* lbl_8042C208;

void fn_16_4D3E8(void* arg0)
{
	void* p;
	if (lbl_8042C1F8 == 0 || (p = lbl_8042C208) != 0) {
		copyVec3(arg0, p);
	}
}
}
