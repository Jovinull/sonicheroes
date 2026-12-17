#include "types.h"
#include "dolphin/ppc.h"

/*
 * Save and restore of the paired-single quantization registers GQR2..GQR7:
 * .text 0x501D4--0x5023C. Both have no PS2 counterpart (GC only) and keep
 * their address names; the file name is a placeholder and the original one
 * is UNKNOWN.
 *
 * This is a unit of its own (VERIFIED): CodeWarrior emits asm functions
 * before the deferred C functions of a unit, and these two follow the timer
 * functions of utytmr.c. They are asm because they move special purpose
 * registers. The argument holds GQR0..GQR7 in gqr[0..7]; only GQR2..GQR7 are
 * touched.
 */

// clang-format off
/* Restores GQR2..GQR7 from gqr[2..7]. */
asm void fn_17_501D4(register u32* gqr)
{
#ifdef __MWERKS__
	nofralloc
	lwz     r0, 0x8(gqr)
	lwz     r4, 0xC(gqr)
	lwz     r5, 0x10(gqr)
	lwz     r6, 0x14(gqr)
	lwz     r7, 0x18(gqr)
	lwz     r3, 0x1C(gqr)
	mtspr   SPR_GQR2, r0
	mtspr   SPR_GQR3, r4
	mtspr   SPR_GQR4, r5
	mtspr   SPR_GQR5, r6
	mtspr   SPR_GQR6, r7
	mtspr   SPR_GQR7, r3
	blr
#endif
}

/* Saves GQR2..GQR7 into gqr[2..7]. */
asm void fn_17_50208(register u32* gqr)
{
#ifdef __MWERKS__
	nofralloc
	mfspr   r0, SPR_GQR2
	mfspr   r4, SPR_GQR3
	mfspr   r5, SPR_GQR4
	mfspr   r6, SPR_GQR5
	mfspr   r7, SPR_GQR6
	mfspr   r8, SPR_GQR7
	stw     r0, 0x8(gqr)
	stw     r4, 0xC(gqr)
	stw     r5, 0x10(gqr)
	stw     r6, 0x14(gqr)
	stw     r7, 0x18(gqr)
	stw     r8, 0x1C(gqr)
	blr
#endif
}
// clang-format on
