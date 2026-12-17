#include "cri/mwsfd.h"

/*
 * CRI Sofdec library unit: .text 0x57E84--0x5865C (20 functions), .rodata
 * 0x2798--0x29A8 and the library .bss block at 0x1BAA0. The file name is a
 * placeholder; the original one is UNKNOWN.
 *
 * Names: the PS2 build carries the same 20 functions in the reverse order
 * (MWSFLIB_GetLibWorkPtr .. MWSFLIB_GetSeekFlg) with matching sizes and calls,
 * and names the data objects mwsfd_ver_str, mwsfd_trentry, mwsfd_initsfdpara,
 * mwsfd_siz_mwplyhn, mwsfd_init_cnt, mwsfd_init_flag, mwsfd_libwork,
 * mwsfd_err_mwsfdhn and mwsfd_err_sfdhn (CORROBORATED). The error-message
 * buffer, error history and mwsfd_ver_ref names are inferred.
 *
 * Inlining: with -inline deferred, CodeWarrior inlines a callee whose own
 * (pre-inline) body is small enough. Retail keeps mwPlyInitSfdFx out of line
 * in mwPlyResetSfdFx; the ret/vhz locals in mwPlyInitSfdFx give it that size
 * and also put the 59.94f literal in its retail place in the pool (it is
 * otherwise created first by the inlined copy). The exact original statements
 * are a HYPOTHESIS; the result is word-exact.
 */

typedef struct MwsfdInitSfdPara {
	const void* trentry; /* 0x0 */
	s32 vhz;             /* 0x4 (display rate in millihertz) */
} MwsfdInitSfdPara;

extern s32 sprintf(char* buf, const char* fmt, ...);
extern void* memset(void* dst, s32 c, u32 n);

extern s32 SFD_IsVersionCompatible(const char* ver, s32 libsize);
extern s32 SFD_Init(MwsfdInitSfdPara* para);
extern s32 SFD_Finish(void);
extern s32 SFD_SetErrFn(void* sfd, void (*fn)(MwsfdHn mwply, s32 code), void* obj);
extern void* mwPlyGetSfdHn(MwsfdHn mwply);
extern void mwSfdDestroy(MwsfdHn mwply);
extern void MWSFD_SetCond(MwsfdHn mwply, s32 id, s32 value);
extern void MWSFSVR_SetMwsfdSvrFlg(s32 flg);
extern s32 MWSFSVR_VsyncThrdProc(void);
extern s32 MWSFSVR_MainThrdProc(void);
extern s32 MWSFSVR_IdleThrdProc(void);
extern void MWSFSVM_Init(void);
extern void MWSFSVM_Finish(void);
extern void MWSFSVM_EntryIdVfunc(s32 id, s32 (*fn)(void), void* obj);
extern void MWSFSVM_EntryMainFunc(s32 (*fn)(void), void* obj);
extern void MWSFSVM_EntryIdleFunc(s32 (*fn)(void), void* obj);
extern void MWSFSVM_DeleteVfunc(void);
extern void MWSFSVM_DeleteMainFunc(void);
extern void MWSFSVM_DeleteIdleFunc(void);
extern s32 MWSTM_InitStatic(void);
extern void MWSTM_FinishStatic(void);
extern void MWSFSFX_Init(void);
extern void MWSFSFX_Finish(void);
extern void ADXT_Init(void);
extern void ADXT_Finish(void);

/* main.dol: SJRBF_Init/Finish, SJMEM_Init/Finish, SJUNI_Init/Finish,
 * LSC_Init/Finish and LSC_EntryErrFunc (names from the PS2 calls). */
extern void fn_802214E8(void);
extern void fn_80221498(void);
extern void fn_80220B74(void);
extern void fn_80220B2C(void);
extern void fn_802215BC(void);
extern void fn_80221574(void);
extern void fn_80220284(void);
extern void fn_802201E0(void);
extern void fn_8021F4D0(void (*fn)(void* obj, const char* msg), void* obj);

/* Vsync counter owned by the server unit (PS2: mwg_vcnt). */
extern s32 lbl_17_bss_1CD24;

/* One array: the build banner and the "Append" patch note follow each other
 * with no alignment gap, so they are a single object. */
const char mwsfd_ver_str[] = "\nMWSFD/GC Ver.2.73 Build:May  9 2003 15:17:37\n"
                             "\0Append: MW2407 GC05Sep2002Patch3\n";

/* SFD transfer entries (SFD-owned tables). */
extern const u8 lbl_17_rodata_1040[];
extern const u8 lbl_17_rodata_1078[];
extern const u8 lbl_17_rodata_10C0[];
extern const u8 lbl_17_rodata_13B0[];
extern const u8 lbl_17_rodata_DF0[];
extern const u8 lbl_17_rodata_E58[];
extern const u8 lbl_17_rodata_1378[];

