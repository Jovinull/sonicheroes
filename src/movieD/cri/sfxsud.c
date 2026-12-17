/*
 * CRI SFX picture user data (SUD) accessors for movieD.
 *
 * Stores the picture user data of a frame in the SFX handle and answers the
 * frame-type questions through the SUD analyzers. The SFXSUD_* and SFX_*
 * names and their order are CORROBORATED by the PS2 build symbols (the
 * GameCube code emits them in reverse order); the PS2 SFX_GetTypeInterlace
 * accessor is not present in this module.
 */
#include "types.h"
#include "cri/sfxset.h"

extern s32 fn_17_8918(const char* data, s32 size);
extern s32 fn_17_8968(const char* data, s32 size);
extern void fn_17_8B3C(void);
extern void fn_17_8B68(void);

void SFXSUD_Init(void)
{
	fn_17_8B68();
}

void SFXSUD_Finish(void)
{
	fn_17_8B3C();
}

void SFX_SetPicUsrDat(SfxHandle* handle, const char* data, s32 size)
{
	handle->picusr    = data;
	handle->picusrsiz = size;
}

s32 SFX_IsEnablePicUsr(SfxHandle* handle)
{
	return handle->picusr != NULL;
}

s32 SFX_GetTypeDivField(SfxHandle* handle)
{
	return fn_17_8968(handle->picusr, handle->picusrsiz);
}

s32 SFX_GetTypeCcs(SfxHandle* handle)
{
	return fn_17_8918(handle->picusr, handle->picusrsiz);
}
