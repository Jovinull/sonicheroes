#include "types.h"

extern "C" u8* lbl_8042C1D0;
extern "C" u8* lbl_8042C298;
extern "C" u8 lbl_802FF5A0[];

extern "C" void fn_801A4C84(void*);
extern "C" void LoadOneFile__7ONEFILEFPc(void*, void*);
extern "C" void* CheckFileID__7ONEFILEFPc(void*, const char*);
extern "C" void* LoadClumpEx__7ONEFILEFUiPc(void*, void*, void*);

extern "C" void* fn_16_4DB7C(s32 arg0)
{
	void* p;

	fn_801A4C84(*(void**)(lbl_8042C1D0 + 0x8C18));
	LoadOneFile__7ONEFILEFPc(*(void**)(lbl_8042C298 + 0xA50), lbl_802FF5A0);
	p = LoadClumpEx__7ONEFILEFUiPc(*(void**)(lbl_8042C298 + 0xA50),
	    CheckFileID__7ONEFILEFPc(*(void**)(lbl_8042C298 + 0xA50), (const char*)arg0), lbl_802FF5A0);
	return p;
}
