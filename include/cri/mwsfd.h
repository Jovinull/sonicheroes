#ifndef CRI_MWSFD_H
#define CRI_MWSFD_H

#include "cri/sj.h"

/*
 * Sofdec player handle (movieD). Only the fields that the reconstructed units
 * touch are named; the names follow the CRI functions that read or write
 * them. The handles live in an array of eight 0x228-byte records inside the
 * library work area (see MwsfdLibWork), which fixes the record size.
 */
/*
 * Sound-stream (SST) sub-object embedded in the handle at 0x1EC. The core
 * handle comes from the registered SST interface table (see MwsstIf).
 */
typedef struct MwsfdSst {
	s32 used;      /* 0x00 */
	void* wkbuf;   /* 0x04 */
	s32 wksize;    /* 0x08 */
	CriStream* sj; /* 0x0C (ring-buffer SJ built inside the work buffer) */
	s32 ch;        /* 0x10 */
	void* core;    /* 0x14 */
} MwsfdSst;

struct MwsfdObj;

/* Handle interface table at offset 0 (mwsfcre_vtbl). The slots hold the
 * mwSfd* functions whose names they carry (VERIFIED by the table's
 * relocations); mwPlyStartAfs calls startsj with the input SJ before it
 * requests the AFS stream. The first three slots are NULL. */
typedef struct MwsfdIf {
	void* unk0[3];                                                     /* 0x00 */
	void (*vsync)(void);                                               /* 0x0C */
	s32 (*execsvr)(struct MwsfdObj* mwply);                            /* 0x10 */
	void (*destroy)(void* mwply);                                      /* 0x14 */
	void (*startfname)(struct MwsfdObj* mwply, const char* fname);     /* 0x18 */
	void (*stop)(struct MwsfdObj* mwply);                              /* 0x1C */
	s32 (*getstat)(struct MwsfdObj* mwply);                            /* 0x20 */
	void (*gettime)(struct MwsfdObj* mwply, s32* ncount, s32* tscale); /* 0x24 */
	void (*pause)(struct MwsfdObj* mwply, s32 sw);                     /* 0x28 */
	void (*setoutvol)(struct MwsfdObj* mwply, s32 vol);                /* 0x2C */
	s32 (*getoutvol)(struct MwsfdObj* mwply);                          /* 0x30 */
	void (*setoutpan)(struct MwsfdObj* mwply, s32 ch, s32 pan);        /* 0x34 */
	s32 (*getoutpan)(struct MwsfdObj* mwply, s32 ch);                  /* 0x38 */
	void (*startsj)(struct MwsfdObj* mwply, CriStream* sj);            /* 0x3C */
	void (*startmem)(struct MwsfdObj* mwply, void* addr, s32 len);     /* 0x40 */
} MwsfdIf;

/*
 * Creation parameters of mwPlyCreateSofdec, copied into the handle at 0x0C.
 * The uses are VERIFIED (mwsfcre.c); the names follow the CRI Sofdec SDK
 * (HYPOTHESIS) except for the two trailing words, whose meaning is UNKNOWN.
 */
typedef struct MwsfdCrePrm {
	s32 ftype;        /* 0x00 (file type: 1 SFD, 2 M1V, 3 ADX audio-only HYPOTHESIS) */
	s32 max_bps;      /* 0x04 (bits per second; sizes the stream buffer) */
	s32 max_width;    /* 0x08 */
	s32 max_height;   /* 0x0C */
	s32 nfrm_pool_wk; /* 0x10 (frame buffers in the pool) */
	s32 max_stm;      /* 0x14 (stream buffers; at least one) */
	u8* work;         /* 0x18 (caller work area; NULL uses the malloc hooks) */
	s32 wksize;       /* 0x1C */
	s32 compo_mode;   /* 0x20 */
	s32 buffmt;       /* 0x24 (0 to 3, see mwsfcre_ConvBufFmtFromMwsfd) */
	s32 unk28;        /* 0x28 */
	s32 unk2C;        /* 0x2C */
} MwsfdCrePrm;

/* Header summary returned by mwPlyGetHdrInf. */
typedef struct MwsfdHdrInf {
	s32 playable; /* 0x00 */
	s32 ftype;    /* 0x04 */
	s32 width;    /* 0x08 */
	s32 height;   /* 0x0C */
	s32 unk10;    /* 0x10 */
	s32 unk14;    /* 0x14 */
	s32 unk18;    /* 0x18 */
	s32 totfrm;   /* 0x1C (MWSFFRM_AnalyTotalFrmNum) */
} MwsfdHdrInf;

/* Picture user-data buffer: the inner one lives in the handle's own work,
 * the other one is attached by mwPlyAttachPicUsrBuf. */
typedef struct MwsfdPicUsrBuf {
	u8* buf;     /* 0x0 */
	s32 bufsize; /* 0x4 */
	s32 size;    /* 0x8 (bytes per frame) */
} MwsfdPicUsrBuf;

