#ifndef MSL_C_STRING_H
#define MSL_C_STRING_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void* memset(void* destination, s32 value, u32 size);
u32 strlen(const char* string);
void* memcpy(void* destination, const void* source, u32 size);
s32 strncmp(const char* lhs, const char* rhs, u32 count);
char* strncpy(char* destination, const char* source, u32 size);
int memcmp(const void* lhs, const void* rhs, u32 count);
char* strcpy(char* destination, const char* source);
char* strstr(const char* string, const char* search);

#ifdef __cplusplus
}
#endif

#endif
