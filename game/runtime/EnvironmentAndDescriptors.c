#include "runtime/EnvironmentAndDescriptors.h"
#include <string.h>



/* 0x00566840 */
int32_t CrtAllocateDescriptor(const CrtDescriptorAllocate *c)
{
    for (int32_t i=0;i<64;++i) {
        CrtLowioLeafRecord *block=c->blocks[i];
        if (!block) {
            block=CrtMalloc(c->heap,0x100);
            if (!block) return -1;
            *c->capacity+=32u;
            c->blocks[i]=block;
            for (int32_t j=0;j<32;++j) {
                block[j].flags=0;
                block[j].handle=(intptr_t)-1;
                block[j].pipeCharacter=10;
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
int32_t CrtConvertWideEnvironment(const CrtEnvironmentBindings *c)
{
    const uint16_t *const *slot=*c->wide;
    while (*slot) {
        int32_t bytes=c->convert(1,0,*slot,-1,0,0,0,0);
        if (!bytes) return -1;
        char *entry=CrtMalloc(c->heap,(size_t)(uint32_t)bytes);
        if (!entry) return -1;
        if (!c->convert(1,0,*slot,-1,entry,bytes,0,0)) return -1;
        (void)c->install(entry,0);
        ++slot;
    }
    return 0;
}

/* 0x005696A2 */
char *CrtGetEnvironment(const CrtEnvironmentBindings *c,const char *name)
{
    uint32_t ready=*c->ready;
    char **slot=*c->narrow;
    if (!ready) return 0;
    if (!slot) {
        if (!*c->wide || CrtConvertWideEnvironment(c)!=0) return 0;
        slot=*c->narrow;
        if (!slot) return 0;
    }
    if (!name) return 0;
    size_t length=StringLength(name);
    for (;*slot;++slot) {
        size_t entryLength=StringLength(*slot);
        if (entryLength>length && (*slot)[length]=='=' && !CrtCollateMultibyteCaseInsensitive(c->collation,(const uint8_t *)*slot,(const uint8_t *)name,(uint32_t)length))
            return *slot+length+1;
    }
    return 0;
}

