#pragma once
#include <stdint.h>
#include <stddef.h>
#include "runtime/CrtRuntimeLeaves.h"
#include "runtime/CrtIostream.h"
#include "runtime/CrtHeapAlloc.h"

typedef struct CrtBufferAllocation {
    uint32_t *allocationCount; /* 0x0126640C */
    CrtHeapAllocContext *heap;
} CrtBufferAllocation;
typedef struct CrtWideCharBindings {
    const uint32_t *locale; /* 0x0126648C */
    const uint32_t *codepage; /* 0x0126649C */
    const int32_t *maxBytes; /* 0x00604E64 */
    int32_t *error; /* 0x01266430 */
    int32_t (*convert)(uint32_t,uint32_t,const uint16_t *,int32_t,char *,int32_t,const char *,int32_t *); /* IAT 0x0056F0F0 */
} CrtWideCharBindings;
/* 0x0053DFD0 */
void CrtStrstreamDestroyAt14(const CrtIostreamHost *host,void *object);
/* 0x0056533C */
void CrtOutputRepeat(uint32_t value,int32_t count,CrtFileLeaf *stream,int32_t *written,const struct LowioWriteLive *flush);
/* 0x0056536D */
void CrtOutputSpan(const int8_t *text,int32_t count,CrtFileLeaf *stream,int32_t *written,const struct LowioWriteLive *flush);
/* 0x0056917B */
uint8_t *CrtAllocateFileBuffer(const CrtBufferAllocation *c,CrtFileLeaf *file);
/* 0x005691E5 */
int32_t CrtWideCharToMultibyte(const CrtWideCharBindings *c,char *destination,uint16_t value);