/* Number of blocks the handle's allocator tracks (MWSFD_Malloc). */
#define MWSFD_MAX_MALLOC 32

typedef struct MwsfdObj {
	MwsfdIf* vtbl;                /* 0x000 */
	s32 used;                     /* 0x004 */
	s32 stat;                     /* 0x008 */
	MwsfdCrePrm cprm;             /* 0x00C (copy of the creation parameters) */
	s32 unk3C;                    /* 0x03C (set to 1 on creation) */
	void* sfd;                    /* 0x040 */
	void* stm;                    /* 0x044 */
	void* adxt;                   /* 0x048 */
	void* lsc;                    /* 0x04C */
	s32 unk50;                    /* 0x050 (compo_mode again on creation) */
	s32 frmsync;                  /* 0x054 */
	s32 stmbufsize;               /* 0x058 */
	s32 reqsvrbdr;                /* 0x05C */
	s32 mwplysvrflg;              /* 0x060 */
	s32 sfdsvrflg;                /* 0x064 */
	s32 unk68;                    /* 0x068 */
	s32 unk6C;                    /* 0x06C (set to 1 on creation) */
	s8 unk70;                     /* 0x070 */
	s8 unk71;                     /* 0x071 */
	s8 pausesw;                   /* 0x072 (last mwSfdPause switch) */
	s8 unk73;                     /* 0x073 */
	s32 unk74;                    /* 0x074 */
	void* curfrm;                 /* 0x078 (SFD frame held by mwPlyGetCurFrm) */
	s32 unk7C;                    /* 0x07C */
	s32 unk80;                    /* 0x080 */
	s32 unk84;                    /* 0x084 (frames dropped by mwPlyGetCurFrm) */
	s32 frmdtl[7];                /* 0x088 (detail words copied from the SFD frame) */
	s32 unkA4;                    /* 0x0A4 */
	void* sfx;                    /* 0x0A8 */
	void* sfxwk;                  /* 0x0AC */
	s32 sfxwksize;                /* 0x0B0 */
	s32 coladjchk;                /* 0x0B4 (colour adjustment already checked) */
	s32 coladj;                   /* 0x0B8 */
	MwsfdPicUsrBuf innerpicusr;   /* 0x0BC */
	MwsfdPicUsrBuf usrpicusr;     /* 0x0C8 (mwPlyAttachPicUsrBuf) */
	MwsfdPicUsrBuf* picusrbufptr; /* 0x0D4 (one of the two above) */
	u8* picusrbuf;                /* 0x0D8 */
	s32 picusrbufsize;            /* 0x0DC */
	u8* picusrdat;                /* 0x0E0 */
	s32 picusrlen;                /* 0x0E4 */
	CriStream* ainfsj;            /* 0x0E8 (add-info SJ, MWSFTAG_CreateAinfSj) */
	u8* ainfbuf;                  /* 0x0EC */
	s32 ainfbufsize;              /* 0x0F0 */
	u8* addinfbuf;                /* 0x0F4 (mwPlyAttachAddInfBuf) */
	s32 addinfbufsize;            /* 0x0F8 */
	s32 ainfcnt;                  /* 0x0FC */
	s32 ainfflg;                  /* 0x100 (set once the add-info tag was read) */
	u8* ainf;                     /* 0x104 */
	s32 ainflen;                  /* 0x108 */
	u8 pad10C[0x4];               /* 0x10C */
	char* fname;                  /* 0x110 */
	s32 fnamelen;                 /* 0x114 (capacity of fname) */
	s32 reqstart;                 /* 0x118 */
	s32 unk11C;                   /* 0x11C */
	s32 unk120;                   /* 0x120 */
	s32 unk124;                   /* 0x124 */
	CriStream* sj128;             /* 0x128 (reset before a stream starts; name UNKNOWN) */
	CriStream* sji;               /* 0x12C (ring-buffer input SJ) */
	u8* sjbuf;                    /* 0x130 (ring buffer of sji) */
	s32 sjbufsize;                /* 0x134 */
	s32 sjxsize;                  /* 0x138 (extra bytes past the ring) */
	s32 unk13C;                   /* 0x13C */
	s32 unk140;                   /* 0x140 */
	s32 unk144;                   /* 0x144 */
	s32 unk148;                   /* 0x148 */
	CriStream* sjmem;             /* 0x14C (memory SJ built by mwSfdStartMem) */
	void* memaddr;                /* 0x150 */
	s32 memlen;                   /* 0x154 */
	u8* orgbuf;                   /* 0x158 (cprm.work: allocate from it instead of the hooks) */
	s32 orgsize;                  /* 0x15C */
	u8* orgptr;                   /* 0x160 (next free byte of orgbuf) */
	s32 orgused;                  /* 0x164 */
	s32 malloccnt;                /* 0x168 */
	void* malloctbl[MWSFD_MAX_MALLOC]; /* 0x16C */
	MwsfdSst sst;                      /* 0x1EC */
	u8 pad204[0x24];                   /* 0x204 */
} MwsfdObj;

typedef MwsfdObj* MwsfdHn;

