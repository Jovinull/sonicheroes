/*
 * CRI Sofdec memory input transfer (SFMEM) for movieD.
 *
 * SFMEM is the input module of a Sofdec handle that plays a stream already
 * in memory: the data is written straight into the output ring buffer of the
 * input module, so the module only forwards the write interface to it and
 * marks the buffer prepared. The SFMEM_* function names and the
 * SFD_tr_in_mem object name are CORROBORATED by the PS2 build symbols and
 * relocations. The layouts are partial views; field names are inferred from
 * use.
 */
#include "types.h"

/* Transfer module number of the input module (see sftrn.c). */
#define SFMEM_TRNO_IN 0

/* SFLIB_SetErr code: the operation is not supported. */
#define SFMEM_ERR_NOTSUP 0xFF000501

/* Transfer module state (partial, see sfply.c), 0x44 bytes. */
typedef struct SfmemTrn {
	u8 unk0[0x14];
	s32 obuf; /* 0x14 (output buffer) */
	u8 unk18[0x2C];
} SfmemTrn;

/* Sofdec handle (partial). */
typedef struct SfdObj {
	u8 unk0[0x1AA0];
	SfmemTrn trn[9]; /* 0x1AA0 */
} SfdObj;

/* Transfer module interface (see sfvom.c). */
typedef struct SfdTrIf {
	s32 (*init)(void);
	s32 (*finish)(void);
	s32 (*execserver)(SfdObj* sfd);
	s32 (*create)(SfdObj* sfd);
	s32 (*destroy)(SfdObj* sfd);
	s32 (*standby)(SfdObj* sfd);
	s32 (*start)(SfdObj* sfd);
	s32 (*stop)(SfdObj* sfd);
	s32 (*pause)(SfdObj* sfd, s32 sw);
	s32 (*getwrite)(SfdObj* sfd, s32 arg1, s32 arg2);
	s32 (*addwrite)(SfdObj* sfd, s32 arg1, s32 arg2);
	s32 (*getread)(SfdObj* sfd, void** frm);
	s32 (*addread)(SfdObj* sfd, void* frm);
	s32 (*seek)(SfdObj* sfd);
} SfdTrIf;

/*
 * SFBUF_RingAddWrite takes three arguments (see sfbuf.c); the retail call
 * also passes the third argument of SFMEM_AddWrite, as the PS2 build does,
 * which this declaration reproduces.
 */
s32 SFBUF_RingAddWrite(SfdObj* sfd, s32 bufno, s32 nbyte, s32 arg);
s32 SFBUF_RingGetWrite(SfdObj* sfd, s32 bufno, s32 rinf);
void SFBUF_SetPrepFlg(SfdObj* sfd, s32 bufno, s32 flg);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);

s32 SFMEM_Init(void);
s32 SFMEM_Finish(void);
s32 SFMEM_ExecServer(SfdObj* sfd);
s32 SFMEM_Create(SfdObj* sfd);
s32 SFMEM_Destroy(SfdObj* sfd);
s32 SFMEM_Standby(SfdObj* sfd);
s32 SFMEM_Start(SfdObj* sfd);
s32 SFMEM_Stop(SfdObj* sfd);
s32 SFMEM_Pause(SfdObj* sfd, s32 sw);
s32 SFMEM_GetWrite(SfdObj* sfd, s32 rinf, s32 arg2);
s32 SFMEM_AddWrite(SfdObj* sfd, s32 nbyte, s32 arg2);
s32 SFMEM_GetRead(SfdObj* sfd, void** frm);
s32 SFMEM_AddRead(SfdObj* sfd, void* frm);
s32 SFMEM_Seek(SfdObj* sfd);

/* Transfer module interface of the memory input. */
const SfdTrIf SFD_tr_in_mem = {
	SFMEM_Init,
	SFMEM_Finish,
	SFMEM_ExecServer,
	SFMEM_Create,
	SFMEM_Destroy,
	SFMEM_Standby,
	SFMEM_Start,
	SFMEM_Stop,
	SFMEM_Pause,
	SFMEM_GetWrite,
	SFMEM_AddWrite,
	SFMEM_GetRead,
	SFMEM_AddRead,
	SFMEM_Seek,
};

s32 SFMEM_Init(void)
{
	return 0;
}

s32 SFMEM_Finish(void)
{
	return 0;
}

s32 SFMEM_ExecServer(SfdObj* sfd)
{
	SFBUF_SetPrepFlg(sfd, sfd->trn[SFMEM_TRNO_IN].obuf, 1);
	return 0;
}

s32 SFMEM_Create(SfdObj* sfd)
{
	return 0;
}

s32 SFMEM_Destroy(SfdObj* sfd)
{
	return 0;
}

s32 SFMEM_Standby(SfdObj* sfd)
{
	return 0;
}

s32 SFMEM_Start(SfdObj* sfd)
{
	return 0;
}

s32 SFMEM_Stop(SfdObj* sfd)
{
	return 0;
}

s32 SFMEM_Pause(SfdObj* sfd, s32 sw)
{
	return 0;
}

s32 SFMEM_GetWrite(SfdObj* sfd, s32 rinf, s32 arg2)
{
	return SFBUF_RingGetWrite(sfd, sfd->trn[SFMEM_TRNO_IN].obuf, rinf);
}

s32 SFMEM_AddWrite(SfdObj* sfd, s32 nbyte, s32 arg2)
{
	return SFBUF_RingAddWrite(sfd, sfd->trn[SFMEM_TRNO_IN].obuf, nbyte, arg2);
}

s32 SFMEM_GetRead(SfdObj* sfd, void** frm)
{
	return SFLIB_SetErr(sfd, SFMEM_ERR_NOTSUP);
}

s32 SFMEM_AddRead(SfdObj* sfd, void* frm)
{
	return SFLIB_SetErr(sfd, SFMEM_ERR_NOTSUP);
}

s32 SFMEM_Seek(SfdObj* sfd)
{
	return 0;
}
