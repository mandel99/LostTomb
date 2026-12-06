#include "pharaoh/runtime/stream_and_text_leaves.h"
#include <string.h>



/* 0x0053DFD0 */
void pharaoh_crt_strstream_destroy_at_14(const PharaohCrtIostreamHost *host,void *object)
{
    void *base=(uint8_t *)object+0x14;
    pharaoh_crt_strstream_vbase_destroy(host,base);
    host->ios_destroy(host->context,(PharaohCrtIos *)base);
}

/* 0x0056533C */
void pharaoh_crt_output_repeat(const PharaohCrtCharacterOutput *out,uint32_t value,int32_t count,int32_t *written)
{
    while (count>0) {
        --count;
        pharaoh_crt_output_character(value,out->cursor,out->remaining,written,out->overflow,out->context);
        if (*written==-1) break;
    }
}

/* 0x0056536D */
void pharaoh_crt_output_span(const PharaohCrtCharacterOutput *out,const int8_t *text,int32_t count,int32_t *written)
{
    while (count>0) {
        --count;
        uint32_t value=(uint32_t)(int32_t)*text++;
        pharaoh_crt_output_character(value,out->cursor,out->remaining,written,out->overflow,out->context);
        if (*written==-1) break;
    }
}

/* 0x0056917B */
uint8_t *pharaoh_crt_allocate_file_buffer(const PharaohCrtBufferAllocation *c,PharaohCrtFileLeaf *file)
{
    ++*c->allocation_count;
    file->base=pharaoh_crt_malloc(c->heap,0x1000);
    if (file->base) {
        file->flags|=8u;
        file->buffer_size=0x1000;
    } else {
        file->flags|=4u;
        file->base=(uint8_t *)&file->character_buffer;
        file->buffer_size=2;
    }
    uint8_t *base=file->base;
    file->count=0;
    file->current=base;
    return base;
}

/* 0x005691E5 */
int32_t pharaoh_crt_wide_char_to_multibyte(const PharaohCrtWideCharBindings *c,char *destination,uint16_t value)
{
    if (!destination) return 0;
    if (!*c->locale) {
        if (value<=0xffu) { *destination=(char)(uint8_t)value; return 1; }
    } else {
        int32_t used_default=0;
        int32_t result=c->convert(*c->codepage,0x220,&value,1,destination,*c->max_bytes,0,&used_default);
        if (result && !used_default) return result;
    }
    *c->error=0x2a;
    return -1;
}

