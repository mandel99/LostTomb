#include "runtime/CrtStreamOperationsLive.h"
#include <stddef.h>
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(CrtFileLeaf,current)==0 && offsetof(CrtFileLeaf,count)==4 && offsetof(CrtFileLeaf,flags)==12 && offsetof(CrtFileLeaf,descriptor)==16 && offsetof(CrtFileLeaf,bufferSize)==24,"native FILE prefix");
#endif
/* 0x00561E4D */
char *CrtReadLineLive(const CrtStreamOperationsLive *c, char *out, int32_t size, CrtFileLeaf *stream)
{
    char *cursor=out;
    if (size<=0) return NULL;
    while (--size!=0) {
        uint32_t ch;
        stream->count=(int32_t)((uint32_t)stream->count-1u);
        if (stream->count<0) ch=(uint32_t)c->fillRead(stream);
        else { ch=*stream->current; ++stream->current; }
        if (ch==UINT32_MAX) { if (cursor==out) return NULL; break; }
        *cursor++=(char)(uint8_t)ch;
        if ((uint8_t)ch==10u) break;
    }
    *cursor=0;
    return out;
}
/* 0x00561EA4 */
int32_t CrtSeekStreamLive(const CrtStreamOperationsLive *c, CrtFileLeaf *stream, int32_t offset, int32_t origin)
{
    if (!(stream->flags&0x83u) || (origin!=0 && origin!=1 && origin!=2)) { *c->errorNumber=22; return -1; }
    stream->flags &= ~0x10u;
    if (origin==1) { offset=(int32_t)((uint32_t)offset+(uint32_t)c->tell(stream)); origin=0; }
    (void)CrtFlushFileBuffer(stream,c->writer);
    const uint32_t flags=stream->flags;
    if (flags&0x80u) stream->flags=flags&~3u;
    else if ((flags&0x409u)==9u) stream->bufferSize=512;
    return CrtSeekDescriptor(c->lowio,stream->descriptor,offset,(uint32_t)origin)==UINT32_MAX?-1:0;
}
/* 0x00561994 */
int32_t CrtCloseStreamLive(const CrtStreamOperationsLive *c, CrtFileLeaf *stream)
{
    int32_t result=-1;
    if (!(stream->flags&0x40u) && (stream->flags&0x83u)) {
        result=CrtFlushFileBuffer(stream,c->writer);
        c->releaseBuffer(stream);
        if (CrtCloseDescriptor(c->lowio,stream->descriptor)<0) result=-1;
        else if (stream->temporaryName!=NULL) {
            CrtHeapFree(c->heap,stream->temporaryName);
            stream->temporaryName=NULL;
        }
    }
    stream->flags=0;
    return result;
}
/* 0x00562C8A */
int32_t CrtFlushAllLive(const CrtFlushAllLiveState *c, int32_t mode)
{
    int32_t count=0, result=0;
    for (int32_t index=0;index<*c->count;++index) {
        CrtFileLeaf *stream=(*c->streams)[index];
        if (stream==NULL || !(stream->flags&0x83u)) continue;
        if (mode==1) { if (CrtFlushStream(c->lowio,stream,c->writer)!=-1) ++count; }
        else if (mode==0 && (stream->flags&2u) && CrtFlushStream(c->lowio,stream,c->writer)==-1) result=-1;
    }
    return mode==1?count:result;
}
