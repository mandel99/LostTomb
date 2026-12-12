#include "pharaoh/runtime/sprite_sound_leaves.h"
#include "pharaoh/assets/sprite_libraries.h"
#include <string.h>

/* 0x00540500 */
void pharaoh_sprite_entry_release(PharaohCrtHeapAllocContext *heap,void *receiver)
{
    PharaohSpriteLibrary *entry = receiver;
    _Static_assert(sizeof(entry->pixels)==4,"native x86 allocation pointer");
    if (entry->pixels != NULL) {
        pharaoh_crt_free(heap,entry->pixels);
        entry->pixels = NULL;
    }
    entry->name[0] = 0;
    entry->pixel_bytes = 0;
    entry->image_count = 0;
    entry->tag_count = 0;
}

/* 0x0053BC80 */
void pharaoh_sound_load_variant(const PharaohSoundVariantBindings *c,int32_t id,const char *path,int32_t mode)
{
    if (mode == 0) {
        uint32_t result = pharaoh_sound_file_id_load(c->loader,path);
        c->entries[id].primary = result;
    } else if (mode == 1) {
        PharaohSoundVariants *entry = &c->entries[id];
        if (entry->alternative_count < 10) {
            uint32_t result = pharaoh_sound_file_id_load(c->loader,path);
            entry->alternatives[entry->alternative_count] = result;
            entry->alternative_count = (int32_t)((uint32_t)entry->alternative_count+1u);
        }
    }
}
