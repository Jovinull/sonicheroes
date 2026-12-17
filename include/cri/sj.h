#ifndef CRI_SJ_H
#define CRI_SJ_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CriStream CriStream;
typedef void (*SjErrorFunc)(void* object, s32 error);

typedef struct CriChunk {
	s8* addr;
	s32 size;
} CriChunk;

typedef struct CriStreamVtable {
	u8 unknown00[0xc];
	void (*destroy)(CriStream* stream);
	u8 unknown10[4];
	void (*reset)(CriStream* stream);
	void (*read)(CriStream* stream, s32 which, s32 size, CriChunk* out);
	void (*unget)(CriStream* stream, s32 which, CriChunk* chunk);
	void (*put)(CriStream* stream, s32 which, CriChunk* chunk);
	s32 (*get)(CriStream* stream, s32 arg);
} CriStreamVtable;

struct CriStream {
	CriStreamVtable* vtbl;
};

CriStream* fn_80221300(void* buffer, s32 length, s32 margin);
s8* fn_80221610(const CriChunk* input, const char* name, const char* stop, CriChunk* output);
void fn_80221888(const char* message);
void fn_80221824(CriChunk* source, s32 size, CriChunk* consumed, CriChunk* remaining);

#ifdef __cplusplus
}
#endif

#endif
