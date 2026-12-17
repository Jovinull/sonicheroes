/*
 * CRI MPV stream information getters for movieD.
 *
 * Returns the attributes of the last decoded picture and values of the last
 * sequence header. The MPV_* names and their order are CORROBORATED by the
 * PS2 build symbols (the GameCube code emits them in reverse order); the
 * error codes are VERIFIED from the retail code. The PS2 symbols do not name
 * the file; this unit name is inferred.
 */
#include "types.h"
#include "cri/mpv.h"

#define MPVINF_ERR_GETPICATR  0xFF03020C
#define MPVINF_ERR_GETBITRATE 0xFF03020D
#define MPVINF_ERR_GETLINKFLG 0xFF03020E
#define MPVINF_ERR_GETVBV     0xFF03020F

/* bit_rate value of a variable bit rate stream. */
#define MPVINF_BITRATE_VBR 0x3FFFF

s32 MPV_GetPicAtr(MPV mpv, MpvPicAtr* atr)
{
	if (MPVLIB_CheckHn(mpv) != 0) {
		return MPVERR_SetCode(NULL, MPVINF_ERR_GETPICATR);
	}
	*atr = mpv->atr;
	return 0;
}

s32 MPV_GetBitRate(MPV mpv, s32* bitrate)
{
	if (MPVLIB_CheckHn(mpv) != 0) {
		return MPVERR_SetCode(NULL, MPVINF_ERR_GETBITRATE);
	}
	*bitrate = mpv->bitrate;
	return 0;
}

s32 MPV_GetVbvBufSiz(MPV mpv, s32* vbvsiz, s32* vbvdelay, s32* vbvocc)
{
	s32 bitrate;

	if (MPVLIB_CheckHn(mpv) != 0) {
		return MPVERR_SetCode(NULL, MPVINF_ERR_GETVBV);
	}
	*vbvsiz   = mpv->vbvsiz << 11;
	*vbvdelay = mpv->vbvdelay;
	bitrate   = mpv->bitrate;
	if (bitrate == MPVINF_BITRATE_VBR) {
		*vbvocc = -1;
	} else {
		*vbvocc = mpv->vbvdelay * bitrate / 1800;
	}
	return 0;
}

s32 MPV_GetLinkFlg(MPV mpv, s32* flg0, s32* flg1)
{
	if (MPVLIB_CheckHn(mpv) != 0) {
		return MPVERR_SetCode(NULL, MPVINF_ERR_GETLINKFLG);
	}
	*flg0 = mpv->closedgop;
	*flg1 = mpv->brokenlink;
	return 0;
}
