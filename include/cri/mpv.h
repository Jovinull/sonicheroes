#ifndef CRI_MPV_H
#define CRI_MPV_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* MPV_CheckDelim results (start code kinds). */
#define MPV_DLM_SLICE  0x01 /* 0x00000102--0x000001AF */
#define MPV_DLM_SLICE1 0x02 /* first slice, 0x00000101 (with MPV_DLM_SLICE) */
#define MPV_DLM_PIC    0x04 /* 0x00000100 */
#define MPV_DLM_GOP    0x08 /* 0x000001B8 */
#define MPV_DLM_EXT    0x10 /* 0x000001B5 */
#define MPV_DLM_UD     0x20 /* 0x000001B2 */
#define MPV_DLM_SEQ    0x40 /* 0x000001B3 */
#define MPV_DLM_SEQEND 0x80 /* 0x000001B7 */

typedef void (*MpvErrFn)(void* obj, s32 code);

/* Error information of the library and of each handle. */
typedef struct MpvErrInf {
	MpvErrFn fn; /* 0x00 */
	void* obj;   /* 0x04 */
	s32 code;    /* 0x08 */
	s32 unkC;    /* 0x0C */
	s32 unk10;   /* 0x10 */
} MpvErrInf;

/*
 * MPV decoder handle. Only the members the reconstructed units use are
 * described; offsets are VERIFIED from the retail accesses.
 */
typedef struct MpvObj {
	u8 unk0[0x220];
	MpvErrInf err; /* 0x220 */
} MpvObj;

typedef MpvObj* MPV;

s32 MPV_CheckDelim(u8* ptr);
u8* MPV_BsearchDelim(u8* end, s32 len, s32 mask);
u8* MPV_SearchDelim(u8* ptr, s32 len, s32 mask);
u8* MPV_CopyStm(u8* dst, u8* src, s32 len, s32 mask);

void MPVERR_Init(void);
void MPVERR_InitErrInf(MpvErrInf* err);
s32 MPV_SetErrFunc(MPV mpv, MpvErrFn fn, void* obj);
s32 MPV_GetErrInf(MPV mpv, MpvErrInf* err);
s32 MPVERR_SetCode(MPV mpv, s32 code);

s32 MPVLIB_CheckHn(MPV mpv);

#ifdef __cplusplus
}
#endif

#endif
