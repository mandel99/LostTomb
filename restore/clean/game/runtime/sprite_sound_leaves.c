#include "pharaoh/runtime/sprite_sound_leaves.h"
#include <string.h>

/* 0x00540500 */
void pharaoh_sprite_entry_release(PharaohCrtHeapAllocContext *heap,void *receiver)
{
    uint8_t *entry = receiver;
    uint32_t pointer_bits;
    const uint32_t zero = 0;
    memcpy(&pointer_bits,entry+0xcc24,4);
    if (pointer_bits != 0) {
        void *allocation;
        _Static_assert(sizeof(allocation)==4,"native x86 allocation pointer");
        memcpy(&allocation,&pointer_bits,4);
        pharaoh_crt_free(heap,allocation);
        memcpy(entry+0xcc24,&zero,4);
    }
    entry[0] = 0;
    memcpy(entry+0xcc28,&zero,4);
    memcpy(entry+0xcc2c,&zero,4);
    memcpy(entry+0xcc30,&zero,4);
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
