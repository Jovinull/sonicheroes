#include "cri/stm.h"

/*
 * CRI Sofdec stream unit: .text 0x52530--0x528C8. The file name is a
 * placeholder; the original one is UNKNOWN.
 *
 * The MWSTM_* functions wrap the ADX stream (ADXSTM) of main.dol for the
 * Sofdec player. The PS2 build carries the same 22 functions in the reverse
 * order and names their ADXSTM callees (CORROBORATED).
 *
 * Status (objdiff): 21 of 22 functions are exact. MWSTM_SeekSct has the same
 * instructions with the handle and sector-count registers swapped (r31/r30);
 * declaring the file length as a local fixes everything else. The source form
 * that gives the retail allocation is UNKNOWN.
 */

/* Sector count that leaves a file open-ended (MWSTM_SetFname). */
#define MWSTM_NSCT_MAX 0xFFFFF

/* MWSTM_SeekSct origins. */
#define MWSTM_SEEK_SET 0
#define MWSTM_SEEK_CUR 1
#define MWSTM_SEEK_END 2

/* ADXSTM status reported as a file-system error. */
#define MWSTM_STAT_ERR 4

extern void* ADXSTM_Create(void* sj, s32 maxsct);
extern void ADXSTM_Destroy(void* stm);
extern void ADXSTM_ReleaseFile(void* stm);
extern s32 ADXSTM_GetFileLen(void* stm);
extern s32 ADXSTM_GetReadFlg(void* stm);
extern s32 ADXSTM_GetBufSize(void* stm, s32* min, s32* max);
extern void ADXSTM_SetReqRdSize(void* stm, s32 nsct);

s32 MWSTM_Init(void)
{
	return 0;
}

s32 MWSTM_InitStatic(void)
{
	return 0;
}

s32 MWSTM_Finish(void)
{
	return 0;
}

s32 MWSTM_FinishStatic(void)
{
	return 0;
}

s32 MWSTM_SetRdSct(void* stm, s32 nsct)
{
	if (stm == NULL) {
		return 0;
	}
	ADXSTM_SetReqRdSize(stm, nsct);
	return 0;
}

s32 MWSTM_SetTrSct(void* stm, s32 nsct)
{
	if (stm == NULL) {
		return 0;
	}
	return 0;
}

s32 MWSTM_SeekSct(void* stm, s32 nsct, s32 type)
{
	s32 len;

	if (type == MWSTM_SEEK_SET) {
		ADXSTM_Seek(stm, nsct);
	} else if (type == MWSTM_SEEK_CUR) {
		ADXSTM_Seek(stm, nsct + ADXSTM_Tell(stm));
	} else if (type == MWSTM_SEEK_END) {
		len = ADXSTM_GetFileLen(stm);
		ADXSTM_Seek(stm, (len + 0x7FF) / 0x800 + nsct);
	}
	return 0;
}

s32 MWSTM_Start(void* stm)
{
	ADXSTM_Start(stm);
	return 0;
}

s32 MWSTM_IsFsStatErr(void* stm)
{
	return ADXSTM_GetStat(stm) == MWSTM_STAT_ERR;
}

void MWSTM_ExecServer(void) { }

void MWSTM_SetFlowLimit(void* stm, s32 limit, s32 nsct)
{
	if (stm != NULL) {
		ADXSTM_SetBufSize(stm, limit, nsct);
	}
}

s32 MWSTM_GetFlowLimit(void* stm, s32* min, s32* max)
{
	return ADXSTM_GetBufSize(stm, min, max);
}

void MWSTM_GetFsizeByte(void* stm, s32* fsize)
{
	*fsize = ADXSTM_GetFileLen(stm);
}

s32 MWSTM_GetReadFlg(void* stm)
{
	return ADXSTM_GetReadFlg(stm);
}

void* MWSTM_Create(void* sj)
{
	return ADXSTM_Create(sj, 0);
}

void MWSTM_Destroy(void* stm)
{
	ADXSTM_Destroy(stm);
}

void MWSTM_SetFname(void* stm, const char* fname)
{
	ADXSTM_ReleaseFileNw(stm);
	ADXSTM_BindFileNw(stm, fname, NULL, 0, MWSTM_NSCT_MAX);
	ADXSTM_SetEos(stm, MWSTM_NSCT_MAX);
}

void MWSTM_SetFileRange(void* stm, const char* fname, void* dir, s32 ofst, s32 nsct)
{
	ADXSTM_ReleaseFileNw(stm);
	ADXSTM_BindFileNw(stm, fname, dir, ofst, nsct);
	ADXSTM_SetEos(stm, nsct);
}

void MWSTM_ReqStart(void* stm)
{
	ADXSTM_Start(stm);
}

void MWSTM_ReqStop(void* stm)
{
	ADXSTM_StopNw(stm);
	ADXSTM_ReleaseFileNw(stm);
}

void MWSTM_Stop(void* stm)
{
	ADXSTM_Stop(stm);
	ADXSTM_ReleaseFile(stm);
}

s32 MWSTM_GetStat(void* stm)
{
	return ADXSTM_GetStat(stm);
}
