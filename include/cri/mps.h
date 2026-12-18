#ifndef CRI_MPS_H
#define CRI_MPS_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * CRI MPEG system stream parser (MPS). The MPS_* names are CORROBORATED by
 * the PS2 build symbols; the layouts are inferred from the GameCube code.
 */

/* Delimiter kinds returned by MPS_CheckDelim and MPS_DecHd. */
#define MPS_DLM_PACK 0x10000 /* pack header */
#define MPS_DLM_SYS  0x20000 /* system header */
#define MPS_DLM_PKET 0x40000 /* packet header */
#define MPS_DLM_END  0x80000 /* program end code */

/* Error handler: called with the registered object and the error code. */
typedef void (*MpsErrFn)(void* obj, s32 code);

/* Error information of the library or of a handle (0xC bytes). */
typedef struct MpsErrInf {
	MpsErrFn fn; /* 0x0 */
	void* obj;   /* 0x4 */
	s32 code;    /* 0x8 (last error) */
} MpsErrInf;

/* Pack header (0xC bytes). */
typedef struct MpsPackHd {
	s32 mpeg1;   /* 0x0 (MPEG-1 pack) */
	s32 scr;     /* 0x4 (system clock reference / 4) */
	s32 muxrate; /* 0x8 */
} MpsPackHd;

/* System header (0x20 bytes). */
typedef struct MpsSysHd {
	s32 hdlen;     /* 0x00 (header length) */
	s32 ratebound; /* 0x04 */
	s32 nastm;     /* 0x08 (audio bound) */
	s32 nvstm;     /* 0x0C (video bound) */
	s32 fixed;     /* 0x10 (fixed bit rate) */
	s32 csps;      /* 0x14 (constrained parameters) */
	s32 alock;     /* 0x18 (system audio lock) */
	s32 vlock;     /* 0x1C (system video lock) */
} MpsSysHd;

/* Packet header (0x20 bytes). */
typedef struct MpsPketHd {
	s32 stmid;   /* 0x00 */
	s32 type;    /* 0x04 */
	s32 ch;      /* 0x08 */
	s32 pketlen; /* 0x0C (packet length field) */
	s32 bufsiz;  /* 0x10 (STD buffer size) */
	s32 pts;     /* 0x14 (PTS / 4, or -1) */
	s32 dts;     /* 0x18 (DTS / 4, or -1) */
	s32 len;     /* 0x1C (payload) */
} MpsPketHd;

/* Number of system headers kept by a handle. */
#define MPS_SYS_MAX 3

/* Parser handle (0xC0 bytes). */
typedef struct MpsObj {
	s32 stat;                  /* 0x00 (MPS_STAT_*) */
	MpsErrInf err;             /* 0x04 */
	s32 lenfld;                /* 0x10 (packet length field, MPS_SetPketLenField) */
	MpsPackHd pack;            /* 0x14 (last pack header) */
	MpsSysHd lastsys;          /* 0x20 (last system header) */
	MpsSysHd sys[MPS_SYS_MAX]; /* 0x40 */
	MpsPketHd pket;            /* 0xA0 (last packet header) */
} MpsObj;

typedef MpsObj* MPS;

/* Handle states. */
#define MPS_STAT_FREE 1
#define MPS_STAT_USED 2

const char* MPS_GetVersionStr(void);
s32 MPS_Init(s32 nhn, void* work);
void MPS_Finish(void);
s32 MPS_SetErrFn(MPS mps, MpsErrFn fn, void* obj);
s32 MPS_GetErrInf(MPS mps, MpsErrInf* inf);
MPS MPS_Create(void);
s32 MPS_Destroy(MPS mps);
s32 MPS_DecHd(MPS mps, u8* data, s32 len, s32* hdsiz, s32* kind);
s32 MPS_SetPketLenField(MPS mps, s32 sw);
s32 MPS_CheckDelim(u8* data);
s32 MPS_GetPackHd(MPS mps, MpsPackHd* pack);
s32 MPS_GetSysHd(MPS mps, MpsSysHd* sys, s32 no);
s32 MPS_GetLastSysHd(MPS mps, MpsSysHd* sys);
s32 MPS_GetPketHd(MPS mps, MpsPketHd* pket);

/* Library internals shared by the MPS units. */
s32 MPSLIB_CheckHn(MPS mps);
s32 MPSLIB_SetErr(MPS mps, s32 code);
void MPSLIB_InitErrInf(MpsErrInf* err);
void MPSDEC_Init(void);
void MPSDEC_Finish(void);
s32 MPSDEL_CheckDelim(u8* data);
void MPSGET_Init(void);
void MPSGET_Finish(void);

#ifdef __cplusplus
}
#endif

#endif
