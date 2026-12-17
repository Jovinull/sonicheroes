#include "cri/mwsfd.h"

/*
 * CRI Sofdec sound-stream (SST) unit: .text 0x5C0B0--0x5CC3C (27 functions),
 * its .rodata pool 0x3338--0x33B8 and the 8-byte manager mwsstmng in .data
 * at 0x24528. The file name is a placeholder; the original one is UNKNOWN.
 *
 * Names: the MWSST_Create strings name that function. The others take their
 * names from the PS2 build's symbol table (mwsstmng included), whose functions
 * of this unit come in the reverse order of the GameCube ones (CORROBORATED by
 * sizes and by the PS2 call relocations). The GameCube build has no
 * mwPlySetDolbyDigitalCh between MWSFD_SetSstCh and MWSST_CalcAixWorkSize. The
 * assignment of the two work-size calculators and the three mwPlyGet*WorkSize
 * wrappers follows that order and the instruction counts of the constants
 * (HYPOTHESIS for the individual names).
 *
 * The decoder itself is reached only through the interface table registered
 * with MWSST_SetIfTbl; the slot names follow the MWSST_* wrapper that calls
 * each slot.
 *
 * Order: the functions are written in the PS2 order; -inline deferred emits
 * them reversed and lets the wrappers inline MWSST_IsEnable and the work-size
 * calculators defined further down.
 */

typedef struct MwsstIf {
	void (*init)(void);                                            /* 0x00 */
	void (*finish)(void);                                          /* 0x04 */
	s32 (*calcworksize)(s32* coresize, s32* sjsize, s32* sjxsize); /* 0x08 */
	void* (*createcore)(void* work, s32 coresize);                 /* 0x0C */
	void (*destroycore)(void* core);                               /* 0x10 */
	void (*startsj)(void* core, CriStream* sj);                    /* 0x14 */
	void (*stop)(void* core);                                      /* 0x18 */
	s32 (*getstat)(void* core);                                    /* 0x1C */
	void (*gettime)(void* core, s32* ncount, s32* tscale);         /* 0x20 */
	void (*pause)(void* core, s32 sw);                             /* 0x24 */
	void (*setoutvol)(void* core, s32 vol);                        /* 0x28 */
	s32 (*getoutvol)(void* core);                                  /* 0x2C */
} MwsstIf;

typedef struct MwsstMng {
	MwsstIf* iftbl; /* 0x0 */
	s32 initcnt;    /* 0x4 */
} MwsstMng;

/* Ring-buffer SJ constructor (main.dol). */
extern CriStream* fn_80221300(void* buffer, s32 length, s32 margin);

extern void SFD_SetElementOutSj(void* sfd, s32 id, CriStream* sj, s32 arg3, s32 arg4);

MwsstMng mwsstmng = { NULL, 0 };

/* Defined below in source order; declared here for the earlier callers. */
s32 MWSST_CalcAixWorkSize(s32* coresize, s32* sjsize, s32* sjxsize);
s32 MWSST_CalcAdxWorkSize(s32* coresize, s32* sjsize, s32* sjxsize);
s32 MWSST_IsEnable(MwsfdSst* sst);
void MWSST_Init(void);
void MWSST_Finish(void);
s32 MWSST_CalcWorkSize(s32* coresize, s32* sjsize, s32* sjxsize);
void* MWSST_CreateCoreHn(void* work, s32 coresize);
void MWSST_DestroyCoreHn(void* core);
void MWSST_Stop(MwsfdSst* sst);
MwsstIf* MWSST_GetIfTbl(void);

s32 mwPlyGetDolbyDigitalWorkSize(void)
{
	s32 coresize;
	s32 sjsize;
	s32 sjxsize;

	return MWSST_CalcAdxWorkSize(&coresize, &sjsize, &sjxsize);
}

s32 mwPlyGetAdxWorkSize(void)
{
	s32 coresize;
	s32 sjsize;
	s32 sjxsize;

	return MWSST_CalcAdxWorkSize(&coresize, &sjsize, &sjxsize);
}

s32 mwPlyGetAixWorkSize(void)
{
	s32 coresize;
	s32 sjsize;
	s32 sjxsize;

	return MWSST_CalcAixWorkSize(&coresize, &sjsize, &sjxsize);
}

s32 MWSST_CalcAdxWorkSize(s32* coresize, s32* sjsize, s32* sjxsize)
{
	*coresize = 0x289E4;
	*sjsize   = 0x6D60;
	*sjxsize  = 0x800;
	return *coresize + *sjsize + *sjxsize;
}

