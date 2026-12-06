#ifndef PHARAOH_RUNTIME_SPRITE_SOUND_LEAVES_H
#define PHARAOH_RUNTIME_SPRITE_SOUND_LEAVES_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/runtime/sound_file_id_load.h"

typedef struct PharaohSoundVariants {
    uint32_t alternatives[10];
    uint32_t primary;
    int32_t alternative_count;
} PharaohSoundVariants;
_Static_assert(sizeof(PharaohSoundVariants)==0x30,"native sound variant stride");
typedef struct PharaohSoundVariantBindings {
    PharaohSoundVariants *entries; /* 0x00F54550 */
    const PharaohSoundFileIdLoadContext *loader;
} PharaohSoundVariantBindings;

/* 0x00540500 */
void pharaoh_sprite_entry_release(PharaohCrtHeapAllocContext *heap,void *receiver);
/* 0x0053BC80 */
void pharaoh_sound_load_variant(const PharaohSoundVariantBindings *c,int32_t id,const char *path,int32_t mode);
#endif
