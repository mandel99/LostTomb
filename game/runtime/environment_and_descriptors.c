#include "pharaoh/runtime/environment_and_descriptors.h"
#include <string.h>



/* 0x00566840 */
int32_t pharaoh_crt_allocate_descriptor(const PharaohCrtDescriptorAllocate *c)
{
    for (int32_t i=0;i<64;++i) {
        PharaohCrtLowioLeafRecord *block=c->blocks[i];
        if (!block) {
            block=pharaoh_crt_malloc(c->heap,0x100);
            if (!block) return -1;
            *c->capacity+=32u;
            c->blocks[i]=block;
            for (int32_t j=0;j<32;++j) {
                block[j].flags=0;
                block[j].handle=(intptr_t)-1;
                block[j].pipe_character=10;
            }
            return i*32;
        }
        for (int32_t j=0;j<32;++j) {
            if (!(block[j].flags&1u)) {
                block[j].handle=(intptr_t)-1;
                return i*32+j;
            }
        }
    }
    return -1;
}

/* 0x0056A896 */
int32_t pharaoh_crt_convert_wide_environment(const PharaohCrtEnvironmentBindings *c)
{
    const uint16_t *const *slot=*c->wide;
    while (*slot) {
        int32_t bytes=c->convert(1,0,*slot,-1,0,0,0,0);
        if (!bytes) return -1;
        char *entry=pharaoh_crt_malloc(c->heap,(size_t)(uint32_t)bytes);
        if (!entry) return -1;
        if (!c->convert(1,0,*slot,-1,entry,bytes,0,0)) return -1;
        (void)c->install(entry,0);
        ++slot;
    }
    return 0;
}

/* 0x005696A2 */
char *pharaoh_crt_get_environment(const PharaohCrtEnvironmentBindings *c,const char *name)
{
    uint32_t ready=*c->ready;
    char **slot=*c->narrow;
    if (!ready) return 0;
    if (!slot) {
        if (!*c->wide || pharaoh_crt_convert_wide_environment(c)!=0) return 0;
        slot=*c->narrow;
        if (!slot) return 0;
    }
    if (!name) return 0;
    size_t length=pharaoh_string_length(name);
    for (;*slot;++slot) {
        size_t entry_length=pharaoh_string_length(*slot);
        if (entry_length>length && (*slot)[length]=='=' && !pharaoh_crt_collate_multibyte_case_insensitive(c->collation,(const uint8_t *)*slot,(const uint8_t *)name,(uint32_t)length))
            return *slot+length+1;
    }
    return 0;
}