s32 MWSST_CalcAixWorkSize(s32* coresize, s32* sjsize, s32* sjxsize)
{
	*coresize = 0x7552C;
	*sjsize   = 0x13C68;
	*sjxsize  = 0x2000;
	return *coresize + *sjsize + *sjxsize;
}

void MWSFD_SetSstCh(MwsfdHn mwply, s32 ch)
{
	CriStream* sj;
	void* sfd;

	sfd = mwply->sfd;
	sj  = mwply->sst.sj;
	SFD_SetElementOutSj(sfd, mwply->sst.ch + 0xC0, NULL, 0, 0);
	SFD_SetElementOutSj(sfd, ch + 0xC0, sj, 0, 0);
	mwply->sst.ch = ch;
}

CriStream* mwPlyGetSstInputSj(MwsfdHn mwply)
{
	return mwply->sst.sj;
}

void* mwPlyGetSstCoreHn(MwsfdHn mwply)
{
	return mwply->sst.core;
}

void MWSST_Init(void)
{
	MwsstMng* mng = &mwsstmng;

	if (mng->iftbl != NULL && mng->initcnt == 0) {
		if (mng->iftbl->init != NULL) {
			mng->iftbl->init();
		}
		mng->initcnt++;
	}
}

void MWSST_Finish(void)
{
	MwsstMng* mng  = &mwsstmng;
	MwsstIf* iftbl = mng->iftbl;

	if (iftbl != NULL && mng->initcnt != 0) {
		mng->initcnt--;
		if (mng->initcnt == 0) {
			if (iftbl->finish != NULL) {
				iftbl->finish();
			}
		}
	}
}

s32 MWSST_CalcWorkSize(s32* coresize, s32* sjsize, s32* sjxsize)
{
	MwsstIf* iftbl;
	s32 size;

	size  = 0;
	iftbl = MWSST_GetIfTbl();
	if (iftbl != NULL && iftbl->calcworksize != NULL) {
		size = iftbl->calcworksize(coresize, sjsize, sjxsize);
	}
	return size;
}

void* MWSST_CreateCoreHn(void* work, s32 coresize)
{
	MwsstIf* iftbl;
	void* core;

	core  = NULL;
	iftbl = MWSST_GetIfTbl();
	if (iftbl != NULL && iftbl->createcore != NULL) {
		core = iftbl->createcore(work, coresize);
	}
	return core;
}

void MWSST_DestroyCoreHn(void* core)
{
	MwsstIf* iftbl;

	iftbl = MWSST_GetIfTbl();
	if (core != NULL && iftbl != NULL && iftbl->destroycore != NULL) {
		iftbl->destroycore(core);
	}
}

void MWSST_StartSj(MwsfdSst* sst)
{
	MwsstIf* iftbl;
	void* core;
	CriStream* sj;

	iftbl = MWSST_GetIfTbl();
	if (MWSST_IsEnable(sst) == 1) {
		core = sst->core;
		sj   = sst->sj;
		if (iftbl != NULL && iftbl->startsj != NULL) {
			iftbl->startsj(core, sj);
		}
	}
}

void MWSST_Stop(MwsfdSst* sst)
{
	MwsstIf* iftbl;
	void* core;

	iftbl = MWSST_GetIfTbl();
	if (MWSST_IsEnable(sst) == 1) {
		core = sst->core;
		if (iftbl != NULL && iftbl->stop != NULL) {
			iftbl->stop(core);
		}
	}
}

s32 MWSST_GetStat(MwsfdSst* sst)
{
	MwsstIf* iftbl;
	void* core;
	s32 stat;

	stat  = 0;
	iftbl = MWSST_GetIfTbl();
	if (MWSST_IsEnable(sst) != 1) {
		return 0;
	}
	core = sst->core;
	if (iftbl != NULL && iftbl->getstat != NULL) {
		stat = iftbl->getstat(core);
	}
	return stat;
}

void MWSST_GetTime(MwsfdSst* sst, s32* ncount, s32* tscale)
{
	MwsstIf* iftbl;
	void* core;

	iftbl = MWSST_GetIfTbl();
	if (MWSST_IsEnable(sst) == 1) {
		core = sst->core;
		if (iftbl != NULL && iftbl->gettime != NULL) {
			iftbl->gettime(core, ncount, tscale);
		}
	}
}