/* Frame record handed to the application (mwPlyGetCurFrm). 0x08/0x0C are
 * the plane width and height and 0x30 the frame number, from their use when
 * a frame is converted for SFX. */
typedef struct MwsfdFrmInf {
	u8* bufadr;    /* 0x00 */
	s32 buffmt;    /* 0x04 */
	s32 unk8;      /* 0x08 */
	s32 unkC;      /* 0x0C */
	s32 unk10;     /* 0x10 */
	s32 unk14;     /* 0x14 */
	s32 ptype;     /* 0x18 */
	s32 fps;       /* 0x1C */
	s32 unk20;     /* 0x20 */
	s32 unk24;     /* 0x24 */
	s32 unk28;     /* 0x28 */
	s32 unk2C;     /* 0x2C (compared with the handle's add-info count) */
	s32 unk30;     /* 0x30 */
	s32 unk34;     /* 0x34 */
	s32 unk38;     /* 0x38 */
	s32 unk3C;     /* 0x3C */
	u8* usrdat;    /* 0x40 */
	s32 usrdatlen; /* 0x44 */
	s32 frmtype;   /* 0x48 */
} MwsfdFrmInf;

/* Y/C plane layout of a frame buffer (mwPlyCalcYccPlane). */
typedef struct MwsfdYccPlane {
	s32 unk0;  /* 0x00 */
	s32 unk4;  /* 0x04 */
	s32 unk8;  /* 0x08 */
	s32 unkC;  /* 0x0C */
	s32 unk10; /* 0x10 */
	s32 unk14; /* 0x14 */
} MwsfdYccPlane;

/* Library work area returned by MWSFLIB_GetLibWorkPtr (fields as used). */
typedef void (*MwsfdCbFn)(void* obj);

/* Library initialization parameters (mwPlyInitSfdFx). Field names follow
 * their use: vhz is the display rate (default 59.94 Hz) and disp_latency is
 * reduced by two frames on entry. */
typedef struct MwsfdInitPrm {
	f32 vhz;          /* 0x0 */
	s32 disp_cycle;   /* 0x4 */
	s32 disp_latency; /* 0x8 */
	s32 dec_svr;      /* 0xC */
} MwsfdInitPrm;

typedef struct MwsfdLibWork {
	u8 pad0[0x4];                           /* 0x00 */
	f32 vhz;                                /* 0x04 */
	s32 dispcycle;                          /* 0x08 */
	s32 latency;                            /* 0x0C */
	s32 decsvr;                             /* 0x10 (dec-server mode from the init parameters) */
	u8 pad14[0x10];                         /* 0x14 */
	s32 reqsvrbdr;                          /* 0x24 */
	void* (*mallocfn)(void* obj, s32 size); /* 0x28 (mwPlySetMallocFn) */
	void (*freefn)(void* obj, void* ptr);   /* 0x2C */
	void* mallocobj;                        /* 0x30 */
	s32 seekflg;                            /* 0x34 */
	s32 usepicusr;                          /* 0x38 */
	s32 pausebdr;                           /* 0x3C */
	MwsfdCbFn cbtop;                        /* 0x40 */
	void* cbtopobj;                         /* 0x44 */
	MwsfdCbFn cbend;                        /* 0x48 */
	void* cbendobj;                         /* 0x4C */
	u8 pad50[0x4];                          /* 0x50 */
	s32 svrflg;                             /* 0x54 */
	s32 vsyncflg;                           /* 0x58 */
	u8 pad5C[0x8];                          /* 0x5C */
	s32 errcode;                            /* 0x64 */
	MwsfdObj objs[8];                       /* 0x68 */
} MwsfdLibWork;

#ifdef __cplusplus
extern "C" {
#endif

MwsfdLibWork* MWSFLIB_GetLibWorkPtr(void);
s32 MWSFLIB_SetErrCode(s32 code);
void mwPlyCalcYccPlane(s32 bufadr, s32 width, s32 height, MwsfdYccPlane* ycc);
s32 MWSFRNA_GetOutPan(MwsfdHn mwply, s32 ch);
void MWSFRNA_SetOutPan(MwsfdHn mwply, s32 ch, s32 pan);
s32 MWSFRNA_GetOutVol(MwsfdHn mwply);
void MWSFRNA_SetOutVol(MwsfdHn mwply, s32 vol);
void MWSFSVM_Error(const char* fmt, ...);
s32 MWSFSVM_TestAndSet(s32* flag);
s32 MWSFSVM_LockSync(void);
void MWSFSVM_UnlockSync(s32 lock);
s32 MWSFSVM_LockThrd(void);
void MWSFSVM_UnlockThrd(s32 lock);
void MWSFSVM_GotoIdleBorder(void);

s32 MWSFD_IsEnableHndl(MwsfdHn mwply);

s32 MWSST_GetStat(MwsfdSst* sst);
void MWSST_Pause(MwsfdSst* sst, s32 sw);

#ifdef __cplusplus
}
#endif

#endif
