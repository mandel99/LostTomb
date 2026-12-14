#pragma once
#include <stdint.h>
#include <stddef.h>
#include "runtime/CrtHeapAlloc.h"
#include "runtime/CrtRuntimeLeaves.h"
#include "core/MemoryStrings.h"
#include "runtime/HeapFormatLeaves.h"

typedef struct CrtEnvironmentBindings {
    const uint32_t *ready; /* 0x01266A80 */
    char ***narrow; /* 0x01266458 */
    const uint16_t *const *const *wide; /* 0x01266460 */
    CrtHeapAllocContext *heap;
    const CrtCollationBindings *collation;
    int32_t (*convert)(uint32_t,uint32_t,const uint16_t *,int32_t,char *,int32_t,const char *,int32_t *); /* IAT 0x0056F0F0 */
    int32_t (*install)(char *entry,int32_t mode); /* 0x0056AEBE */
} CrtEnvironmentBindings;
typedef struct CrtDescriptorAllocate {
    CrtLowioLeafRecord **blocks; /* 0x01266960, 64 pointers */
    uint32_t *capacity; /* 0x01266A60 */
    CrtHeapAllocContext *heap;
} CrtDescriptorAllocate;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(CrtLowioLeafRecord)==8,"native descriptor stride");
#endif
/* 0x00566840 */
int32_t CrtAllocateDescriptor(const CrtDescriptorAllocate *c);
/* 0x0056A896 */
int32_t CrtConvertWideEnvironment(const CrtEnvironmentBindings *c);
/* 0x005696A2 */
char *CrtGetEnvironment(const CrtEnvironmentBindings *c,const char *name);
