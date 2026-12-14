#pragma once
#include "runtime/CrtHeapAlloc.h"
#include "runtime/CrtRuntimeLeaves.h"
typedef struct CrtGetcwdContext {
    int32_t *errnoValue; /* 0x01266430 */
    uint32_t *dosError; /* 0x01266434 */
    CrtHeapAllocContext *heap;
    void *userData;
    int32_t (*driveType)(void *,const char root[4]); /* GetDriveTypeA, IAT 0x0056F038 */
    uint32_t (*currentDirectory)(void *,uint32_t capacity,char *buffer); /* GetCurrentDirectoryA, IAT 0x0056F080 */
    uint32_t (*fullPath)(void *,const char *,uint32_t capacity,char *,char **); /* GetFullPathNameA, IAT 0x0056F090 */
} CrtGetcwdContext;
char *CrtGetDriveDirectory(const CrtGetcwdContext *c,uint32_t drive,char *destination,int32_t capacity); /* 0x0056240F */