const void* const mwsfd_trentry[15] = {
	lbl_17_rodata_1040,
	lbl_17_rodata_1078,
	lbl_17_rodata_10C0,
	lbl_17_rodata_13B0,
	lbl_17_rodata_DF0,
	lbl_17_rodata_E58,
	lbl_17_rodata_1378,
};
const MwsfdInitSfdPara mwsfd_initsfdpara = { mwsfd_trentry, 59940 };
const s32 mwsfd_siz_mwplyhn              = sizeof(MwsfdObj);

/* Uninitialized data comes out in the reverse order of definition, like the
 * functions: mwsfd_init_cnt is first in .bss and mwsfd_ver_ref is last. */
const char* mwsfd_ver_ref;
MwsfdLibWork mwsfd_libwork;
s32 mwsfd_err_hist[16];
s32 mwsfd_err_cnt;
char mwsfd_err_msg[0x80];
MwsfdHn mwsfd_err_mwsfdhn;
void* mwsfd_err_sfdhn;
s32 mwsfd_init_flag;
s32 mwsfd_init_cnt;

MwsfdLibWork* MWSFLIB_GetLibWorkPtr(void)
{
	return &mwsfd_libwork;
}

void mwsflib_LscErrFunc(void* obj, const char* msg)
{
	MWSFSVM_Error(msg);
}

void mwPlyInitSfdFx(MwsfdInitPrm* iprm);
void mwsflib_SetSvrFunc(void);
void mwsflib_InitLibWork(MwsfdInitPrm* iprm);
void mwsflib_SetDefCond(MwsfdInitPrm* iprm);
s32 mwPlySfdInit(s32 vhz);
s32 mwPlySfdFinish(void);
void MWSFLIB_SfdErrFunc(MwsfdHn mwply, s32 code);

void mwPlyInitSfdFx(MwsfdInitPrm* iprm)
{
	s32 vhz;
	s32 ret;

	if (iprm == NULL) {
		MWSFSVM_Error("E1122611 mwPlyInitSfdFx: iprm is NULL.");
		return;
	}
	mwsfd_ver_ref = mwsfd_ver_str;
	MWSFSVM_Init();
	iprm->disp_latency -= 2;
	if (iprm->disp_latency < 0) {
		iprm->disp_latency = 0;
	}
	if (mwsfd_init_cnt == 0) {
		ADXT_Init();
		fn_802214E8();
		fn_80220B74();
		fn_802215BC();
		ret = MWSTM_InitStatic();
		if (ret != 0) {
			MWSFLIB_SetErrCode(-101);
			MWSFSVM_Error("E2005 mwPlyInitSfdFx: can't init GSC");
		}
		mwsflib_InitLibWork(iprm);
		lbl_17_bss_1CD24 = 0;
		vhz              = (s32)(iprm->vhz * 1000.0f + 0.5);
		ret              = mwPlySfdInit(vhz);
		if (ret != 0) {
			MWSFSVM_Error("ERR20010421A : mwPlyInitSfdFx");
		}
		mwsfd_init_flag = 1;
		mwsflib_SetDefCond(iprm);
		fn_80220284();
		fn_8021F4D0(mwsflib_LscErrFunc, NULL);
		MWSFSFX_Init();
		mwsflib_SetSvrFunc();
	}
	mwsfd_init_cnt++;
}

void mwsflib_SetSvrFunc(void)
{
	MWSFSVM_EntryIdVfunc(2, MWSFSVR_VsyncThrdProc, NULL);
	MWSFSVM_EntryMainFunc(MWSFSVR_MainThrdProc, NULL);
	MWSFSVM_EntryIdleFunc(MWSFSVR_IdleThrdProc, NULL);
}

void mwsflib_InitLibWork(MwsfdInitPrm* iprm)
{
	MwsfdLibWork* lib;

	lib = &mwsfd_libwork;
	memset(lib, 0, sizeof(MwsfdLibWork));
	MWSFSVR_SetMwsfdSvrFlg(0);
	mwsfd_libwork.vsyncflg = 0;
	if (iprm != NULL) {
		mwsfd_libwork.vhz       = iprm->vhz;
		mwsfd_libwork.dispcycle = iprm->disp_cycle;
		mwsfd_libwork.latency   = iprm->disp_latency;
		mwsfd_libwork.decsvr    = iprm->dec_svr;
	} else {
		mwsfd_libwork.dispcycle = 1;
		mwsfd_libwork.vhz       = 59.94f;
		mwsfd_libwork.latency   = 1;
		mwsfd_libwork.decsvr    = 0;
	}
	lib->usepicusr = 1;
	lib->pausebdr  = 1;
}

