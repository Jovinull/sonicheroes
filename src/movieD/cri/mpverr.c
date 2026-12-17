/*
 * CRI MPV error handling for movieD.
 *
 * Records the last error code of the library or of a decoder handle and
 * reports it to the registered callback. The MPVERR_*, MPV_* and mpverr_*
 * names and their order are CORROBORATED by the PS2 build symbols (the
 * GameCube code emits them in reverse order); the error codes are VERIFIED
 * from the retail code and mpverrinf is the PS2 object name.
 */
#include "types.h"
#include "cri/mpv.h"

#define MPVERR_ERR_SETERRFN  0xFF030203
#define MPVERR_ERR_GETERRINF 0xFF030204

MpvErrInf mpverrinf;

void mpverr_SetCodeSub(MpvErrInf* err, s32 code);

void MPVERR_Init(void)
{
	MPVERR_InitErrInf(&mpverrinf);
}

void MPVERR_InitErrInf(MpvErrInf* err)
{
	err->fn    = NULL;
	err->obj   = NULL;
	err->code  = 0;
	err->unkC  = 0;
	err->unk10 = 0;
}

s32 MPV_SetErrFunc(MPV mpv, MpvErrFn fn, void* obj)
{
	if (MPVLIB_CheckHn(mpv) != 0) {
		return MPVERR_SetCode(NULL, MPVERR_ERR_SETERRFN);
	}
	mpv->err.fn  = fn;
	mpv->err.obj = obj;
	return 0;
}

s32 MPV_GetErrInf(MPV mpv, MpvErrInf* err)
{
	if (MPVLIB_CheckHn(mpv) != 0) {
		return MPVERR_SetCode(NULL, MPVERR_ERR_GETERRINF);
	}
	*err = mpv->err;
	return 0;
}

s32 MPVERR_SetCode(MPV mpv, s32 code)
{
	if (mpv == NULL) {
		mpverr_SetCodeSub(&mpverrinf, code);
	} else {
		mpverr_SetCodeSub(&mpv->err, code);
	}
	return code;
}

void mpverr_SetCodeSub(MpvErrInf* err, s32 code)
{
	err->code = code;
	if (code != 0 && err->fn != NULL) {
		err->fn(err->obj, code);
	}
}
