#pragma once
#include <stdint.h>
#include <stddef.h>
#include "runtime/CrtRuntimeLeaves.h"
#include "runtime/CrtStartupLeaves.h"
#include "runtime/CrtSmallHeapFree.h"
#include "runtime/ExitAndFormatWrappers.h"

typedef struct CrtHeapInitBindings {
    CrtHeapAllocContext *heap;
    void **handle; /* 0x01266A7C */
    void *(*create)(uint32_t,uint32_t,uint32_t); /* IAT 0x0056F0B8 */
    int32_t (*destroy)(void *); /* IAT 0x0056F0C0 */
} CrtHeapInitBindings;
typedef struct CrtCollationBindings {
    const uint32_t *locale; /* 0x01266944 */
    const uint32_t *codepage; /* 0x01266710 */
    int32_t (*compare)(uint32_t,uint32_t,const uint8_t *,int32_t,const uint8_t *,int32_t,uint32_t); /* 0x0056AC16 */
} CrtCollationBindings;
typedef struct CrtFloatFormatSelectBindings {
    char *(*scientific)(const double *,char *,int32_t,int32_t); /* 0x00564263 */
    char *(*fixed)(const double *,char *,int32_t); /* 0x00564367 */
    char *(*general)(const double *,char *,int32_t,int32_t); /* 0x00564445 */
} CrtFloatFormatSelectBindings;

/* 0x005653EB */
int32_t CrtInitializeProcessHeap(const CrtHeapInitBindings *c,int32_t mode);
/* 0x0056489E */
void CrtReleaseFileBuffer(CrtSmallHeapFreeContext *heap,CrtFileLeaf *file);
/* 0x0056A857 */
int32_t CrtCollateMultibyteCaseInsensitive(const CrtCollationBindings *c,const uint8_t *first,const uint8_t *second,uint32_t bytes);
/* 0x0056452A */
char *CrtSelectFloatFormat(const CrtFloatFormatSelectBindings *c,const double *value,char *buffer,int32_t format,int32_t precision,int32_t capitals);