void MWSFD_SetUsePicUsr(s32 sw)
{
	mwsfd_libwork.usepicusr = sw;
}

s32 MWSFD_GetUsePicUsr(void)
{
	return mwsfd_libwork.usepicusr;
}

void MWSFD_SetPauseBdr(s32 sw)
{
	mwsfd_libwork.pausebdr = sw;
}

s32 MWSFD_GetPauseBdr(void)
{
	return mwsfd_libwork.pausebdr;
}

void mwsflib_SetDefCond(MwsfdInitPrm* iprm)
{
	MWSFD_SetCond(NULL, 27, (s32)iprm->vhz);
	MWSFD_SetCond(NULL, 7, 1);
}

void mwPlyResetSfdFx(MwsfdInitPrm* iprm)
{
	if (mwsfd_init_cnt != 0) {
		mwsfd_init_cnt = 0;
		mwPlyInitSfdFx(iprm);
	}
}

void mwPlyFinishSfdFx(void)
{
	MwsfdLibWork* lib;
	MwsfdObj* mwply;
	s32 i;

	lib = MWSFLIB_GetLibWorkPtr();
	if (--mwsfd_init_cnt == 0) {
		for (i = 0; i < 8; i++) {
			mwply = &lib->objs[i];
			if (mwply->used == 1) {
				mwSfdDestroy(mwply);
			}
		}
		MWSFSVM_DeleteVfunc();
		MWSFSVM_DeleteMainFunc();
		MWSFSVM_DeleteIdleFunc();
		MWSFSFX_Finish();
		fn_802201E0();
		mwPlySfdFinish();
		ADXT_Finish();
		MWSTM_FinishStatic();
		fn_80221574();
		fn_80220B2C();
		fn_80221498();
		MWSFSVM_Finish();
	}
}

s32 MWSFLIB_SetErrCode(s32 code)
{
	mwsfd_libwork.errcode = code;
	return (code == 0) ? 0 : code;
}

s32 MWSFD_GetErrCode(void)
{
	return mwsfd_libwork.errcode;
}

s32 mwPlySfdInit(s32 vhz)
{
	MwsfdInitSfdPara para;

	para     = mwsfd_initsfdpara;
	para.vhz = vhz;
	if (SFD_IsVersionCompatible("1.852", 0x29D8) != 1) {
		MWSFSVM_Error("E011081 mwPlySfdInit: Not compatible SFD Version.");
		return -1;
	}
	if (SFD_Init(&para) != 0) {
		return MWSFLIB_SetErrCode(-301);
	}
	if (SFD_SetErrFn(NULL, MWSFLIB_SfdErrFunc, NULL) != 0) {
		return MWSFLIB_SetErrCode(-303);
	}
	return 0;
}

s32 mwPlySfdFinish(void)
{
	SFD_Finish();
	return 0;
}

void MWSFLIB_SfdErrFunc(MwsfdHn mwply, s32 code)
{
	void* sfd;

	if (mwply != NULL) {
		sfd               = mwPlyGetSfdHn(mwply);
		mwsfd_err_mwsfdhn = mwply;
		mwsfd_err_sfdhn   = sfd;
	} else {
		mwsfd_err_mwsfdhn = NULL;
		mwsfd_err_sfdhn   = NULL;
	}
	if (code != 0) {
		mwsfd_err_hist[mwsfd_err_cnt] = code;
		if (mwsfd_err_cnt < 15) {
			mwsfd_err_cnt++;
		}
	}
	switch (code) {
		case -3:
		case -2:
			sprintf(mwsfd_err_msg, "DATA ERROR(%08X)", code);
			break;
		case (s32)0xFF000F17:
		case (s32)0xFF000F18:
			sprintf(mwsfd_err_msg, "SFD ERROR(%08X): width, height of cprm is short.", code);
			break;
		case (s32)0xFF000F1C:
			sprintf(mwsfd_err_msg,
			    "SFD ERROR(%08X): Picture data size is large. Please increase MAXBPS of creation "
			    "parameter.",
			    code);
			break;
		default:
			sprintf(mwsfd_err_msg, "SFD ERROR(%08X)", code);
			break;
	}
	MWSFSVM_Error(mwsfd_err_msg);
}

MwsfdHn MWSFD_GetErrMwplyHn(void)
{
	return mwsfd_err_mwsfdhn;
}

void MWSFLIB_SetSeekFlg(s32 flg)
{
	mwsfd_libwork.seekflg = flg;
}

s32 MWSFLIB_GetSeekFlg(void)
{
	return mwsfd_libwork.seekflg;
}
