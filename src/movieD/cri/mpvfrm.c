/*
 * CRI MPV picture decoding entry points for movieD.
 *
 * Decodes or skips one picture of an MPEG video stream given as a memory
 * chunk or as a stream joint. The MPV_* and MPVFRM_* names and their order
 * are CORROBORATED by the PS2 build symbols (the GameCube code emits them in
 * reverse order); the error codes are VERIFIED from the retail code. The
 * GameCube decoder core called here has no PS2 counterpart and keeps its
 * address names.
 */
#include "types.h"
#include "cri/mpv.h"
#include "cri/sjmem.h"

#define MPVFRM_ERR_DECODE 0xFF030209
#define MPVFRM_ERR_SKIP   0xFF03020A
#define MPVFRM_ERR_NOPIC  0xFF030305

/* Start codes that end a skipped picture. */
#define MPVFRM_DLM_NEXT (MPV_DLM_PIC | MPV_DLM_GOP | MPV_DLM_SEQ | MPV_DLM_SEQEND)

/* GameCube decoder core (address names, no PS2 counterpart). */
void fn_17_11974(void);
void fn_17_15B5C(MPV mpv);
void fn_17_15B7C(MPV mpv);
s32 fn_17_183B0(CriStream* sj, s32 id, s32 len);
s32 fn_17_18620(MPV mpv, CriStream* sj);
s32 fn_17_188B0(CriStream* sj);
void fn_17_2146C(void);
void fn_17_21494(MPV mpv);
void fn_17_21498(MPV mpv);
s32 fn_17_2F0FC(MPV mpv, CriStream* sj, MpvFrm* frm);
void fn_17_501D4(u32* gqr); /* restore GQR2..GQR7 */
void fn_17_50208(u32* gqr); /* save GQR2..GQR7 */

s32 MPV_DecodeFrm(MPV mpv, CriChunk* ck, s32* nbyte, MpvFrm* frm)
{
	CriStream* sj;
	s32 ret;

	sj = fn_80220A04(ck->addr, ck->size);
	if (sj == NULL) {
		return -1;
	}
	ret    = MPV_DecodeFrmSj(mpv, sj, frm);
	*nbyte = ck->size - sj->vtbl->get(sj, 1);
	sj->vtbl->destroy(sj);
	return ret;
}

s32 MPV_SkipFrm(MPV mpv, CriChunk* ck, s32* nbyte)
{
	u8* addr;
	s32 size;
	u8* dlm;
	s32 err;

	if (MPVLIB_CheckHn(mpv) != 0) {
		return MPVERR_SetCode(NULL, MPVFRM_ERR_SKIP);
	}
	addr = (u8*)ck->addr;
	size = ck->size;
	dlm  = MPV_SearchDelim(addr, size, MPVFRM_DLM_NEXT);
	if (dlm == NULL) {
		*nbyte = size;
		err    = MPVFRM_ERR_NOPIC;
	} else {
		err    = 0;
		*nbyte = dlm - addr;
	}
	return MPVERR_SetCode(mpv, err);
}

void MPVFRM_Init(void) { }

s32 MPV_DecodeFrmSj(MPV mpv, CriStream* sj, MpvFrm* frm)
{
	u32 gqr[8];
	s32 ret;
	s32 cnt0;
	s32 cnt1;

	if (MPVLIB_CheckHn(mpv) != 0) {
		return MPVERR_SetCode(NULL, MPVFRM_ERR_DECODE);
	}
	fn_17_50208(gqr);
	fn_17_2146C();
	fn_17_11974();
	if (mpv->unk12D4 == 2) {
		return fn_17_2F0FC(mpv, sj, frm);
	}
	cnt0     = mpv->err.unkC;
	cnt1     = mpv->err.unk10;
	mpv->frm = *frm;
	fn_17_21498(mpv);
	fn_17_15B7C(mpv);
	fn_17_15B5C(mpv);
	ret = fn_17_18620(mpv, sj);
	fn_17_21494(mpv);
	*frm->atr  = mpv->atr;
	frm->unk28 = mpv->err.unkC - cnt0;
	frm->unk2C = mpv->err.unk10 - cnt1;
	fn_17_501D4(gqr);
	return ret;
}

s32 MPV_SkipFrmSj(MPV mpv, CriStream* sj)
{
	s32 err;
	s32 dlm;

	if (MPVLIB_CheckHn(mpv) != 0) {
		return MPVERR_SetCode(NULL, MPVFRM_ERR_SKIP);
	}
	err = MPVFRM_ERR_NOPIC;
	for (;;) {
		dlm = fn_17_188B0(sj);
		if (dlm == 0) {
			break;
		}
		if (dlm & MPVFRM_DLM_NEXT) {
			err = 0;
			break;
		}
		if (fn_17_183B0(sj, 1, 4) != 4) {
			break;
		}
	}
	return MPVERR_SetCode(mpv, err);
}