void MWSST_Pause(MwsfdSst* sst, s32 sw)
{
	MwsstIf* iftbl;
	void* core;

	iftbl = MWSST_GetIfTbl();
	if (MWSST_IsEnable(sst) == 1) {
		core = sst->core;
		if (iftbl != NULL && iftbl->pause != NULL) {
			iftbl->pause(core, sw);
		}
	}
}

void MWSST_SetOutVol(MwsfdSst* sst, s32 vol)
{
	MwsstIf* iftbl;
	void* core;

	iftbl = MWSST_GetIfTbl();
	if (MWSST_IsEnable(sst) == 1) {
		core = sst->core;
		if (iftbl != NULL && iftbl->setoutvol != NULL) {
			iftbl->setoutvol(core, vol);
		}
	}
}

s32 MWSST_GetOutVol(MwsfdSst* sst)
{
	MwsstIf* iftbl;
	void* core;
	s32 vol;

	vol   = 0;
	iftbl = MWSST_GetIfTbl();
	if (MWSST_IsEnable(sst) != 1) {
		return 0;
	}
	core = sst->core;
	if (iftbl != NULL && iftbl->getoutvol != NULL) {
		vol = iftbl->getoutvol(core);
	}
	return vol;
}

void* MWSST_Create(MwsfdHn mwply, void* wkbuf, s32 wksize, s32 ch)
{
	void* sfd;
	CriStream* sj;
	void* core;
	s32 coresize;
	s32 sjsize;
	s32 sjxsize;

	if (MWSST_GetIfTbl() == NULL) {
		return NULL;
	}
	MWSST_Init();
	sfd               = mwply->sfd;
	mwply->sst.wkbuf  = wkbuf;
	mwply->sst.wksize = wksize;
	mwply->sst.ch     = ch;
	if (MWSST_CalcWorkSize(&coresize, &sjsize, &sjxsize) > wksize) {
		MWSFSVM_Error("E303111: MWSST_Create: worksize is short.");
		return NULL;
	}
	sj = fn_80221300((u8*)wkbuf + coresize, sjsize, sjxsize);
	if (sj == NULL) {
		MWSFSVM_Error("E303112: MWSST_Create: can't create SJ.");
		return NULL;
	}
	mwply->sst.sj = sj;
	core          = MWSST_CreateCoreHn(wkbuf, coresize);
	if (core == NULL) {
		MWSFSVM_Error("E303112: MWSST_Create: can't create corehn.");
		return NULL;
	}
	mwply->sst.core = core;
	mwply->sst.used = 1;
	SFD_SetElementOutSj(sfd, ch + 0xC0, sj, 0, 0);
	return core;
}

void MWSST_Reset(MwsfdHn mwply)
{
	void* sfd;
	MwsfdSst* sst;
	void* core;
	CriStream* sj;
	s32 ch;

	sfd  = mwply->sfd;
	sst  = &mwply->sst;
	core = sst->core;
	sj   = sst->sj;
	ch   = sst->ch;
	if (MWSST_IsEnable(sst) == 1) {
		if (core != NULL) {
			MWSST_Stop((MwsfdSst*)core);
		}
		sj->vtbl->reset(sj);
		SFD_SetElementOutSj(sfd, ch + 0xC0, sj, 0, 0);
	}
}

void MWSST_Destroy(MwsfdSst* sst)
{
	void* core;
	CriStream* sj;

	if (MWSST_IsEnable(sst) == 1) {
		core = sst->core;
		sj   = sst->sj;
		if (core != NULL) {
			/* Retail passes the core handle where MWSST_Stop expects the
			 * SST object. */
			MWSST_Stop((MwsfdSst*)core);
			sst->used = 0;
			MWSST_DestroyCoreHn(core);
			sj->vtbl->stop(sj);
			sst->core = NULL;
			MWSST_Finish();
		}
	}
}

MwsstMng* MWSST_GetMngPtr(void)
{
	return &mwsstmng;
}

MwsstIf* MWSST_GetIfTbl(void)
{
	return MWSST_GetMngPtr()->iftbl;
}

void MWSST_SetIfTbl(MwsstIf* iftbl)
{
	mwsstmng.iftbl = iftbl;
}

s32 MWSST_IsEnable(MwsfdSst* sst)
{
	if (MWSST_GetIfTbl() == NULL) {
		return 0;
	}
	if (sst->used != 1) {
		return 0;
	}
	if (sst->core == NULL) {
		return 0;
	}
	return 1;
}
