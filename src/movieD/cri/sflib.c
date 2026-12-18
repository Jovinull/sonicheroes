/*
 * CRI Sofdec library management (SFLIB) for movieD.
 *
 * SFLIB initialises and finishes the Sofdec library, keeps the library work
 * area (SFLIB_libwork), validates handles, and records errors and the error
 * callbacks of the library and of each handle. The SFD_*, SFLIB_* and sflib_*
 * function names and the sfd_hn_last, sflib_sizeof_sfdhn, SFLIB_libwork and
 * SFLIB_version_str object names are CORROBORATED by the PS2 build symbols
 * and relocations. The layouts are partial views; field names are inferred
 * from use.
 */
#include "types.h"

/* Number of conditions. */
#define SFLIB_COND_NUM 100

/* Number of handles the library tracks. */
#define SFLIB_HN_NUM 8

/* Size of a Sofdec handle. */
#define SFLIB_SIZEOF_SFDHN 0x29D8

/* SFLIB_SetErr codes (invalid handle). */
#define SFLIB_ERR_SETERRFN  0xFF000101
#define SFLIB_ERR_GETERRINF 0xFF000102

typedef void (*SflibErrFn)(void* obj, s32 code);

/* Error information, 0x14 bytes. */
typedef struct SfdErrInf {
	SflibErrFn func; /* 0x00 */
	void* obj;       /* 0x04 */
	s32 code;        /* 0x08 (first error) */
	s32 unkC;        /* 0x0C */
	s32 unk10;       /* 0x10 */
} SfdErrInf;

/* Initialisation parameters. */
typedef struct SfdInitPrm {
	void* trentry; /* 0x00 (transfer entry table) */
	s32 vhz;       /* 0x04 (vertical frequency) */
} SfdInitPrm;

/* Sofdec handle (partial). */
typedef struct SfdObj {
	u8 unk0[0x48];
	s32 stat; /* 0x048 */
	u8 unk4C[0x98C - 0x4C];
	SfdErrInf errinf; /* 0x98C */
} SfdObj;

/* Sofdec library work, 0x224 bytes. */
typedef struct SflibWork {
	s32 cond[SFLIB_COND_NUM]; /* 0x000 (defaults for new handles) */
	SfdInitPrm iprm;          /* 0x190 */
	s32 svrstat;              /* 0x198 */
	SfdErrInf errinf;         /* 0x19C */
	u8 tim[0xC];              /* 0x1B0 (SFTIM library state) */
	u8 buf[0x4];              /* 0x1BC (SFBUF library state) */
	u8 trn[0x3C];             /* 0x1C0 (SFTRN entry table) */
	s32 resetflg;             /* 0x1FC */
	s32 unk200;               /* 0x200 */
	SfdObj* hn[SFLIB_HN_NUM]; /* 0x204 */
} SflibWork;

extern const s32 SFPLY_cond_dfl[];

void MEM_Copy(void* dst, const void* src, s32 n);
void UTY_MemsetDword(void* dst, s32 val, u32 n);
void ADXM_Lock(void);
void ADXM_Unlock(void);
void fn_802214E8(void); /* SJRBF_Init */
void fn_80221498(void); /* SJRBF_Finish */
void SFTIM_Init(void* lib, s32 vhz);
void SFTIM_Finish(void* lib);
void SFBUF_Init(void* lib);
void SFBUF_Finish(void* lib);
s32 SFTRN_Init(void* entry, void* src);
s32 SFTRN_Finish(void* entry);
void SFPLY_Init(void);
void SFHDS_Init(void);
void SFHDS_Finish(void);
s32 SFD_Destroy(SfdObj* sfd);

const char* SFD_GetVersionStr(void);
s32 SFD_IsVersionCompatible(const char* verstr, s32 sizeof_sfdhn);
s32 SFD_Init(SfdInitPrm* iprm);
s32 sflib_InitLibWork(SfdInitPrm* iprm);
void sflib_InitResetPara(SflibWork* lib);
s32 SFD_Finish(void);
void sflib_InitErr(SfdErrInf* errinf);
void SFLIB_InitErrInf(SfdErrInf* errinf);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);
void sflib_SetErrSub(SfdErrInf* errinf, s32 code);
s32 SFD_SetErrFn(SfdObj* sfd, SflibErrFn func, void* obj);
void sflib_SetErrFnSub(SfdErrInf* errinf, SflibErrFn func, void* obj);
s32 SFD_GetErrInf(SfdObj* sfd, SfdErrInf* errinf);
s32 SFLIB_CheckHn(SfdObj* sfd);
void sflib_InitBaseLib(void);
void sflib_FinishBaseLib(void);
void sflib_InitSub(void);
void sflib_FinishSub(void);
void sflib_InitCs(void);
void sflib_FinishCs(void);
void SFLIB_LockCs(void* cs);
void SFLIB_UnlockCs(void* cs);

/* The library version and the build stamp. */
const char SFLIB_version_str[]
    = "\nCRI SFD/GC Ver.1.852 Build:May  9 2003 15:19:20\n\0Append: MW2407 GC05Sep2002Patch3\n";

SflibWork SFLIB_libwork;
const char* sflib_vers; /* name UNKNOWN */
SfdObj* sfd_hn_last;
s32 sflib_sizeof_sfdhn;

const char* SFD_GetVersionStr(void)
{
	return SFLIB_version_str;
}

s32 SFD_IsVersionCompatible(const char* verstr, s32 sizeof_sfdhn)
{
	return sizeof_sfdhn == SFLIB_SIZEOF_SFDHN;
}

