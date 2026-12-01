#ifndef PHARAOH_RUNTIME_ENVIRONMENT_AND_DESCRIPTORS_H
#define PHARAOH_RUNTIME_ENVIRONMENT_AND_DESCRIPTORS_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/runtime/crt_runtime_leaves.h"
#include "pharaoh/core/memory_strings.h"
#include "pharaoh/runtime/heap_format_leaves.h"

typedef struct PharaohCrtEnvironmentBindings {
    const uint32_t *ready; /* 0x01266A80 */
    char ***narrow; /* 0x01266458 */
    const uint16_t *const *const *wide; /* 0x01266460 */
    PharaohCrtHeapAllocContext *heap;
    const PharaohCrtCollationBindings *collation;
    int32_t (*convert)(uint32_t,uint32_t,const uint16_t *,int32_t,char *,int32_t,const char *,int32_t *); /* IAT 0x0056F0F0 */
    int32_t (*install)(char *entry,int32_t mode); /* 0x0056AEBE */
} PharaohCrtEnvironmentBindings;
typedef struct PharaohCrtDescriptorAllocate {
    PharaohCrtLowioLeafRecord **blocks; /* 0x01266960, 64 pointers */
    uint32_t *capacity; /* 0x01266A60 */
    PharaohCrtHeapAllocContext *heap;
} PharaohCrtDescriptorAllocate;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(PharaohCrtLowioLeafRecord)==8,"native descriptor stride");
#endif
/* 0x00566840 */
int32_t pharaoh_crt_allocate_descriptor(const PharaohCrtDescriptorAllocate *c);
/* 0x0056A896 */
int32_t pharaoh_crt_convert_wide_environment(const PharaohCrtEnvironmentBindings *c);
/* 0x005696A2 */
char *pharaoh_crt_get_environment(const PharaohCrtEnvironmentBindings *c,const char *name);
#endif
