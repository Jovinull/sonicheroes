#include "cri/mwsfd.h"

/*
 * CRI Sofdec audio-output unit: .text 0x5157C--0x5160C (4 functions). The
 * file name is a placeholder; the original one is UNKNOWN.
 *
 * The PS2 build carries the same four MWSFRNA_* wrappers in the reverse order
 * and names their SFD callees (CORROBORATED).
 */

extern void SFD_SetOutVol(void* sfd, s32 vol);
extern s32 SFD_GetOutVol(void* sfd);
extern void SFD_SetOutPan(void* sfd, s32 ch, s32 pan);
extern s32 SFD_GetOutPan(void* sfd, s32 ch);

void MWSFRNA_SetOutVol(MwsfdHn mwply, s32 vol)
{
	SFD_SetOutVol(mwply->sfd, vol);
}

s32 MWSFRNA_GetOutVol(MwsfdHn mwply)
{
	return SFD_GetOutVol(mwply->sfd);
}

void MWSFRNA_SetOutPan(MwsfdHn mwply, s32 ch, s32 pan)
{
	SFD_SetOutPan(mwply->sfd, ch, pan);
}

s32 MWSFRNA_GetOutPan(MwsfdHn mwply, s32 ch)
{
	return SFD_GetOutPan(mwply->sfd, ch);
}
