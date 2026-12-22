typedef int s32;
extern "C" void fn_16_469A0(void*, void*, s32);
extern "C" void fn_16_46A00(register char* arg0)
{
	*(s32*)(arg0 + 0x28) = 3;
	fn_16_469A0(arg0, arg0 + 0x2C, 0xFF);
}
