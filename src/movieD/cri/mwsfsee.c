#include "cri/mwsfd.h"

/*
 * CRI Sofdec seamless-entry hooks: .text 0x528C8--0x528D4. The file name is
 * a placeholder; the original one is UNKNOWN.
 *
 * The three MWSFSEE_* functions are empty in this build. Their names come from
 * the PS2 build, which has them in the reverse order (CORROBORATED); the
 * arguments follow the calls in mwsfd_ply.c and mwsfsvr.c.
 */

void MWSFSEE_StartFnameSub1(MwsfdHn mwply, s32 arg1, s32 arg2) { }

void MWSFSEE_StartFnameSub2(MwsfdHn mwply, s32 arg1, s32 arg2) { }

void MWSFSEE_ChkSupply(MwsfdHn mwply) { }
