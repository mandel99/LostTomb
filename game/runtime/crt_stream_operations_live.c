#include "pharaoh/runtime/crt_stream_operations_live.h"
#include <stddef.h>
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(PharaohCrtFileLeaf,current)==0 && offsetof(PharaohCrtFileLeaf,count)==4 && offsetof(PharaohCrtFileLeaf,flags)==12 && offsetof(PharaohCrtFileLeaf,descriptor)==16 && offsetof(PharaohCrtFileLeaf,buffer_size)==24,"native FILE prefix");
#endif
/* 0x00561E4D */
char *pharaoh_crt_read_line_live(const PharaohCrtStreamOperationsLive *c, char *out, int32_t size, PharaohCrtFileLeaf *stream)
{
    char *cursor=out;
    if (size<=0) return NULL;
    while (--size!=0) {
        uint32_t ch;
        stream->count=(int32_t)((uint32_t)stream->count-1u);
        if (stream->count<0) ch=(uint32_t)c->fill_read(stream);
        else { ch=*stream->current; ++stream->current; }
        if (ch==UINT32_MAX) { if (cursor==out) return NULL; break; }
        *cursor++=(char)(uint8_t)ch;
        if ((uint8_t)ch==10u) break;
    }
    *cursor=0;
    return out;
}
/* 0x00561EA4 */
int32_t pharaoh_crt_seek_stream_live(const PharaohCrtStreamOperationsLive *c, PharaohCrtFileLeaf *stream, int32_t offset, int32_t origin)
{
    if (!(stream->flags&0x83u) || (origin!=0 && origin!=1 && origin!=2)) { *c->error_number=22; return -1; }
    stream->flags &= ~0x10u;
    if (origin==1) { offset=(int32_t)((uint32_t)offset+(uint32_t)c->tell(stream)); origin=0; }
    (void)pharaoh_crt_flush_file_buffer(stream,c->writer);
    const uint32_t flags=stream->flags;
    if (flags&0x80u) stream->flags=flags&~3u;
    else if ((flags&0x409u)==9u) stream->buffer_size=512;
    return pharaoh_crt_seek_descriptor(c->lowio,stream->descriptor,offset,(uint32_t)origin)==UINT32_MAX?-1:0;
}
/* 0x00561994 */
int32_t pharaoh_crt_close_stream_live(const PharaohCrtStreamOperationsLive *c, PharaohCrtFileLeaf *stream)
{
    int32_t result=-1;
    if (!(stream->flags&0x40u) && (stream->flags&0x83u)) {
        result=pharaoh_crt_flush_file_buffer(stream,c->writer);
        c->release_buffer(stream);
        if (pharaoh_crt_close_descriptor(c->lowio,stream->descriptor)<0) result=-1;
        else if (stream->temporary_name!=NULL) {
            pharaoh_crt_heap_free(c->heap,stream->temporary_name);
            stream->temporary_name=NULL;
        }
    }
    stream->flags=0;
    return result;
}
/* 0x00562C8A */
int32_t pharaoh_crt_flush_all_live(const PharaohCrtFlushAllLive *c, int32_t mode)
{
    int32_t count=0, result=0;
    for (int32_t index=0;index<*c->count;++index) {
        PharaohCrtFileLeaf *stream=(*c->streams)[index];
        if (stream==NULL || !(stream->flags&0x83u)) continue;
        if (mode==1) { if (pharaoh_crt_flush_stream(c->lowio,stream,c->writer)!=-1) ++count; }
        else if (mode==0 && (stream->flags&2u) && pharaoh_crt_flush_stream(c->lowio,stream,c->writer)==-1) result=-1;
    }
    return mode==1?count:result;
}
