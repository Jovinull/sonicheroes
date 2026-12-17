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

/* Handle interface table at offset 0. Only the slot used by the reconstructed
 * units is named: mwPlyStartAfs calls it with the input SJ before it requests
 * the AFS stream (name HYPOTHESIS). */
typedef struct MwsfdIf {
	void* unk0[15];                                    /* 0x00 */
	void (*startsj)(struct MwsfdObj* mwply, void* sj); /* 0x3C */
} MwsfdIf;

typedef struct MwsfdObj {
	MwsfdIf* vtbl;        /* 0x000 */
	s32 used;             /* 0x004 */
	s32 stat;             /* 0x008 */
	s32 sync;             /* 0x00C (compared with 1 by the sync-mode setters) */
	s32 unk10;            /* 0x010 (HYPOTHESIS: bit rate; mwPlySetReloadTime turns it into bytes) */
	u8 pad14[0x8];        /* 0x014 */
	s32 maxskip;          /* 0x01C (frames mwPlyGetCurFrm may drop to catch up) */
	u8 pad20[0x20];       /* 0x020 */
	void* sfd;            /* 0x040 */
	void* stm;            /* 0x044 */
	void* adxt;           /* 0x048 */
	void* lsc;            /* 0x04C */
	u8 pad50[0x4];        /* 0x050 */
	s32 frmsync;          /* 0x054 */
	u8 pad58[0x4];        /* 0x058 */
	s32 reqsvrbdr;        /* 0x05C */
	s32 mwplysvrflg;      /* 0x060 */
	s32 sfdsvrflg;        /* 0x064 */
	s32 unk68;            /* 0x068 */
	u8 pad6C[0x4];        /* 0x06C */
	s8 unk70;             /* 0x070 */
	s8 unk71;             /* 0x071 */
	s8 pausesw;           /* 0x072 (last mwSfdPause switch) */
	u8 pad73[0x1];        /* 0x073 */
	s32 unk74;            /* 0x074 */
	void* curfrm;         /* 0x078 (SFD frame held by mwPlyGetCurFrm) */
	s32 unk7C;            /* 0x07C */
	s32 unk80;            /* 0x080 */
	s32 unk84;            /* 0x084 (frames dropped by mwPlyGetCurFrm) */
	s32 frmdtl[7];        /* 0x088 (detail words copied from the SFD frame) */
	s32 unkA4;            /* 0x0A4 */
	void* sfx;            /* 0x0A8 */
	u8 padAC[0x8];        /* 0x0AC */
	s32 coladjchk;        /* 0x0B4 (colour adjustment already checked) */
	s32 coladj;           /* 0x0B8 */
	u8 innerpicusr[0x18]; /* 0x0BC (inner user-data buffer; size UNKNOWN) */
	u8* picusrbufptr;     /* 0x0D4 */
	u8* picusrbuf;        /* 0x0D8 */
	s32 picusrbufsize;    /* 0x0DC */
	u8* picusrdat;        /* 0x0E0 */
	s32 picusrlen;        /* 0x0E4 */
	CriStream* ainfsj;    /* 0x0E8 (add-info SJ, MWSFTAG_CreateAinfSj) */
	u8* ainfbuf;          /* 0x0EC */
	s32 ainfbufsize;      /* 0x0F0 */
	u8* addinfbuf;        /* 0x0F4 (mwPlyAttachAddInfBuf) */
	s32 addinfbufsize;    /* 0x0F8 */
	s32 ainfcnt;          /* 0x0FC */
	s32 ainfflg;          /* 0x100 (set once the add-info tag was read) */
	u8* ainf;             /* 0x104 */
	s32 ainflen;          /* 0x108 */
	u8 pad10C[0x4];       /* 0x10C */
	char* fname;          /* 0x110 */
	s32 fnamelen;         /* 0x114 (capacity of fname) */
	s32 reqstart;         /* 0x118 */
	s32 unk11C;           /* 0x11C */
	s32 unk120;           /* 0x120 */
	s32 unk124;           /* 0x124 */
	CriStream* sj128;     /* 0x128 (reset before a stream starts; name UNKNOWN) */
	void* sji;            /* 0x12C */
	s32 unk130;           /* 0x130 */
	s32 sjbufsize;        /* 0x134 */
	u8 pad138[0x4];       /* 0x138 */
	s32 unk13C;           /* 0x13C */
	s32 unk140;           /* 0x140 */
	s32 unk144;           /* 0x144 */
	s32 unk148;           /* 0x148 */
	CriStream* sjmem;     /* 0x14C (memory SJ built by mwSfdStartMem) */
	void* memaddr;        /* 0x150 */
	s32 memlen;           /* 0x154 */
	u8 pad158[0x94];      /* 0x158 */
	MwsfdSst sst;         /* 0x1EC */
	u8 pad204[0x24];      /* 0x204 */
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
	u8 pad0[0x4];     /* 0x00 */
	f32 vhz;          /* 0x04 */
	s32 dispcycle;    /* 0x08 */
	s32 latency;      /* 0x0C */
	s32 decsvr;       /* 0x10 (dec-server mode from the init parameters) */
	u8 pad14[0x10];   /* 0x14 */
	s32 reqsvrbdr;    /* 0x24 */
	u8 pad28[0xC];    /* 0x28 */
	s32 seekflg;      /* 0x34 */
	s32 usepicusr;    /* 0x38 */
	s32 pausebdr;     /* 0x3C */
	MwsfdCbFn cbtop;  /* 0x40 */
	void* cbtopobj;   /* 0x44 */
	MwsfdCbFn cbend;  /* 0x48 */
	void* cbendobj;   /* 0x4C */
	u8 pad50[0x4];    /* 0x50 */
	s32 svrflg;       /* 0x54 */
	s32 vsyncflg;     /* 0x58 */
	u8 pad5C[0x8];    /* 0x5C */
	s32 errcode;      /* 0x64 */
	MwsfdObj objs[8]; /* 0x68 */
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
