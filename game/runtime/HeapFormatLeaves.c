#include "runtime/HeapFormatLeaves.h"
#include <string.h>

/* 0x005653EB */
int32_t CrtInitializeProcessHeap(const CrtHeapInitBindings *c,int32_t mode)
{
    void *handle=c->create((uint32_t)(mode==0),0x1000,0);
    *c->handle=handle;
    if (handle!=0) {
        if (CrtSmallHeapInit(c->heap)!=0) return 1;
        (void)c->destroy(*c->handle);
    }
    return 0;
}

/* 0x0056489E */
void CrtReleaseFileBuffer(CrtSmallHeapFreeContext *heap,CrtFileLeaf *file)
{
    uint32_t flags=file->flags;
    if ((flags&0x83u)!=0 && (flags&8u)!=0) {
        CrtHeapFree(heap,file->base);
        uint16_t low;
        memcpy(&low,&file->flags,2);
        low=(uint16_t)(low&0xfbf7u);
        memcpy(&file->flags,&low,2);
        file->current=0;
        file->base=0;
        file->count=0;
    }
}

/* 0x0056A857 */
int32_t CrtCollateMultibyteCaseInsensitive(const CrtCollationBindings *c,const uint8_t *first,const uint8_t *second,uint32_t bytes)
{
    if (bytes==0) return 0;
    int32_t result=c->compare(*c->locale,1,first,(int32_t)bytes,second,(int32_t)bytes,*c->codepage);
    if (result==0) return INT32_MAX;
    return (int32_t)((uint32_t)result-2u);
}

/* 0x0056452A */
char *CrtSelectFloatFormat(const CrtFloatFormatSelectBindings *c,const double *value,char *buffer,int32_t format,int32_t precision,int32_t capitals)
{
    if (format=='e'||format=='E') return c->scientific(value,buffer,precision,capitals);
    if (format=='f') return c->fixed(value,buffer,precision);
    return c->general(value,buffer,precision,capitals);
}
