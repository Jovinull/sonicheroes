/*
 * CRI MPEG system stream header queries (MPSGET) for movieD.
 *
 * Returns copies of the last pack, system and packet headers decoded by a
 * parser handle. The MPS_Get*Hd and MPSGET_* names and their order are
 * CORROBORATED by the PS2 build symbols (the GameCube code emits them in
 * reverse order).
 */
#include "types.h"
#include "cri/mps.h"

/* MPSLIB_SetErr codes. */
#define MPSGET_ERR_PACK 0xFF020201
#define MPSGET_ERR_SYS  0xFF020202
#define MPSGET_ERR_PKET 0xFF020203

void MPSGET_Init(void) { }

void MPSGET_Finish(void) { }

s32 MPS_GetPackHd(MPS mps, MpsPackHd* pack)
{
	if (MPSLIB_CheckHn(mps) != 0) {
		return MPSLIB_SetErr(NULL, MPSGET_ERR_PACK);
	}
	*pack = mps->pack;
	return 0;
}

s32 MPS_GetSysHd(MPS mps, MpsSysHd* sys, s32 no)
{
	if (MPSLIB_CheckHn(mps) != 0) {
		return MPSLIB_SetErr(NULL, MPSGET_ERR_SYS);
	}
	*sys = mps->sys[no];
	return 0;
}

s32 MPS_GetLastSysHd(MPS mps, MpsSysHd* sys)
{
	if (MPSLIB_CheckHn(mps) != 0) {
		return MPSLIB_SetErr(NULL, MPSGET_ERR_SYS);
	}
	*sys = mps->lastsys;
	return 0;
}

s32 MPS_GetPketHd(MPS mps, MpsPketHd* pket)
{
	if (MPSLIB_CheckHn(mps) != 0) {
		return MPSLIB_SetErr(NULL, MPSGET_ERR_PKET);
	}
	*pket = mps->pket;
	return 0;
}
