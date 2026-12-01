#include "pharaoh/rendering/bitmap_rows_live.h"
#include "pharaoh/core/memory_strings.h"
#include <string.h>
static uint32_t read32(const uint8_t *p){uint32_t v;memcpy(&v,p,sizeof v);return v;}
/* 0x004CEE00 */
int32_t pharaoh_bitmap_reverse_rows(const PharaohBitmapRowsLive *c,uint8_t *bitmap)
{
    uint8_t file_header[14],info_header[40];
    pharaoh_memory_copy_forward(bitmap,file_header,14);
    pharaoh_memory_copy_forward(bitmap+14,info_header,40);
    *c->width=(int32_t)read32(info_header+4);
    *c->height=(int32_t)read32(info_header+8);
    uint32_t size=read32(info_header+20);
    *c->size=size;
    uint8_t *allocation=pharaoh_crt_malloc(c->heap,size);
    if (!allocation) return 0;
    uint8_t *pixels=bitmap+read32(file_header+10);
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
    pharaoh_memory_copy_forward(allocation,pixels,(int32_t)*c->size);
    pharaoh_crt_heap_free(c->heap_free,allocation);
    return 1;
}