s32 SFD_Init(SfdInitPrm* iprm)
{
	s32 ret;

	sflib_sizeof_sfdhn = SFLIB_SIZEOF_SFDHN;
	sflib_vers         = SFLIB_version_str;
	sflib_InitBaseLib();
	ret = sflib_InitLibWork(iprm);
	if (ret != 0) {
		return ret;
	}
	sflib_InitSub();
	return 0;
}

s32 sflib_InitLibWork(SfdInitPrm* iprm)
{
	s32 ret;
	s32 ret2;

	UTY_MemsetDword(&SFLIB_libwork, 0, sizeof(SflibWork) / 4);
	MEM_Copy(SFLIB_libwork.cond, SFPLY_cond_dfl, sizeof(SFLIB_libwork.cond));
	SFLIB_libwork.iprm    = *iprm;
	SFLIB_libwork.svrstat = 0;
	sflib_InitErr(&SFLIB_libwork.errinf);
	SFTIM_Init(SFLIB_libwork.tim, iprm->vhz);
	SFBUF_Init(SFLIB_libwork.buf);
	sflib_InitResetPara(&SFLIB_libwork);
	SFLIB_libwork.hn[0] = NULL;
	SFLIB_libwork.hn[1] = NULL;
	SFLIB_libwork.hn[2] = NULL;
	SFLIB_libwork.hn[3] = NULL;
	SFLIB_libwork.hn[4] = NULL;
	SFLIB_libwork.hn[5] = NULL;
	SFLIB_libwork.hn[6] = NULL;
	SFLIB_libwork.hn[7] = NULL;
	ret                 = SFTRN_Init(SFLIB_libwork.trn, iprm->trentry);
	ret2                = 0;
	if (ret != 0) {
		ret2 = ret;
	}
	return ret2;
}

void sflib_InitResetPara(SflibWork* lib)
{
	lib->resetflg = 0;
	lib->unk200   = 0;
}

s32 SFD_Finish(void)
{
	s32 ret2;
	SfdObj** hn;
	s32 ret;
	s32 i;
	s32 ret3;

	hn  = SFLIB_libwork.hn;
	ret = 0;
	for (i = 0; i < SFLIB_HN_NUM; i++) {
		if (hn[i] != NULL) {
			ret = SFD_Destroy(hn[i]);
		}
	}
	SFTIM_Finish(SFLIB_libwork.tim);
	SFBUF_Finish(SFLIB_libwork.buf);
	ret2 = SFTRN_Finish(SFLIB_libwork.trn);
	sflib_FinishSub();
	sflib_FinishBaseLib();
	if (ret2 != 0) {
		return ret2;
	}
	ret3 = 0;
	if (ret != 0) {
		ret3 = ret;
	}
	return ret3;
}

void sflib_InitErr(SfdErrInf* errinf)
{
	errinf->func  = NULL;
	errinf->obj   = NULL;
	errinf->code  = 0;
	errinf->unkC  = 0;
	errinf->unk10 = 0;
}

void SFLIB_InitErrInf(SfdErrInf* errinf)
{
	errinf->func  = NULL;
	errinf->obj   = NULL;
	errinf->code  = 0;
	errinf->unkC  = 0;
	errinf->unk10 = 0;
}

s32 SFLIB_SetErr(SfdObj* sfd, s32 code)
{
	if (code == 0) {
		return 0;
	}
	if (sfd == NULL) {
		sflib_SetErrSub(&SFLIB_libwork.errinf, code);
	} else {
		sflib_SetErrSub(&sfd->errinf, code);
		if (sfd->stat > 0) {
			sfd->stat = -sfd->stat;
		}
	}
	return code;
}

void sflib_SetErrSub(SfdErrInf* errinf, s32 code)
{
	if (errinf->code == 0) {
		errinf->code = code;
	}
	if (code != 0 && errinf->func != NULL) {
		errinf->func(errinf->obj, code);
	}
}

s32 SFD_SetErrFn(SfdObj* sfd, SflibErrFn func, void* obj)
{
	if (sfd == NULL) {
		sflib_SetErrFnSub(&SFLIB_libwork.errinf, func, obj);
	} else {
		if (SFLIB_CheckHn(sfd) != 0) {
			return SFLIB_SetErr(NULL, SFLIB_ERR_SETERRFN);
		}
		sflib_SetErrFnSub(&sfd->errinf, func, obj);
	}
	return 0;
}

void sflib_SetErrFnSub(SfdErrInf* errinf, SflibErrFn func, void* obj)
{
	errinf->func = func;
	errinf->obj  = obj;
}

s32 SFD_GetErrInf(SfdObj* sfd, SfdErrInf* errinf)
{
	if (sfd == NULL) {
		*errinf = SFLIB_libwork.errinf;
	} else {
		if (SFLIB_CheckHn(sfd) != 0) {
			return SFLIB_SetErr(NULL, SFLIB_ERR_GETERRINF);
		}
		*errinf = sfd->errinf;
	}
	return 0;
}

s32 SFLIB_CheckHn(SfdObj* sfd)
{
	sfd_hn_last = sfd;
	if (sfd == NULL) {
		return -1;
	}
	if (sfd->stat == 0) {
		return -1;
	}
	return 0;
}

void sflib_InitBaseLib(void)
{
	fn_802214E8();
}

void sflib_FinishBaseLib(void)
{
	fn_80221498();
}

void sflib_InitSub(void)
{
	SFPLY_Init();
	SFHDS_Init();
}

void sflib_FinishSub(void)
{
	SFHDS_Finish();
}

void sflib_InitCs(void) { }

void sflib_FinishCs(void) { }

void SFLIB_LockCs(void* cs)
{
	ADXM_Lock();
}

void SFLIB_UnlockCs(void* cs)
{
	ADXM_Unlock();
}
