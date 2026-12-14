#include "runtime/BlockIoLive.h"
#include "core/MemoryStrings.h"
uint32_t CrtReadBlocks(const BlockIoLive *c,void *out,uint32_t size,uint32_t count,CrtFileLeaf *f)
{
    uint8_t *p=out;
    uint32_t total=size*count, left=total;
    if (!total) return 0;
    uint32_t block=(f->flags&0x10cu)?(uint32_t)f->bufferSize:4096u;
    while(left) {
        if ((f->flags&0x10cu) && f->count) {
            uint32_t n=(uint32_t)f->count;
            if(n>left) n=left;
            MemoryMove(p,f->current,n);
            left-=n; f->count=(int32_t)((uint32_t)f->count-n); f->current+=n; p+=n;
        } else if(left>=block) {
            uint32_t n=block?left-left%block:left;
            int32_t got=c->readBytes(f->descriptor,p,n);
            if(got==0) { f->flags|=0x10u; break; }
            if(got==-1) { f->flags|=0x20u; break; }
            left-=(uint32_t)got; p+=(uint32_t)got;
        } else {
            int32_t v=c->fillRead(f);
            if(v==-1) break;
            *p++=(uint8_t)v; block=(uint32_t)f->bufferSize; --left;
        }
    }
    return left?(total-left)/size:count;
}
uint32_t CrtWriteBlocks(const BlockIoLive *c,const void *in,uint32_t size,uint32_t count,CrtFileLeaf *f)
{
    const uint8_t *p=in;
    uint32_t total=size*count,left=total;
    if(!total) return 0;
    uint32_t block=(f->flags&0x10cu)?(uint32_t)f->bufferSize:4096u;
    while(left) {
        if((f->flags&0x108u)&&f->count) {
            uint32_t n=(uint32_t)f->count;
            if(n>left) n=left;
            MemoryMove(f->current,p,n);
            f->count=(int32_t)((uint32_t)f->count-n); f->current+=n; left-=n; p+=n;
        } else if(left>=block) {
            if((f->flags&0x108u)&&CrtFlushFileBuffer(f,c->writer)!=0) return (total-left)/size;
            uint32_t n=block?left-left%block:left;
            uint32_t wrote=(uint32_t)c->writeBytes(f->descriptor,p,n);
            if(wrote==UINT32_MAX) { f->flags|=0x20u; return (total-left)/size; }
            left-=wrote;
            if(wrote<n) { f->flags|=0x20u; return (total-left)/size; }
            p+=wrote;
        } else {
            if(c->putByte((int8_t)*p,f)==-1) return (total-left)/size;
            ++p; --left; block=f->bufferSize<1?1u:(uint32_t)f->bufferSize;
        }
    }
    return count;
}
char *CrtEnvironmentBlock(const EnvironmentBlockLive *c)
{
    uint16_t *w=0; char *a=0,*out=0;
    if(*c->mode==0) {
        w=c->getWide();
        if(w) *c->mode=1;
        else { a=c->getAnsi(); if(!a) return 0; *c->mode=2; }
    }
    if(*c->mode==1) {
        if(!w) w=c->getWide();
        if(!w) return 0;
        const uint16_t *p=w;
        while(*p) { while(*p) ++p; ++p; }
        int32_t n=(int32_t)(p-w)+1;
        int32_t bytes=c->wideToMultibyte(0,0,w,n,0,0,0,0);
        if(bytes!=0) {
            out=CrtMalloc(c->heap,(uint32_t)bytes);
            if(out&&c->wideToMultibyte(0,0,w,n,out,bytes,0,0)==0) {
                CrtHeapFree(c->heap->heap,out); out=0;
            }
        }
        c->releaseWide(w); return out;
    }
    if(*c->mode!=2) return 0;
    if(!a) a=c->getAnsi();
    if(!a) return 0;
    const char *p=a;
    while(*p) { while(*p) ++p; ++p; }
    uint32_t n=(uint32_t)(p-a)+1;
    out=CrtMalloc(c->heap,n);
    if(out) MemoryMove(out,a,n);
    c->releaseAnsi(a); return out;
}
