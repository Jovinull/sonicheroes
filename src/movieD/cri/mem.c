/*
 * CRI memory copy wrappers (MEM) for movieD.
 *
 * The MEM_Copy* entry points copy memory for the CRI middleware; the PS2
 * build keeps separate entry points for aligned (4, 8 and 32 byte) and
 * scratchpad copies, and on GameCube every one of them is a plain memcpy.
 * The MEM_* names and their order are CORROBORATED by the PS2 build symbols
 * (the GameCube code emits them in reverse order).
 */
#include "types.h"

void* memcpy(void* dst, const void* src, u32 n);

void MEM_Copy(void* dst, const void* src, s32 n)
{
	memcpy(dst, src, n);
}

void MEM_Copy4(void* dst, const void* src, s32 n)
{
	memcpy(dst, src, n);
}

void MEM_Copy8(void* dst, const void* src, s32 n)
{
	memcpy(dst, src, n);
}

void MEM_Copy32(void* dst, const void* src, s32 n)
{
	memcpy(dst, src, n);
}

void MEM_CopySq(void* dst, const void* src, s32 n)
{
	memcpy(dst, src, n);
}

void MEM_CopySq4(void* dst, const void* src, s32 n)
{
	memcpy(dst, src, n);
}

void MEM_CopySq8(void* dst, const void* src, s32 n)
{
	memcpy(dst, src, n);
}

void MEM_CopySq32(void* dst, const void* src, s32 n)
{
	memcpy(dst, src, n);
}
