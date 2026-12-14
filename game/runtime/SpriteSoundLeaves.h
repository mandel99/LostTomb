#pragma once
#include <stdint.h>
#include <stddef.h>
#include "runtime/CrtHeapAlloc.h"
#include "runtime/SoundFileIdLoad.h"

typedef struct SoundVariants {
    uint32_t alternatives[10];
    uint32_t primary;
    int32_t alternativeCount;
} SoundVariants;
_Static_assert(sizeof(SoundVariants)==0x30,"native sound variant stride");
typedef struct SoundVariantBindings {
    SoundVariants *entries; /* 0x00F54550 */
    const SoundFileIdLoadContext *loader;
} SoundVariantBindings;

/* 0x00540500 */
void SpriteEntryRelease(CrtHeapAllocContext *heap,void *receiver);
/* 0x0053BC80 */
void SoundLoadVariant(const SoundVariantBindings *c,int32_t id,const char *path,int32_t mode);
