#include "runtime/SpriteSoundLeaves.h"
#include "assets/SpriteLibraries.h"
#include <string.h>

/* 0x00540500 */
void SpriteEntryRelease(CrtHeapAllocContext *heap,void *receiver)
{
    SpriteLibrary *entry = receiver;
    _Static_assert(sizeof(entry->pixels)==4,"native x86 allocation pointer");
    if (entry->pixels != NULL) {
        CrtFree(heap,entry->pixels);
        entry->pixels = NULL;
    }
    entry->name[0] = 0;
    entry->pixelBytes = 0;
    entry->imageCount = 0;
    entry->tagCount = 0;
}

/* 0x0053BC80 */
void SoundLoadVariant(const SoundVariantBindings *c,int32_t id,const char *path,int32_t mode)
{
    if (mode == 0) {
        uint32_t result = SoundFileIdLoad(c->loader,path);
        c->entries[id].primary = result;
    } else if (mode == 1) {
        SoundVariants *entry = &c->entries[id];
        if (entry->alternativeCount < 10) {
            uint32_t result = SoundFileIdLoad(c->loader,path);
            entry->alternatives[entry->alternativeCount] = result;
            entry->alternativeCount = (int32_t)((uint32_t)entry->alternativeCount+1u);
        }
    }
}
