#include "rendering/BitmapRowsLive.h"
#include "core/MemoryStrings.h"
#include <string.h>
static uint32_t Read32(const uint8_t *p){uint32_t v;memcpy(&v,p,sizeof v);return v;}
/* 0x004CEE00 */
int32_t BitmapReverseRows(const BitmapRowsLive *c,uint8_t *bitmap)
{
    uint8_t fileHeader[14],infoHeader[40];
    MemoryCopyForward(bitmap,fileHeader,14);
    MemoryCopyForward(bitmap+14,infoHeader,40);
    *c->width=(int32_t)Read32(infoHeader+4);
    *c->height=(int32_t)Read32(infoHeader+8);
    uint32_t size=Read32(infoHeader+20);
    *c->size=size;
    uint8_t *allocation=CrtMalloc(c->heap,size);
    if (!allocation) return 0;
    uint8_t *pixels=bitmap+Read32(fileHeader+10);
    const uint8_t *source=pixels+*c->size;
    uint8_t *row=allocation;
    /* No row padding is computed by the original. It uses width as byte stride. */
    for (int32_t y=0;y<*c->height;++y) {
        int32_t width=*c->width;
        if (width>0) {
            ptrdiff_t index=width-1;
            for (int32_t x=0;x<width;++x) {
                row[index--]=*--source;
                width=*c->width;
            }
        }
        row+=width;
    }
    MemoryCopyForward(allocation,pixels,(int32_t)*c->size);
    CrtHeapFree(c->heapFree,allocation);
    return 1;
}
