#include "MSL_C/stdio.h"
#include "MSL_C/string.h"
#include "cri/mwsfd.h"
#include "cri/svm.h"

/*
 * CRI Sofdec server-manager unit: .text 0x520A4--0x52530, .bss
 * 0x1B968--0x1BA78. The file name is a placeholder; the original one is
 * UNKNOWN.
 *
 * Thin wrappers around the ADX server manager (SVM) in main.dol. The PS2
 * build carries the same 24 functions in the reverse order and names their
 * SVM callees (CORROBORATED); the main.dol SVM functions keep their address
 * names here (see cri/svm.h):
 *   fn_802218A8 SVM_TestAndSet    fn_802219BC SVM_Finish
 *   fn_80221A64 SVM_Init          fn_80221E4C SVM_GotoSvrBorder
 *   fn_80221F94 SVM_SetCbSvrId    fn_80222148 SVM_DelCbSvr
 *   fn_80222290 SVM_SetCbSvr      fn_8022240C SVM_CallErr1
 *   fn_8022277C/fn_8022253C SVM_LockThrd/SVM_UnlockThrd
 *   fn_802227E4/fn_802225CC SVM_LockRsc/SVM_UnlockRsc
 *   fn_8022284C/fn_8022265C SVM_LockSync/SVM_UnlockSync
 *   fn_802228B4/fn_802226EC SVM_LockVar/SVM_UnlockVar
 *
 * The file-local variables are addressed from one base (MWSFSVM_Init clears
 * the four server ids through the message buffer's address), so they are
 * static; their names are UNKNOWN.
 */

/* SVM server types used by Sofdec (values from the calls below). */
#define MWSFSVM_SVR_VINT  0
#define MWSFSVM_SVR_VFUNC 2
#define MWSFSVM_SVR_MAIN  5
#define MWSFSVM_SVR_IDLE  6

extern void ADXM_SetCbErr(SvmErrorFunc func, void* obj);

/* MWCC lays file statics out in reverse definition order. */
static s32 mwsfsvm_vintid;
static s32 mwsfsvm_vfuncid;
static s32 mwsfsvm_idleid;
static s32 mwsfsvm_mainid;
static char mwsfsvm_errmsg[0x100];

void MWSFSVM_Init(void)
{
	fn_80221A64();
	mwsfsvm_vintid  = 0;
	mwsfsvm_vfuncid = 0;
	mwsfsvm_idleid  = 0;
	mwsfsvm_mainid  = 0;
}

void MWSFSVM_Finish(void)
{
	fn_802219BC();
}

void MWSFSVM_EntryVint(SvmServerFunc func, void* obj)
{
	mwsfsvm_vintid = fn_80222290(MWSFSVM_SVR_VINT, func, obj);
}

void MWSFSVM_DeleteVint(void)
{
	fn_80222148(MWSFSVM_SVR_VINT, mwsfsvm_vintid);
}

void MWSFSVM_EntryVfunc(SvmServerFunc func, void* obj)
{
	mwsfsvm_vfuncid = fn_80222290(MWSFSVM_SVR_VFUNC, func, obj);
}

void MWSFSVM_EntryIdVfunc(s32 id, SvmServerFunc func, void* obj)
{
	fn_80221F94(MWSFSVM_SVR_VFUNC, id, func, obj);
	mwsfsvm_vfuncid = id;
}

void MWSFSVM_DeleteVfunc(void)
{
	fn_80222148(MWSFSVM_SVR_VFUNC, mwsfsvm_vfuncid);
}

void MWSFSVM_EntryIdleFunc(SvmServerFunc func, void* obj)
{
	mwsfsvm_idleid = fn_80222290(MWSFSVM_SVR_IDLE, func, obj);
}

void MWSFSVM_DeleteIdleFunc(void)
{
	fn_80222148(MWSFSVM_SVR_IDLE, mwsfsvm_idleid);
}

void MWSFSVM_EntryMainFunc(SvmServerFunc func, void* obj)
{
	mwsfsvm_mainid = fn_80222290(MWSFSVM_SVR_MAIN, func, obj);
}

void MWSFSVM_DeleteMainFunc(void)
{
	fn_80222148(MWSFSVM_SVR_MAIN, mwsfsvm_mainid);
}

s32 MWSFSVM_LockVar(void)
{
	fn_802228B4();
	return 1;
}

void MWSFSVM_UnlockVar(s32 lock)
{
	fn_802226EC();
}

s32 MWSFSVM_LockSync(void)
{
	fn_8022284C();
	return 1;
}

void MWSFSVM_UnlockSync(s32 lock)
{
	fn_8022265C();
}

s32 MWSFSVM_LockRsc(void)
{
	fn_802227E4();
	return 1;
}

void MWSFSVM_UnlockRsc(s32 lock)
{
	fn_802225CC();
}

s32 MWSFSVM_LockThrd(void)
{
	fn_8022277C();
	return 1;
}

void MWSFSVM_UnlockThrd(s32 lock)
{
	fn_8022253C();
}

s32 MWSFSVM_TestAndSet(s32* flag)
{
	return fn_802218A8(flag);
}

void MWSFSVM_Error(const char* fmt, ...)
{
	__va_list ap;

	memset(mwsfsvm_errmsg, 0, sizeof(mwsfsvm_errmsg));
	__builtin_va_info(&ap);
	vsprintf(mwsfsvm_errmsg, fmt, ap);
	fn_8022240C(mwsfsvm_errmsg);
}

void MWSFSVM_GotoIdleBorder(void)
{
	fn_80221E4C(MWSFSVM_SVR_IDLE);
}

void mwPlyEntryErrFn(SvmErrorFunc func, void* obj)
{
	ADXM_SetCbErr(func, obj);
}

void mwl_callErrCb(const char* msg)
{
	fn_8022240C(msg);
}
